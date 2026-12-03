/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2023 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include <stdio.h> //You are permitted to use this library, but currently only printf is implemented. Anything else is up to you!
#include <stdbool.h>
#include "kernel.h"

void jumpAssembly(void* fcn) {
	__asm("MOV PC, R0");
}

typedef struct {
    int id;
    int step;
} thread_args;

thread_args print_args = {7, 3};
volatile uint32_t counter = 0;

void thread_printer(void* arg) {
    thread_args* a = (thread_args*)arg;
    while (true) {
        printf("id = %d, step = %d, counter = %lu\r\n", a->id, a->step, (unsigned long)counter);
        osYield();
    }
}

void thread_counter(void* arg) {
    while (true) {
        counter += 1;
    }
}

/**
  * @brief  The application entry point.
  * @retval int
  */

int main(void)
{

	/* MCU Configuration: Don't change this or the whole chip won't work!*/

	/* Reset of all peripherals, Initializes the Flash interface and the Systick. */
	HAL_Init();
	/* Configure the system clock */
	SystemClock_Config();

	printf("alive\r\n");

	/* Initialize all configured peripherals */
	MX_GPIO_Init();
	MX_USART2_UART_Init();
	/* MCU Configuration is now complete. Start writing your code below this line */

	osKernelInitialize();
	printf("MSP Init is: %p\r\n", msp_init);

	print_success();
	print_hello();

    osCreateThread(thread_printer, &print_args);
    osCreateThreadWithDeadline(thread_counter, NULL, 10); // time-slice is in milliseconds
	osKernelStart();

	/* Infinite loop */
	/* USER CODE BEGIN WHILE */
	while (1)
	{
	/* USER CODE END WHILE */
	//	  printf("Hello, world!\r\n");
	/* USER CODE BEGIN 3 */
	}
	/* USER CODE END 3 */
}

