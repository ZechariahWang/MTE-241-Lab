/*
 * kernel.c
 *
 *  Created on: Nov 2, 2026
 *      Author: zecha
 */

#include "main.h"
#include "kernel.h"
#include <stdio.h> // You are permitted to use this library, but currently only printf is implemented. Anything else is up to you!
#include <stdbool.h>

#define RUN_FIRST_THREAD 0x3
#define STACK_SIZE 0x400
#define STACK_POOL_SIZE 0x4000

uint32_t* msp_init;
uint32_t* LAST_ALLOCATED_ADDRESS;

thread threadArray[MAX_THREADS];
int currentThread;
int numThreadsRunning;
int kernelStarted = 0;

#define YIELD 0x4

void osYield(void){
	__asm("SVC #4");
}

extern void runFirstThread(void);

void print_success(void) {
      __asm("SVC #17");
}

void print_hello(void) {
      __asm("SVC #18");
}

void osKernelStart(void) {
      __asm("SVC #3");
}

void osKernelInitialize(void) {
    msp_init = *(uint32_t**)0x0;
    LAST_ALLOCATED_ADDRESS = msp_init;

    currentThread = 0;
    numThreadsRunning = 0;
}

void osSched(void) {
	// PendSV_Handler pushed R4-R11 (8 registers, 4 bytes each) below PSP without moving PSP
    threadArray[currentThread].sp = (uint32_t*)(__get_PSP() - 8*4);
    currentThread = (currentThread + 1) % numThreadsRunning;
    __set_PSP((uint32_t)threadArray[currentThread].sp);
}

uint32_t* allocate_space(void) {
	uint32_t new_address = (uint32_t)LAST_ALLOCATED_ADDRESS - STACK_SIZE;
	uint32_t pool_floor = (uint32_t)msp_init - STACK_POOL_SIZE;

    if (new_address < pool_floor) { return NULL; }

    LAST_ALLOCATED_ADDRESS = (uint32_t*)new_address;
    return LAST_ALLOCATED_ADDRESS;
}

int osCreateThreadWithDeadline(void (*fn)(void*), void* args, uint32_t timeslice_ms) {

	if (numThreadsRunning >= MAX_THREADS) { return 0; }

	uint32_t* space = allocate_space();
	if (space == NULL) { return 0; }

	else {
		space = space -1;
        *space = 1 << 24;

        space = space - 1;
        *space = (uint32_t)fn;

        // LR, R12, R3, R2, R1
        for (int i = 0; i < 5; i++) {
                space = space - 1;
                *space = 0xA;
        }

        space-= 1;
        *space = (uint32_t)args;

        // R11 -> R4
        for (int i = 0; i < 8; i++) {
                space = space - 1;
                *space = 0xA;
        }

        threadArray[numThreadsRunning].sp = space;
        threadArray[numThreadsRunning].thread_function = fn;
        threadArray[numThreadsRunning].timeslice = timeslice_ms;
        threadArray[numThreadsRunning].runtime = timeslice_ms;
        numThreadsRunning += 1;
        return 1;
	}
}

int osCreateThread(void (*fn)(void*), void* args) { return osCreateThreadWithDeadline(fn, args, DEFAULT_TIMESLICE_MS); }



void SVC_Handler_Main(unsigned int *svc_args)
{
      unsigned int svc_number;
      /*
       * Stack contains:
       * r0, r1, r2, r3, r12, r14, the return address and xPSR
       * First argument (r0) is svc_args[0]
       */
      svc_number = ((char *)svc_args[6])[-2];
      switch (svc_number)
      {
              case 17:
                      printf("Success!\r\n");
                      break;
              case 18:
                      printf("Hello from system call 18!\r\n");
                      break;
              case RUN_FIRST_THREAD:
            	  	  if (numThreadsRunning == 0) { break; }
            	  	  currentThread = 0;
            	  	  kernelStarted = 1;
            	  	  __set_PSP((uint32_t)threadArray[0].sp);
                      runFirstThread();
                      break;
              case YIELD:
            	    threadArray[currentThread].runtime = threadArray[currentThread].timeslice;
            	    SCB->ICSR |= 1<<28;
            	    __asm("isb");
            	    break;
              default: /* unknown SVC */
                      break;
      }
}

