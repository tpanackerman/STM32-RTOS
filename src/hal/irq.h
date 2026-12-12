#ifndef STM32_RTOS_HAL_IRQ_H
#define STM32_RTOS_HAL_IRQ_H

#include <stdint.h>

static inline void __disable_irq(void)
{
    __asm volatile ("cpsid i" ::: "memory");
}

static inline void __enable_irq(void)
{
    __asm volatile ("cpsie i" ::: "memory");
}

static inline uint32_t irq_save(void)
{
    uint32_t primask;
    __asm volatile ("mrs %0, primask" : "=r"(primask) :: "memory");
    __disable_irq();
    return primask;
}

static inline void irq_restore(uint32_t primask)
{
    if (primask == 0u) {
        __enable_irq();
    }
}

#endif
