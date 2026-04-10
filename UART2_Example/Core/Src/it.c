/*
 * it.c
 *
 *  Created on: Oct 29, 2025
 *  Author: Matthew Oduamafu
 */

#include "main_app.h"
#include "stm32l4xx_hal.h"


void SysTick_Handler(void){
	HAL_IncTick();
	HAL_SYSTICK_IRQHandler();
}
