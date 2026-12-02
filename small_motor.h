#ifndef ROTARY_ENC_H
#define ROTARY_ENC_H

#include "stm32f4xx.h"
#include <stdio.h>
#include "systick_delay.h"

void SM_setup(void);
void SM_wave(int step_time, int dir, int steps);

#endif
