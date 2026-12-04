#ifndef SMALL_MOTOR_H
#define SMALL_MOTOR_H

#include "stm32f4xx.h"
#include <stdio.h>
#include "systick_delay.h"

void SM_setup(void);
void SM_drive(int step_time, int dir, int steps);

#endif
