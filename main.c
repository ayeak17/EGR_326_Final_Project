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
int encoder_pos = 0;
int last_encoder_pos = 0;
volatile int time_update = 0;

volatile int loading_bar_update = 0;
uint8_t loading_bar[6];
int barpos = 0;

int main()
{
	main_setup();
	//Neopixels off
	SS_clear(); //clear the seven segment
	intro();  //show intro sequence on lcd
	
	

	while (1)
	{
		switch (state)
		{
			case 0: //wait for start
				//move large motor to lock pos
				//move small motor to 0 deg at hall effect
				if (!HE_int)
				{
					SM_drive(SM_SPEED, -1, 4);
				}
				
			
				if (Start)
				{
					state = 1;
					Start = 0;
					HE_int = 0;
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
				TIM13 -> CR1 = 0x1;  //begin counting

				state = 2;
				break;

			case 2: //Puzzle 1 - 
				//update time
				if (time_update)
				{
					update_game_time();
					time_update = 0;  //reset interrupt flag
				}
				last_encoder_pos = encoder_pos;
				encoder_pos = TIM1->CNT;  //read encoder value
				if (encoder_pos > 21)
				{
					encoder_pos = 21;
				}
				else if (encoder_pos < 0)
				{
					encoder_pos = 0;
				}
				
				//write to motor
				int change = encoder_pos - last_encoder_pos;
				SM_drive(SM_SPEED, change, abs(change));
			
						if (encoder_pos > 11 && encoder_pos < 15)
						{
						//write all green to leds
							if (Confirm)
							{
								Draw_String_Size(100, 100, "Signal Locked!", WHITE, BLACK, 1, &font_ubuntu_mono_24);
					
								state = 3;
								Confirm = 0;
							}
						}
						else
						{
						//write to led
						//add more leds as we get closer
							if (Confirm) //ignore incorrect attempt
								Confirm = 0;
				}
			
				break;
				
			case 3:  //set up puzzle 2
				//led off
				Fill_Screen(GRAY);
				Draw_String_Size(100, 100, "Vector placed a laser across the control center, find the correct distance away from the sensor to deactivate!", WHITE, BLACK, 1, &font_ubuntu_mono_24);
			
				//Use TIM13 CH1 for 416 ms count for loading bar
				TIM13->SR = ~0x2;  //clear any CC1 pending
				TIM13->DIER |= 0x2;  //enable CC1 interrupt
			break;
			
			case 4: //puzzle2
				
				if (time_update)
				{
					SS_clear();
					update_game_time();
					time_update = 0;  //reset interrupt flag
				}
				
				int dist = sonar_read_distance();
				if (loading_bar_update)
				{
					loading_bar_update = 0;
					if (dist < 11.5 && dist > 8.5)
					{
						loading_bar[barpos] = 0x1;  //segment G
						barpos++;
					}
					else
					{
						//set all to segment D
						loading_bar[0] = 0x8;
						loading_bar[1] = 0x8;
						loading_bar[2] = 0x8;
						loading_bar[3] = 0x8;
						loading_bar[4] = 0x8;
						loading_bar[5] = 0x8;
						barpos = 0;
					}
					
					SS_clear();
					SS_send_data(6, loading_bar[0]);
					SS_send_data(5, loading_bar[1]);
					SS_send_data(4, loading_bar[2]);
					SS_send_data(3, loading_bar[3]);
					SS_send_data(2, loading_bar[4]);
					SS_send_data(1, loading_bar[5]);
					
					if (barpos > 4)  //success
					{
						//blink green led
						Draw_String_Size(100, 100, "Laser defeated!", WHITE, BLACK, 1, &font_ubuntu_mono_24);
						state = 5;  
					}
				}
				else
				{
					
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

	Rotary_Encoder_Init();

	SM_setup(); //Small motor
	
	//Game timer setup
	RCC -> APB1ENR |= 0x80; //TIM13
	TIM13 -> PSC = 16000-1; 
	TIM13 -> ARR = 1000-1; //1000 ms = 1 s
	TIM13 -> CNT = 0;
	TIM13 -> CCMR1 = 0x10;  //output compare on CH1
	TIM13 -> CCER = 0x1;  //enable CH1
	TIM13 -> CCR1 = 417;  //value for puzzle2 delay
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
	else if (TIM13 -> SR & 0x2)
	{
		TIM13 -> SR = ~0x2;
		(void)TIM13->SR;
		loading_bar_update = 1;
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
