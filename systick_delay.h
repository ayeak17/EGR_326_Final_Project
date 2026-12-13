#ifndef SYSTICK_DELAY_H
#define SYSTICK_DELAY_H

//Project-wide systick delay functions

#include "stm32f4xx.h"
#include <stdio.h>

void SysTick_Init(void);
void delayMS(uint16_t n);
void delayMicroS(uint16_t n);

#endif
