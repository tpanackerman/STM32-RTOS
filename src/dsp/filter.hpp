#ifndef STM32_RTOS_DSP_FILTER_HPP
#define STM32_RTOS_DSP_FILTER_HPP

#include <array>
#include <cstddef>
#include <cstdint>

template <std::size_t N>
class MovingAverageFilter {
    static_assert(N > 0, "MovingAverageFilter requires a positive window size");

public:
    // Average only the samples received while the window is filling.
    std::int16_t update(std::int16_t sample)
    {
        sum_ -= samples_[next_];
        samples_[next_] = sample;
        sum_ += sample;
        next_ = (next_ + 1) % N;
        if (count_ < N) {
            ++count_;
        }
        return static_cast<std::int16_t>(sum_ / static_cast<std::int64_t>(count_));
    }

private:
    std::array<std::int16_t, N> samples_{};
    std::int64_t sum_ = 0;
    std::size_t next_ = 0;
    std::size_t count_ = 0;
};

#endif
