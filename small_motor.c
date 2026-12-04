#include "small_motor.h"

//PA9-12

void SM_wave(int step_time, int dir, int steps)
{
	const uint16_t pins[4] = {0x0080, 0x0400, 0x0800, 0x1000}; // PA7, PA10, PA11, PA12
	if (dir > 0)
	{
		for (int x = 0; x < steps; x++)
		{
			for (int n = 0; n < 4; n++)
			{
				GPIOA->ODR |= pins[n];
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
			GPIOA->ODR |= pins[n];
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
