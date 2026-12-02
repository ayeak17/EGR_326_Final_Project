#include "small_motor.h"

//PA9-12
//

void SM_wave(int step_time, int dir, int steps)
{
	if (dir > 0)
	{
		for (int x = 0; x < steps; x++)
		{
			for (int n = 0; n < 4; n++)
			{
				GPIOA->ODR |= (0x200 << n);
				delayMS(step_time);
				GPIOA->BSRR |= 0x1E000000;
			}
		}
	}

	else if (dir <= 0)
	{
		for (int x = 0; x < steps; x++)
	{
		for (int n = 0; n < 4; n++)
		{
			GPIOA->ODR |= (0x1000 >> n);
			delayMS(step_time);
			GPIOA->BSRR |= 0x1E000000;
		}
	}
	}
}


void SM_setup()
{
	RCC -> AHB1ENR |= 0x1; //GPIOA
	GPIOA -> MODER |= 0x1540000;  //motor phase outputs
}
