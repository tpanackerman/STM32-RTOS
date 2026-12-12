#include "dsp/filter.hpp"
#include "kernel/queue.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

#ifdef BUILD_HOST_SIM
#include <chrono>
#include <cstdio>
#include <cstring>
#include <thread>
#else
#include "hal/uart.h"
#include "kernel/rtos.h"
#endif

namespace {
constexpr unsigned sample_period_ms = 10;
// One period of a 5 Hz, amplitude-1000 sine sampled at 100 Hz.
constexpr std::array<std::int16_t, 20> sine_wave = {
    0, 309, 588, 809, 951, 1000, 951, 809, 588, 309,
    0, -309, -588, -809, -951, -1000, -951, -809, -588, -309,
};

struct TelemetryPacket {
    std::int16_t raw;
    std::int16_t filtered;
};

StaticQueue<std::int16_t, 8> raw_queue;
StaticQueue<TelemetryPacket, 8> tx_queue;
MovingAverageFilter<8> filter;

std::int16_t next_sample()
{
    static std::size_t phase = 0;
    static std::uint16_t lfsr = 0xACE1u;

    // 16-bit Galois LFSR with taps at bits 16, 14, 13 and 11.
    lfsr = static_cast<std::uint16_t>((lfsr >> 1) ^ ((lfsr & 1u) ? 0xB400u : 0u));
    const int noise = static_cast<int>(lfsr % 501u) - 250;
    const auto sample = static_cast<std::int16_t>(sine_wave[phase] + noise);
    phase = (phase + 1) % sine_wave.size();
    return sample;
}

TelemetryPacket filter_sample(std::int16_t raw)
{
    return {raw, filter.update(raw)};
}

char *append_decimal(char *out, std::int16_t value)
{
    const int number = value;
    if (number < 0) {
        *out++ = '-';
    }
    unsigned magnitude = static_cast<unsigned>(number < 0 ? -number : number);
    char digits[5];
    auto *digit = digits + sizeof(digits);
    do {
        *--digit = static_cast<char>('0' + magnitude % 10u);
        magnitude /= 10u;
    } while (magnitude != 0u);
    while (digit != digits + sizeof(digits)) {
        *out++ = *digit++;
    }
    return out;
}

bool write_telemetry(const TelemetryPacket& packet)
{
    // Two signed int16 values, a comma, a newline, and a NUL terminator.
    char line[2 * 6 + 3];
    char *out = append_decimal(line, packet.raw);
    *out++ = ',';
    out = append_decimal(out, packet.filtered);
    *out++ = '\n';
    *out = '\0';
#ifdef BUILD_HOST_SIM
    return std::fputs(line, stdout) != EOF && std::fflush(stdout) == 0;
#else
    uart_write(line);
    return true;
#endif
}

#ifndef BUILD_HOST_SIM
void Task_Acquire(void *)
{
    for (;;) {
        // If the consumer falls behind, preserve the sampling cadence.
        raw_queue.try_push(next_sample());
        rtos_delay_ms(sample_period_ms);
    }
}

void Task_DSP(void *)
{
    for (;;) {
        std::int16_t raw;
        while (!raw_queue.try_pop(raw)) {
            rtos_delay_ms(1);
        }
        const auto packet = filter_sample(raw);
        while (!tx_queue.try_push(packet)) {
            rtos_delay_ms(1);
        }
    }
}

void Task_Telemetry(void *)
{
    for (;;) {
        TelemetryPacket packet;
        while (!tx_queue.try_pop(packet)) {
            rtos_delay_ms(1);
        }
        write_telemetry(packet);
    }
}
#endif
}

#ifdef BUILD_HOST_SIM
int main(int argc, char *argv[])
{
    const bool smoke = argc == 2 && std::strcmp(argv[1], "--smoke") == 0;
    if (argc != 1 && !smoke) {
        return 1;
    }

    auto next_sample_time = std::chrono::steady_clock::now();
    for (unsigned i = 0; !smoke || i < 32; ++i) {
        std::int16_t raw;
        TelemetryPacket packet;
        if (!raw_queue.try_push(next_sample()) || !raw_queue.try_pop(raw) ||
            !tx_queue.try_push(filter_sample(raw)) || !tx_queue.try_pop(packet) ||
            !write_telemetry(packet)) {
            return 1;
        }
        if (!smoke) {
            next_sample_time += std::chrono::milliseconds(sample_period_ms);
            std::this_thread::sleep_until(next_sample_time);
        }
    }
    return 0;
}
#else
int main()
{
    uart_init();
    if (!rtos_create_task(Task_Acquire, nullptr) ||
        !rtos_create_task(Task_DSP, nullptr) ||
        !rtos_create_task(Task_Telemetry, nullptr)) {
        return 1;
    }
    rtos_start();
}
#endif
