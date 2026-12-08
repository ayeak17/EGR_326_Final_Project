#include "hall_effect.h"

//PA4 - Hall effect

void HE_setup(void)
{
	__disable_irq();
	RCC -> AHB1ENR |= 0x1; //GPIOA
	RCC -> APB2ENR |= 0x4000; //syscfg
	
	GPIOA -> MODER &= ~0x10;  //input mode on PA4

	SYSCFG -> EXTICR[1] &= ~0x000F;  //set pin 4 of A
	EXTI->IMR |= 0x10;  //unmask 4
	EXTI->FTSR |= 0x10; //falling edge mode
	
	NVIC_EnableIRQ(EXTI4_IRQn);
	__enable_irq();
}
