/*
 * main_app.c
 *
 *  Created on: Oct 29, 2025
 *  Author: Matthew Oduamafu
 */


#include "main_app.h"
#include "stm32l4xx_hal.h"
#include <string.h>
#include <stdint.h>

void SystemClockConfig(void);

void UART2_Init(void);

void Error_Handler(void);

uint8_t convert_to_capital(uint8_t ch);


// 1. first we declare a global handle variable
UART_HandleTypeDef huart2;

char *user_data = "The application is running.\r\n";

int main(void){

	HAL_Init();

	SystemClockConfig();

	UART2_Init();

	uint16_t len_of_data = strlen(user_data);
	if(HAL_UART_Transmit(&huart2, (uint8_t *)user_data, len_of_data, HAL_MAX_DELAY) != HAL_OK){
		Error_Handler();
	}

	uint8_t rcvd_data;
	uint8_t data_buffer[101];
	uint16_t count = 0;
	while(1){
		HAL_UART_Receive(&huart2, &rcvd_data, 1U, HAL_MAX_DELAY);
		if(rcvd_data == '\r' || count == 99){
			break;
		}
		data_buffer[count++] = convert_to_capital(rcvd_data);
	}
	data_buffer[count++] = '\r';
	data_buffer[count++] = '\n';

	if(HAL_UART_Transmit(&huart2, data_buffer, count, HAL_MAX_DELAY) != HAL_OK){
		Error_Handler();
	}

	while(1);

	return 0;
}


void SystemClockConfig(void){

}

void UART2_Init(void){
	// 2. we link the as well as initialize the variable
	huart2.Instance = USART2;
	huart2.Init.BaudRate = 115200;
	huart2.Init.WordLength = UART_WORDLENGTH_8B;
	huart2.Init.StopBits = UART_STOPBITS_1;
	huart2.Init.Parity = UART_PARITY_NONE;
	huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
	huart2.Init.Mode = UART_MODE_TX_RX;

	if(HAL_UART_Init(&huart2) != HAL_OK){
		Error_Handler();
	}

}

void Error_Handler(void){
	while(1);
}

uint8_t convert_to_capital(uint8_t ch){
	uint8_t result;
	if(ch >= 'a' && ch <= 'z'){
		result = 'A' + (ch - 'a');
	}else{
		result = ch;
	}

	return result;
}

