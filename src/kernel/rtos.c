#include "rtos.h"

#include <stddef.h>

#include "../hal/irq.h"

#define REG32(address) (*(volatile uint32_t *)(address))
#define SYST_CSR  REG32(0xE000E010u)
#define SYST_RVR  REG32(0xE000E014u)
#define SYST_CVR  REG32(0xE000E018u)
#define SCB_ICSR  REG32(0xE000ED04u)
#define SCB_CCR   REG32(0xE000ED14u)
#define SCB_SHPR3 REG32(0xE000ED20u)

enum {
    HCLK_HZ = 8000000,
    SYSTICK_HZ = 1000,
    SYSTICK_ENABLE = 1u << 0,
    SYSTICK_TICKINT = 1u << 1,
    SYSTICK_CLKSOURCE = 1u << 2,
    ICSR_PENDSTCLR = 1u << 25,
    ICSR_PENDSVCLR = 1u << 27,
    ICSR_PENDSVSET = 1u << 28,
    CCR_STKALIGN = 1u << 9,
    XPSR_THUMB = 1u << 24,
    IDLE_STACK_WORDS = 32,
};

typedef struct {
    uint32_t *sp;
    volatile uint32_t sleep_ticks;
    bool active;
} Task;

_Alignas(8) static uint32_t task_stacks[RTOS_MAX_TASKS][RTOS_TASK_STACK_BYTES / sizeof(uint32_t)];
_Alignas(8) static uint32_t idle_stack[IDLE_STACK_WORDS];
static Task tasks[RTOS_MAX_TASKS], idle;
static Task *current_task;
static unsigned task_count, next_task;

static void request_context_switch(void)
{
    SCB_ICSR = ICSR_PENDSVSET;
    __asm volatile ("dsb\nisb" ::: "memory");
}

static void idle_task(void *arg)
{
    (void)arg;
    for (;;) {
        __asm volatile ("wfi");
    }
}

static void task_exit(void)
{
    __disable_irq();
    current_task->active = false;
    request_context_switch();
    __enable_irq();
    for (;;) {
        __asm volatile ("wfi");
    }
}

static uint32_t *initial_stack(uint32_t *top, void (*entry)(void *), void *arg)
{
    // Eight software-saved registers followed by the Cortex-M exception frame.
    uint32_t *frame = top - 16;
    frame[8] = (uint32_t)(uintptr_t)arg;                     // R0
    frame[13] = (uint32_t)(uintptr_t)task_exit;              // LR
    frame[14] = (uint32_t)(uintptr_t)entry & ~UINT32_C(1);   // PC
    frame[15] = XPSR_THUMB;
    return frame;
}

bool rtos_create_task(void (*entry)(void *), void *arg)
{
    if (current_task != NULL || task_count == RTOS_MAX_TASKS || entry == NULL) {
        return false;
    }

    uint32_t *stack = task_stacks[task_count];
    tasks[task_count].sp = initial_stack(stack + RTOS_TASK_STACK_BYTES / sizeof(*stack), entry, arg);
    tasks[task_count].active = true;
    ++task_count;
    return true;
}

void rtos_start(void)
{
    __disable_irq();
    idle.sp = initial_stack(idle_stack + IDLE_STACK_WORDS, idle_task, NULL);
    SYST_CSR = 0;
    SCB_ICSR = ICSR_PENDSTCLR | ICSR_PENDSVCLR;
    SCB_CCR |= CCR_STKALIGN;
    // Equal, lowest priorities keep SysTick and PendSV from nesting.
    SCB_SHPR3 = (SCB_SHPR3 & UINT32_C(0x0000FFFF)) | UINT32_C(0xF0F00000);
    SYST_RVR = HCLK_HZ / SYSTICK_HZ - 1u;
    SYST_CVR = 0;
    SYST_CSR = SYSTICK_CLKSOURCE | SYSTICK_TICKINT | SYSTICK_ENABLE;
    request_context_switch();
    __enable_irq();
    for (;;) {
        __asm volatile ("wfi");
    }
}

void rtos_delay_ms(uint32_t ms)
{
    // Mask SysTick until the sleep countdown and the switch request are set.
    const uint32_t primask = irq_save();
    current_task->sleep_ticks = ms;
    request_context_switch();
    irq_restore(primask);
    __asm volatile ("isb" ::: "memory");
}

void SysTick_Handler(void)
{
    for (unsigned i = 0; i < task_count; ++i) {
        if (tasks[i].sleep_ticks != 0u) {
            --tasks[i].sleep_ticks;
        }
    }
    request_context_switch();
}

__attribute__((used, noinline))
static uint32_t *select_task(uint32_t *saved_sp)
{
    if (saved_sp != NULL) {
        current_task->sp = saved_sp;
    }
    for (unsigned offset = 0; offset < RTOS_MAX_TASKS; ++offset) {
        const unsigned index = (next_task + offset) % RTOS_MAX_TASKS;
        if (tasks[index].active && tasks[index].sleep_ticks == 0u) {
            next_task = (index + 1u) % RTOS_MAX_TASKS;
            current_task = &tasks[index];
            return current_task->sp;
        }
    }
    current_task = &idle;
    return idle.sp;
}

__attribute__((naked))
void PendSV_Handler(void)
{
    __asm volatile (
        "movs r0, #0\n"
        "tst lr, #4\n"              // The first switch came from MSP.
        "beq 1f\n"
        "mrs r0, psp\n"
        "stmdb r0!, {r4-r11}\n"
        "1: bl select_task\n"
        "ldmia r0!, {r4-r11}\n"
        "msr psp, r0\n"
        "mvn lr, #2\n"              // EXC_RETURN: Thread mode, PSP.
        "bx lr\n"
    );
}
