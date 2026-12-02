/*
 Title: main.c
 Author: Allie Perna & Alex Yeakle
 Course: EGR 326
 Assignment: Final Project
 Instructor: Dr. Krug
 Description: Main function for the project
*/

#include "final_project.h"

volatile int HE_int = 0;
volatile int Reset = 0;
volatile int Confirm = 0;
volatile int Start = 0;
volatile int Hint = 0;

int main()
{
	main_setup();

	while (1)
	{

	}
}

void main_setup()
{
	Display_Init(); //set up LCD
	// Splash screen
	Draw_Bitmap((TFT_WIDTH - jeff->width) / 2, (TFT_HEIGHT - jeff->height) / 2,
                jeff);
	delayMS(4000);
	Fill_Screen(GRAY);

	SS_spi_init();	//set up seven segment

	LM_setup();  //large motor

	keypad_setup();

	sonar_setup();

	HE_setup();  //hall effect
	
	GPIO_setup();

	RE_setup(); //rotary encoder

	SM_setup(); //
	
}

void EXTI4_IRQHandler()
{
	for (volatile int i = 0; i < 30000; i++); // delay
	if (GPIOA->IDR & 0x10)
	{
		HE_int = 1;
	}
	EXTI->PR = 0x10;
}

void EXTI15_10_IRQHandler()
{
	for (volatile int i = 0; i < 30000; i++); // delay
	switch (GPIOC->IDR & 0xD800) {
	case 0x0800:
		Reset = 1;
		break;
	case 0x1000:
		Confirm = 1;
		break;
	case 0x4000:
		Start = 1;
		break;
	case 0x8000:
		Hint = 1;
		break;
	}

    	EXTI->PR = 0xD800;
}
