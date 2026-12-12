#include <stdint.h>

typedef void (*handler_t)(void);

extern const uint32_t _sidata[];
extern uint32_t _sdata[], _edata[], _sbss[], _ebss[], _estack[];
extern const handler_t __preinit_array_start[], __preinit_array_end[];
extern const handler_t __init_array_start[], __init_array_end[];
extern int main(void);

void Reset_Handler(void);
void Default_Handler(void);
void NMI_Handler(void)        __attribute__((weak, alias("Default_Handler")));
void HardFault_Handler(void)  __attribute__((weak, alias("Default_Handler")));
void MemManage_Handler(void)  __attribute__((weak, alias("Default_Handler")));
void BusFault_Handler(void)   __attribute__((weak, alias("Default_Handler")));
void UsageFault_Handler(void) __attribute__((weak, alias("Default_Handler")));
void SVC_Handler(void)        __attribute__((weak, alias("Default_Handler")));
void DebugMon_Handler(void)   __attribute__((weak, alias("Default_Handler")));
void PendSV_Handler(void)     __attribute__((weak, alias("Default_Handler")));
void SysTick_Handler(void)    __attribute__((weak, alias("Default_Handler")));
void USART1_IRQHandler(void)  __attribute__((weak, alias("Default_Handler")));

struct vector_table {
    const uint32_t *initial_sp;
    handler_t exceptions[15];
    handler_t interrupts[43];
};

__attribute__((section(".isr_vector"), used, aligned(256)))
const struct vector_table vectors = {
    .initial_sp = _estack,
    .exceptions = {
        [0] = Reset_Handler,
        [1] = NMI_Handler,
        [2] = HardFault_Handler,
        [3] = MemManage_Handler,
        [4] = BusFault_Handler,
        [5] = UsageFault_Handler,
        [10] = SVC_Handler,
        [11] = DebugMon_Handler,
        [13] = PendSV_Handler,
        [14] = SysTick_Handler,
    },
    .interrupts = {
        [0 ... 36] = Default_Handler,
        [37] = USART1_IRQHandler,
        [38 ... 42] = Default_Handler,
    },
};

void Reset_Handler(void)
{
    volatile uint32_t *const vtor = (volatile uint32_t *)0xE000ED08u;
    *vtor = (uint32_t)(uintptr_t)&vectors;

    const uint32_t *source = _sidata;
    for (uint32_t *destination = _sdata; destination != _edata; ++destination) {
        *destination = *source++;
    }
    for (uint32_t *destination = _sbss; destination != _ebss; ++destination) {
        *destination = 0;
    }
    for (const handler_t *init = __preinit_array_start; init != __preinit_array_end; ++init) {
        (*init)();
    }
    for (const handler_t *init = __init_array_start; init != __init_array_end; ++init) {
        (*init)();
    }

    (void)main();
    Default_Handler();
}

void Default_Handler(void)
{
    for (;;) {
        __asm volatile ("wfi");
    }
}
