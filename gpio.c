#include "gpio.h"

void GPIO_setup()
{
	__disable_irq();
	RCC -> AHB1ENR |= 0x4; //GPIOC
	RCC -> APB2ENR |= 0x4000; //syscfg

	GPIOC -> MODER &= ~0xF3C00000; //input PC15,14,12,11
	GPIOC -> PUPDR |= 0x51400100;  //pullup
	
	SYSCFG -> EXTICR[3] &= ~0xFF0F;
	SYSCFG -> EXTICR[2] &= ~0xF000;
	SYSCFG -> EXTICR[3] |= 0x2202;  //set pins 15,14,12 of C
	SYSCFG -> EXTICR[2] |= 0x2000;  //set pin 11 of C
	EXTI->IMR |= 0xD8;  //unmask 15,14,12,11
	EXTI->FTSR |= 0xD8; //set falling edge
			    
	NVIC_EnableIRQ(EXTI15_10_IRQn);
	__enable_irq();
}
