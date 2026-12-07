#include "gpio.h"

void GPIO_setup()
{
	__disable_irq();
	RCC -> AHB1ENR |= 0x7; //GPIOA,B,C
	RCC -> APB2ENR |= 0x4000; //syscfg

	GPIOA -> MODER &= ~0xC0000000;  //input PA15
	GPIOA -> PUPDR |= 0x40000000; //pullup
	
	GPIOB -> MODER &= ~0x300000; //input PB10
	GPIOB -> PUPDR |= 0x100000; //pullup
	
	GPIOC -> MODER &= ~0x3C00000; //input PC12,11
	GPIOC -> PUPDR |= 0x1400000;  //pullup
	
	SYSCFG -> EXTICR[3] &= ~0xF00F;
	SYSCFG -> EXTICR[2] &= ~0xFF00;
	SYSCFG -> EXTICR[3] |= 0x0002;  //set pins 15 for A, 12 for C
	SYSCFG -> EXTICR[2] |= 0x2100;  //set pin 11 for C, 10 for B
	EXTI->IMR |= 0x9C00;  //unmask 15,12,11,10
	EXTI->FTSR |= 0x9C00; //set falling edge
			    
	NVIC_EnableIRQ(EXTI15_10_IRQn);
	
	__enable_irq();
}
