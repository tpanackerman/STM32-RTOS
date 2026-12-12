#ifndef STM32_RTOS_HAL_UART_H
#define STM32_RTOS_HAL_UART_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Initialize SYSCLK and USART1 for the boot configuration. */
void uart_init(void);

/* Poll USART1 to send a NUL-terminated string or wait for one received byte. */
void uart_write(const char *text);
uint8_t uart_read_byte(void);

#ifdef __cplusplus
}
#endif

#endif
