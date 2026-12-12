#ifndef STM32_RTOS_KERNEL_RTOS_H
#define STM32_RTOS_KERNEL_RTOS_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RTOS_MAX_TASKS 4u
#define RTOS_TASK_STACK_BYTES 512u

/* Register tasks before starting. A task may finish by returning. */
bool rtos_create_task(void (*entry)(void *), void *arg);

/* Start the scheduler from privileged thread mode, with HCLK at 8 MHz. */
void rtos_start(void);

/* Call from a task with IRQs enabled. Sleep for ms ticks, or yield for zero. */
void rtos_delay_ms(uint32_t ms);

#ifdef __cplusplus
}
#endif

#endif
