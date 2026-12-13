#include "neopixel.h"

//Logic 0: 0.4us on, .85us off -> CCR = 6.4 cnts = 6
//Logic 1: 0.8us on, .45us off -> CCR = 13.6 cnts = 14

volatile int tflag = 0;
static uint32_t color_reg[8];  //BGR order (last byte empty)

void Neopixel_Init(void)
{
	SysTick_Init();
	
	RCC->APB1ENR |= 0x4; //TIM4
	RCC->APB2ENR |= 0x4000;  //syscfg

	GPIOB->MODER |= 0x8001;  //PB7
	GPIOB->AFR[0] |= 0x20000000;
	GPIOB->BSRR |= 0x10000;

	TIM4 -> PSC = 0;   //no prescaler needed - each tick 62.5ns
	TIM4 -> ARR = 19;  //period of 1250ns (1.25us)
	TIM4 -> CNT = 0;
	//Using CH2
	TIM4 -> DIER = 0x1;  //Update Interrupt enable
	TIM4 -> CCMR1 = 0x6800;  //PWM Mode 1 (CH2) and preload enabled
	TIM4 -> CCER |= 0x10;   //enable CH2 output
	TIM4 -> CCR2 = 0;  //set duty cycle
	TIM4 -> CR1 = 0x80; //enable auto-reload preload
	TIM4 -> CR1 |= 0x1; //enable counter 
		
}

void Neopixel_reset()
{
	TIM4 -> CCR2 = 0;  //duty cycle to 0
	TIM4->EGR |= 0x1;  //generate update event
	TIM4->SR &= ~0x1;  //clear update interrupt flag
	
	// Wait 240 PWM cycles (240 * 1.25 us = 300 us)
	for (uint16_t i = 0; i < 240; i++)
	{
		while ((TIM4->SR & 0x1) == 0); // Wait for next timer period
		TIM4->SR &= ~0x1;              // Clear update 
	}
}

void Neopixel_0()
{
	TIM4->CCR2 = 6;  //DC for logic 0
	TIM4->EGR |= 0x1;  //generate update event
	TIM4->SR &= ~0x1;  //clear update interrupt flag
	
	TIM4->CCR2 = 0;  //queue DC 0 so the line idles low (changes at overflow)
	
	while (!(TIM4->SR & 0x1));  //wait for overflow
	TIM4->SR &= ~0x1;  //clear update interrupt flag
}

void Neopixel_1()
{
	TIM4->CCR2 = 14;
	TIM4->EGR |= 0x1;  //generate update event
	TIM4->SR &= ~0x1;  //clear update interrupt flag
	
	TIM4->CCR2 = 0;  //queue DC 0 so the line idles low (changes at overflow)
	
	while (!(TIM4->SR & 0x1));  //wait for overflow
	TIM4->SR &= ~0x1;  //clear update interrupt flag
}

//void TIM3_IRQHandler(void)
//{
//	if ((TIM3->SR & 0x1) && TIM3->CCR1 != 0)  //update (overflow)
//	{
//		tflag = 1;
//		TIM3->SR &= ~0x1;  //clear update interrupt flag
//	}

//}

void Neopixel_send_byte(uint8_t byte)
{
	for (int n = 7; n >= 0; n--)
	{
		if ((byte >> n) & 1)
			Neopixel_1();
		else
			Neopixel_0();
	}
}

//write 24 bits at once to command 1 neopixel to turn on
void Neopixel_write_color(uint8_t r, uint8_t g, uint8_t b)
{
	__disable_irq();
	
	Neopixel_send_byte(g);
	Neopixel_send_byte(r);
	Neopixel_send_byte(b);

	__enable_irq();
}

//write 3 * 8 = 24 bytes at once to turn on entire strip
void Neopixel_write_8(uint8_t r, uint8_t g, uint8_t b)
{
	for (int i = 0; i < 8; i++)
	{
		Neopixel_write_color(r, g, b);
	}
	Neopixel_reset();
}

//turn on a specific LED at position pos (0-7) with color rgb
void Neopixel_write_position(int pos, uint8_t r, uint8_t g, uint8_t b)
{
	if (pos > -1 && pos < 8)
		color_reg[pos] = ((uint32_t)r | ((uint32_t)g << 8) | ((uint32_t)b << 16));
	for (int n = 0; n < 8; n++)
	{
		uint8_t out_r = (uint8_t)(color_reg[n]);
		uint8_t out_g = (uint8_t)(color_reg[n] >> 8);
		uint8_t out_b = (uint8_t)(color_reg[n] >> 16);
		Neopixel_write_color(out_r, out_g, out_b);
	}
	Neopixel_reset();
}

//Clear (turn off) the entire strip
void Neopixel_clear()
{
	GPIOB->BSRR |= 0x1;
	for (int n = 0; n < 8; n++)
	{
		color_reg[n] = 0;
	}
	for (int n = 0; n < 8; n++)
	{
		Neopixel_write_color(0,0,0);
	}
	Neopixel_reset();
	GPIOB->BSRR |= 0x10000;
}






