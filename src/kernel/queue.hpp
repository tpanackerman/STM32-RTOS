#ifndef STM32_RTOS_KERNEL_QUEUE_HPP
#define STM32_RTOS_KERNEL_QUEUE_HPP

#include <array>
#include <cstddef>
#include <type_traits>

#ifdef BUILD_HOST_SIM
#include <mutex>
#else
#include "../hal/irq.h"
#endif

template <typename T, std::size_t N>
class StaticQueue {
    static_assert(N > 0, "StaticQueue requires positive capacity");
    static_assert(std::is_trivially_copyable_v<T> && std::is_trivially_copy_assignable_v<T>,
                  "StaticQueue requires trivial copies inside its critical section");

#ifdef BUILD_HOST_SIM
    std::mutex mutex_;
    auto lock() { return std::lock_guard<std::mutex>(mutex_); }
#else
    struct InterruptLock {
        const uint32_t primask = irq_save();
        ~InterruptLock() { irq_restore(primask); }
    };
    auto lock() { return InterruptLock{}; }
#endif

public:
    StaticQueue() = default;
    StaticQueue(const StaticQueue&) = delete;
    StaticQueue& operator=(const StaticQueue&) = delete;

    bool try_push(const T& value)
    {
        const auto guard = lock();
        if (count_ == N) {
            return false;
        }
        values_[tail_] = value;
        tail_ = (tail_ + 1) % N;
        ++count_;
        return true;
    }

    bool try_pop(T& value)
    {
        const auto guard = lock();
        if (count_ == 0) {
            return false;
        }
        value = values_[head_];
        head_ = (head_ + 1) % N;
        --count_;
        return true;
    }

private:
    std::array<T, N> values_{};
    std::size_t head_ = 0;
    std::size_t tail_ = 0;
    std::size_t count_ = 0;
};

#endif
