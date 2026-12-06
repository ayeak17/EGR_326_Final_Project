#include "small_motor.h"

//PA7,10-12

void SM_drive(int step_time, int dir, int steps)
{
	const uint16_t step_states[4] = {0x880, 0xC00, 0x1400, 0x1080}; // PA7, PA10, PA11, PA12
	if (dir > 0)
	{
		for (int x = 0; x < steps; x++)
		{
			for (int n = 0; n < 4; n++)
			{
				GPIOA->ODR |= step_states[n];
				delayMS(step_time);
				GPIOA->BSRR |= 0x1C800000;
			}
		}
	}

	else if (dir <= 0)
	{
		for (int x = 0; x < steps; x++)
	{
		for (int n = 3; n >= 0; n--)
		{
			GPIOA->ODR |= step_states[n];
			delayMS(step_time);
			GPIOA->BSRR |= 0x1C800000;
		}
	}
	}
}


void SM_setup()
{
	RCC -> AHB1ENR |= 0x1; //GPIOA
	GPIOA -> MODER |= 0x1504000;  //motor phase outputs
}
