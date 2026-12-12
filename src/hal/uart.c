#include "uart.h"

#define REG32(address) (*(volatile uint32_t *)(address))
#define RCC_CR          REG32(0x40021000u)
#define RCC_CFGR        REG32(0x40021004u)
#define RCC_APB2ENR     REG32(0x40021018u)
#define GPIOA_CRH       REG32(0x40010804u)
#define USART1_SR       REG32(0x40013800u)
#define USART1_DR       REG32(0x40013804u)
#define USART1_BRR      REG32(0x40013808u)
#define USART1_CR1      REG32(0x4001380Cu)
#define USART1_CR2      REG32(0x40013810u)
#define USART1_CR3      REG32(0x40013814u)

enum {
    HSI_HZ = 8000000,
    UART_BAUD = 115200,
    RCC_CR_HSION = 1u << 0,
    RCC_CR_HSIRDY = 1u << 1,
    RCC_CFGR_SW = 3u << 0,
    RCC_CFGR_SWS = 3u << 2,
    RCC_CFGR_HPRE = 15u << 4,
    RCC_CFGR_PPRE2 = 7u << 11,
    RCC_APB2ENR_IOPAEN = 1u << 2,
    RCC_APB2ENR_USART1EN = 1u << 14,
    PA9_CRH_SHIFT = 4,
    PA10_CRH_SHIFT = 8,
    GPIO_CONFIG_MASK = 0xFu,
    GPIO_AF_PUSH_PULL_2MHZ = 0xAu,
    GPIO_INPUT_FLOATING = 0x4u,
    USART_SR_RXNE = 1u << 5,
    USART_SR_TXE = 1u << 7,
    USART_CR1_RE = 1u << 2,
    USART_CR1_TE = 1u << 3,
    USART_CR1_UE = 1u << 13,
};

void uart_init(void)
{
    RCC_CR |= RCC_CR_HSION;
    while ((RCC_CR & RCC_CR_HSIRDY) == 0u) {
    }
    // Select HSI for SYSCLK and run AHB and APB2 at 8 MHz.
    RCC_CFGR &= ~(uint32_t)(RCC_CFGR_SW | RCC_CFGR_HPRE | RCC_CFGR_PPRE2);
    while ((RCC_CFGR & RCC_CFGR_SWS) != 0u) {
    }

    RCC_APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_USART1EN;
    (void)RCC_APB2ENR;

    const uint32_t pin_mask =
        (GPIO_CONFIG_MASK << PA9_CRH_SHIFT) | (GPIO_CONFIG_MASK << PA10_CRH_SHIFT);
    GPIOA_CRH = (GPIOA_CRH & ~pin_mask) |
        (GPIO_AF_PUSH_PULL_2MHZ << PA9_CRH_SHIFT) |
        (GPIO_INPUT_FLOATING << PA10_CRH_SHIFT);

    // 8 data bits, no parity, one stop bit, no hardware flow control.
    USART1_CR1 = 0;
    USART1_CR2 = 0;
    USART1_CR3 = 0;
    USART1_BRR = (HSI_HZ + UART_BAUD / 2) / UART_BAUD;
    USART1_CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;
}

void uart_write(const char *text)
{
    while (*text != '\0') {
        while ((USART1_SR & USART_SR_TXE) == 0u) {
        }
        USART1_DR = (uint8_t)*text++;
    }
}

uint8_t uart_read_byte(void)
{
    while ((USART1_SR & USART_SR_RXNE) == 0u) {
    }
    return (uint8_t)USART1_DR;
}
