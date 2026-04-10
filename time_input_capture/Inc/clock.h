/*
 * clock.h
 *
 *  Created on: 9 Apr 2026
 *  Author: Matthew Oduamafu
 */

#ifndef CLOCK_H_
#define CLOCK_H_

#include "stm32f4xx.h"

void clock_168MHz_config(void);

void systick_168MHz_config(void);

void SystemClock_Config_HSI_16MHz(void);

void SystemClock_Config_HSE_50MHz(void);

void SysTick_Init(uint32_t ticks_per_second);

#endif /* CLOCK_H_ */
