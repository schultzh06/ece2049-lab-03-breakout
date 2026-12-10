/**
 * @file pot.c
 * @author Hayden Schultz
 * @brief ADC register setup and reads for the potentiometer 
 * @date 2026-12-10
 */

#include "pot.h"
#include "dwt_module.h"
#include "stm32h533xx.h"
#include "stm32h5xx.h"
#include <stdint.h>

// Readings treated as fully left/right so the paddle can reach both walls of the screen
#define POT_MIN 50
#define POT_MAX 4045
#define DEADBAND 8 // Ignores readings smaller than this to avoid jitter

static volatile uint16_t raw = 0;
static int32_t filtered = 0;
static int32_t steady = 0;

void pot_init(void) {
    // Clocks
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN | RCC_AHB2ENR_ADCEN;
    (void)RCC->AHB2ENR;

    // PA1: 0b11 = analog, no pu/pd
    GPIOA->MODER |= GPIO_MODER_MODE1;
    GPIOA->PUPDR &= ~GPIO_PUPDR_PUPD1;

    // ADC clock: 32 MHz HCLK / 2 = 16 MHz
    ADC12_COMMON->CCR = (ADC12_COMMON->CCR & ~ADC_CCR_CKMODE) | ADC_CCR_CKMODE_1;

    // Wake up
    ADC1->CR &= ~ADC_CR_DEEPPWD;
    ADC1->CR |= ADC_CR_ADVREGEN;
    DWT_delayUs(50);

    // Calibrate while ADC is disabled
    ADC1->CR &= ~ADC_CR_ADCALDIF;
    ADC1->CR |= ADC_CR_ADCAL;
    while (ADC1->CR & ADC_CR_ADCAL) {}
    DWT_delayUs(1);

    // Enable and wait until ready
    ADC1->ISR = ADC_ISR_ADRDY; // write 1 to clear
    ADC1->CR |= ADC_CR_ADEN;
    while (!(ADC1->ISR & ADC_ISR_ADRDY)) {}

    // One conversion of channel 1
    ADC1->SMPR1 |= ADC_SMPR1_SMP1;
    ADC1->SQR1 = ADC_SQR1_SQ1_0;

    ADC1->CR |= ADC_CR_ADSTART; // first conversion
}

void pot_sample(void) {
    if (!(ADC1->ISR & ADC_ISR_EOC)) return; // Not done try next tick

    raw = ADC1->DR;
    ADC1->CR |= ADC_CR_ADSTART;

    // Low-pass filter: move 1/16 of the way to the new reading each ms
    filtered += (raw * 16 - filtered) / 16;

    int32_t now = filtered / 16;
    if (now > steady + DEADBAND || now < steady - DEADBAND) steady = now;
}

int16_t pot_raw(void) {
    return raw;
}

int16_t pot_position(int16_t max) { 
    int32_t v = steady;
    if (v < POT_MIN) v = POT_MIN;
    if (v > POT_MAX) v = POT_MAX;
    return (v - POT_MIN) * max / (POT_MAX - POT_MIN);
}