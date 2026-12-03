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

int state = 0;
volatile int game_time = 300;  //game time in seconds
volatile int encoder_up = 0;
volatile int encoder_dn = 0;
int encoder_pos = 0;
int last_state = 0;
volatile int time_update = 0;

int main()
{
	main_setup();
	//move large motor to lock pos
	//move small motor to -180 deg
	//Neopixels off
	SS_clear(); //clear the seven segment
	intro();  //show intro sequence on lcd
	
	

	while (1)
	{
		switch (state)
		{
			case 0: //wait for start
				if (Start)
				{
					state = 1;
					Start = 0;
				}

				break; 

			case 1: //puzzle 1 setup
				Fill_Screen(GRAY);  //clear lcd
				Draw_String_Size(100, 100, "Vector jammed my distress signal! Sweep through the frequency spectrum to find it!", WHITE, BLACK, 1, &font_ubuntu_mono_24);
				//show timer on 7 seg
				//LEDs off

				//begin 5 min timer
				game_time = 300;
				update_game_time();  //show the time
				TIM13 -> CR1 = 0x1;

				state = 2;
				break;

			case 2: //Puzzle 1 - 
				//update time
				if (time_update)
				{
					update_game_time();
					time_update = 0;  //reset interrupt flag
				}
				
				int clk_val = 0;
        int dt_val = 0;

        if ((GPIOA->IDR & 0x100) != 0) {
					clk_val = 1;
        }
        if ((GPIOA->IDR & 0x80) != 0) {
					dt_val = 1;
            }
				if (clk_val != last_state) {
					if (clk_val == 0) {
						if (dt_val != clk_val) {
							encoder_pos = encoder_pos + 1;
              } 
						else {
							encoder_pos = encoder_pos - 1;
            }

						//write to motor
						//SM_wave(SM_speed, encoder_change, abs(encoder_change));
			
						if (encoder_pos > 100 && encoder_pos < 104)
						{
						//write all green to leds
							if (Confirm)
							{
								Draw_String_Size(100, 100, "Signal Locked!", WHITE, BLACK, 1, &font_ubuntu_mono_24);
					
								state = 3;
								Confirm = 0;
							}
						}
//				else if (encoder_pos > 120)
//				{
//					encoder_pos = 120;
//				}
//				else if (encoder_pos < 80)
//				{
//					encoder_pos = 80;
//				}
						else
						{
						//write to led
						//add more leds as we get closer
							if (Confirm) //ignore incorrect attempt
								Confirm = 0;
				}
			}
					last_state = clk_val;
		}
				break;
				
			case 3:  //set up puzzle 2
				//led off
				Fill_Screen(GRAY);
				Draw_String_Size(100, 100, "Vector placed a laser across the control center, find the correct distance away from the sensor to deactivate!", WHITE, BLACK, 1, &font_ubuntu_mono_24);
			break;
			
			case 4: //puzzle2
				if (time_update)
				{
					update_game_time();
					time_update = 0;  //reset interrupt flag
				}
				
				
			break;
		}
	}
}

void update_game_time()
{
	SS_send_digit(7, (game_time / 60), 1);
	SS_send_digit(6, ((game_time % 60) / 10), 0);
	SS_send_digit(5, ((game_time % 60) % 10), 0);
}
void intro()
{
	//show Gru picture
	Rotate_Display(1);  //rotate to landscape
	Draw_String_Size(50, 50, "KrugMinion and KandalaftMinion have been stolen by Vector! You must help save them!", WHITE, BLACK, 1, &font_ubuntu_mono_24);

	//show any other pics
	Draw_String_Size(200, 200, "Press START", WHITE, BLACK, 1, &font_ubuntu_mono_24);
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

	SM_setup(); //Small motor
	
	//Game timer setup
	RCC -> APB1ENR |= 0x80; //TIM13
	TIM13 -> PSC = 16000-1; 
	TIM13 -> ARR = 1000-1; //1000 ms = 1 s
	TIM13 -> CNT = 0;
	TIM13 -> EGR |= 0x1; //reinitialize
	TIM13 -> SR = ~0x1; //clear flag
	TIM13 -> DIER |= 0x1;  //update interrupt

	NVIC_EnableIRQ(TIM8_UP_TIM13_IRQn);
	
}

void TIM8_UP_TIM13_IRQHandler()
{
	if (TIM13 -> SR & 0x1)
	{
		TIM13 -> SR = ~0x1;
		(void)TIM13->SR;
		time_update = 1;
		game_time--; //decrement game clock seconds
	}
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
	
	if (GPIOB->IDR & 0x400)
		Reset = 1;
	if (GPIOC->IDR & 0x800)
		Confirm = 1;
	if (GPIOC->IDR & 0x1000)
		Start = 1;
	if (GPIOA->IDR & 0x8000)
		Hint = 1;
	
    	EXTI->PR = 0x9C00;
}

void EXTI9_5_IRQHandler()
{
	if (EXTI->PR & 0x100)  //rotary encoder
	{
		EXTI->PR = 0x100;  //clear interrupt flag
		for (volatile int i = 0; i < 30000; i++); // delay
		
		if ((GPIOA->IDR & 0x80) && encoder_dn == 0) //check dt for direction
		{
			encoder_up = 1;
		}
		else if (((GPIOA->IDR & 0x80) == 0) && encoder_up == 0)
			encoder_dn = 1;
	}
}
