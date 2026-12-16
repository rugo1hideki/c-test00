#ifndef STM32F103_REGS_H
#define STM32F103_REGS_H

#include <stdint.h>

#define __IO volatile

/* ============================================================================
 * Cortex-M3 Core Peripherals
 * ============================================================================ */
typedef struct {
    __IO uint32_t CTRL;
    __IO uint32_t LOAD;
    __IO uint32_t VAL;
    __IO uint32_t CALIB;
} SysTick_TypeDef;

#define SYSTICK_BASE    0xE000E010UL
#define SysTick         ((SysTick_TypeDef *)SYSTICK_BASE)

/* ============================================================================
 * STM32F103xB Bus Peripherals (RM0008)
 * ============================================================================ */
typedef struct {
    __IO uint32_t CR;
    __IO uint32_t CFGR;
    __IO uint32_t CIR;
    __IO uint32_t APB2RSTR;
    __IO uint32_t APB1RSTR;
    __IO uint32_t AHBENR;
    __IO uint32_t APB2ENR;
    __IO uint32_t APB1ENR;
    __IO uint32_t BDCR;
    __IO uint32_t CSR;
} RCC_TypeDef;

typedef struct {
    __IO uint32_t CRL;
    __IO uint32_t CRH;
    __IO uint32_t IDR;
    __IO uint32_t ODR;
    __IO uint32_t BSRR;
    __IO uint32_t BRR;
    __IO uint32_t LCKR;
} GPIO_TypeDef;

typedef struct {
    __IO uint32_t SR;
    __IO uint32_t DR;
    __IO uint32_t BRR;
    __IO uint32_t CR1;
    __IO uint32_t CR2;
    __IO uint32_t CR3;
    __IO uint32_t GTPR;
} USART_TypeDef;

typedef struct {
    __IO uint32_t CR1;
    __IO uint32_t CR2;
    __IO uint32_t OAR1;
    __IO uint32_t OAR2;
    __IO uint32_t DR;
    __IO uint32_t SR1;
    __IO uint32_t SR2;
    __IO uint32_t CCR;
    __IO uint32_t TRISE;
} I2C_TypeDef;

typedef struct {
    __IO uint32_t SR;
    __IO uint32_t CR1;
    __IO uint32_t CR2;
    __IO uint32_t SMPR1;
    __IO uint32_t SMPR2;
    __IO uint32_t JOFR1;
    __IO uint32_t JOFR2;
    __IO uint32_t JOFR3;
    __IO uint32_t JOFR4;
    __IO uint32_t HTR;
    __IO uint32_t LTR;
    __IO uint32_t SQR1;
    __IO uint32_t SQR2;
    __IO uint32_t SQR3;
    __IO uint32_t JSQR;
    __IO uint32_t JDR1;
    __IO uint32_t JDR2;
    __IO uint32_t JDR3;
    __IO uint32_t JDR4;
    __IO uint32_t DR;
} ADC_TypeDef;

#define GPIOA_BASE      0x40010800UL
#define GPIOB_BASE      0x40010C00UL
#define GPIOC_BASE      0x40011000UL
#define USART1_BASE     0x40013800UL
#define ADC1_BASE       0x40012400UL
#define I2C1_BASE       0x40005400UL
#define RCC_BASE        0x40021000UL

#define GPIOA           ((GPIO_TypeDef *)GPIOA_BASE)
#define GPIOB           ((GPIO_TypeDef *)GPIOB_BASE)
#define GPIOC           ((GPIO_TypeDef *)GPIOC_BASE)
#define USART1          ((USART_TypeDef *)USART1_BASE)
#define ADC1            ((ADC_TypeDef *)ADC1_BASE)
#define I2C1            ((I2C_TypeDef *)I2C1_BASE)
#define RCC             ((RCC_TypeDef *)RCC_BASE)

/* RCC->APB2ENR bit definitions */
#define RCC_APB2ENR_AFIOEN      (1U << 0U)
#define RCC_APB2ENR_IOPAEN      (1U << 2U)
#define RCC_APB2ENR_IOPBEN      (1U << 3U)
#define RCC_APB2ENR_IOPCEN      (1U << 4U)
#define RCC_APB2ENR_ADC1EN      (1U << 9U)
#define RCC_APB2ENR_USART1EN    (1U << 14U)

/* RCC->APB1ENR bit definitions */
#define RCC_APB1ENR_I2C1EN      (1U << 21U)

/* I2C1->CR1 / SR1 / SR2 bits */
#define I2C_CR1_PE              (1U << 0U)
#define I2C_CR1_START           (1U << 8U)
#define I2C_CR1_STOP            (1U << 9U)
#define I2C_CR1_ACK             (1U << 10U)
#define I2C_CR1_SWRST           (1U << 15U)

#define I2C_SR1_SB              (1U << 0U)
#define I2C_SR1_ADDR            (1U << 1U)
#define I2C_SR1_BTF             (1U << 2U)
#define I2C_SR1_RXNE            (1U << 6U)
#define I2C_SR1_TXE             (1U << 7U)
#define I2C_SR1_AF              (1U << 10U)

#define I2C_SR2_BUSY            (1U << 1U)

/* USART1->SR / CR1 bits */
#define USART_SR_TXE            (1U << 7U)
#define USART_CR1_TE            (1U << 3U)
#define USART_CR1_UE            (1U << 13U)

/* ADC1->SR / CR2 bits */
#define ADC_SR_EOC              (1U << 1U)
#define ADC_CR2_ADON            (1U << 0U)
#define ADC_CR2_EXTTRIG         (1U << 20U)
#define ADC_CR2_SWSTART         (1U << 22U)
#define ADC_CR2_EXTSEL_SWSTART  (7U << 17U)

#endif /* STM32F103_REGS_H */
