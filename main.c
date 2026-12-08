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
char str[100];

int encoder_pos = 0;
int last_encoder_pos = 0;
volatile int time_update = 0;

float distance = 0;
volatile int loading_bar_update = 0;
uint8_t loading_bar[6];
int barpos = 0;

int p3_code[4];
int key_pressed = 0;
int guess[4];
int cnt = 0;

int main()
{
	main_setup();
	reset();  //set up for round
	
	while (1)
	{
		//update time
		if (time_update)
		{
			time_update = 0;  //reset interrupt flag
			SS_clear();
			update_game_time();
			
			if (game_time == 0)
			{
				//red led on
				TIM13->CR1 &= ~0x1;
				Draw_String_Size(150, 120, "Failure", RED, WHITE, 2, &font_ubuntu_mono_24);
				Draw_String_Size(150, 180, "Press RESET", RED, WHITE, 1, &font_ubuntu_mono_24);
				state = -1;
			}
		}
		
		switch (state)
		{
			case 0: //wait for start
				//move small motor to 0 deg at hall effect
				if (!HE_int)
				{
					SM_drive(SM_SPEED, -1, 8);
				}
				
				if (HE_int)
				{
					NVIC_DisableIRQ(EXTI4_IRQn); //disable hall effect interrupt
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
				Draw_String_Size(10, 10, "Vector jammed my distress signal! Sweep through the frequency spectrum to find it!", WHITE, BLACK, 1, &font_ubuntu_mono_24);
				//show timer on 7 seg
				//LEDs off

				//begin 5 min timer
				game_time = 300;
				update_game_time();  //show the time
				TIM13 -> CR1 = 0x1;  //begin counting

				state = 2;
				break;

			case 2: //Puzzle 1 - 
				
				last_encoder_pos = encoder_pos;
				encoder_pos = TIM1->CNT;  //read encoder value
				if (encoder_pos > 100)
				{
					encoder_pos = 100;
				}
				else if (encoder_pos < 0)
				{
					encoder_pos = 0;
				}
				
				//write to motor
				int change = encoder_pos - last_encoder_pos;
				SM_drive(SM_SPEED, change, abs(change));
			
						if (encoder_pos > 49 && encoder_pos < 55)
						{
						//write all green to leds
							if (Confirm)
							{
								Draw_String_Size(100, 100, "Signal Locked!", WHITE, BLACK, 1, &font_ubuntu_mono_24);
								TIM13->CR1 &= ~0x1;  //pause game timer
								TIM13->SR = ~0x1;
								SS_send_digit(7, 0xA, 0);
								SS_send_digit(6, 0xA, 0);
								SS_send_digit(5, 0xA, 0);
								state = 3;
								Confirm = 0;
							}
						}
						else
						{
						//write to led
						//add more leds as we get closer
							if (Confirm) //ignore incorrect attempt
							{
								Confirm = 0;
							}
				}
			
				break;
				
			case 3:  //set up puzzle 2
				//led off
				Fill_Screen(GRAY);
				Draw_String_Size(10, 10, "Vector placed a laser across the control center, find the correct distance away from the sensor to deactivate!", WHITE, BLACK, 1, &font_ubuntu_mono_24);
			
				//Use TIM13 CH1 for 416 ms count for loading bar
				TIM13->SR = ~0x2;  //clear any CC1 pending
				TIM13->DIER |= 0x2;  //enable CC1 interrupt
				TIM13->CR1 |= 0x1;
				state = 4;
			break;
			
			case 4: //puzzle2
				
				if (loading_bar_update)
				{
					distance = sonar_read_distance();
					loading_bar_update = 0;
					if (distance < 11.5 && distance > 8.5)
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
					
					//SS_clear();
					SS_send_data(7, 0x00);
					SS_send_data(6, loading_bar[0]);
					SS_send_data(5, loading_bar[1]);
					SS_send_data(4, loading_bar[2]);
					SS_send_data(3, loading_bar[3]);
					SS_send_data(2, loading_bar[4]);
					SS_send_data(1, loading_bar[5]);
					SS_send_data(0, 0x00);
					
					if (barpos > 4)  //success
					{
						//blink green led
						Draw_String_Size(100, 100, "Laser defeated!", WHITE, BLACK, 1, &font_ubuntu_mono_24);
						TIM13->CR1 &= ~0x1;  //pause game timer
						TIM13->SR = ~0x1;
						TIM13->DIER &= ~0x2;
						SS_send_digit(7, 0xA, 0);
						SS_send_digit(6, 0xA, 0);
						SS_send_digit(5, 0xA, 0);
						state = 5;  
					}
				}
				
			break;
				
			case 5: //set up puzzle 3
				//LEDs off
				Fill_Screen(GRAY);
				Draw_String_Size(10, 10, "Enter 4-digit Deactivation code to release KrugMinion and KandalaftMinion", WHITE, BLACK, 1, &font_ubuntu_mono_24);
				Draw_String_Size(80, 100, "[ _ _ _ _ ]", WHITE, BLACK, 1, &font_ubuntu_mono_24);
				TIM13->CR1 |= 0x1;
				cnt = 0;
				
				state = 6;
			break;
			
			case 6: //puzzle 3
				key_pressed = read_keypad();
				if (key_pressed && cnt < 4)
				{
					if (key_pressed == 11)
						guess[cnt] = 0;
					else if (key_pressed < 10)
					{
						guess[cnt] = key_pressed;
					}
					else
						continue;
					
					//buzzer sound
					
					switch (cnt) {
						case 0: 
							Draw_String_Size(80, 100,  "[ * _ _ _ ]", WHITE, BLACK, 1, &font_ubuntu_mono_24);
						break;
						case 1:
							Draw_String_Size(80, 100,  "[ * * _ _ ]", WHITE, BLACK, 1, &font_ubuntu_mono_24);
						break;
						case 2:
							Draw_String_Size(80, 100,  "[ * * * _ ]", WHITE, BLACK, 1, &font_ubuntu_mono_24);
						break;
						case 3:
							Draw_String_Size(80, 100,  "[ * * * * ]", WHITE, BLACK, 1, &font_ubuntu_mono_24);
						break;
					}
					cnt++;
				}
				
				if (Hint)
				{
					Draw_String_Size(10, 200,  "HINT: Vector's favorite year: 201_", WHITE, BLACK, 1, &font_ubuntu_mono_24);
					game_time -= 15;
				}
				
				if (Confirm && cnt == 4)
				{
					int correct = 1;
					for (int n = 0; n < 3; n++)
					{
						if (guess[n] != p3_code[n])
						{
							correct = 0;
						}
					}
					if (!correct)
					{
						//flash LED red
							//show Vector
							Draw_String_Size(200, 60,  "OH YEAH!", WHITE, BLACK, 1, &font_ubuntu_mono_24);
							delayMS(1000);
							state = 5;
							continue;
					}
					else
					{
						Draw_String_Size(100, 100,  "Correct!", WHITE, BLACK, 1, &font_ubuntu_mono_24);
						state = 7;
					}
				}
			break;
				
			case 7:  //victory
				TIM13->CR1 &= ~0x1; //Stop the timer
			
				//display victory screen
				Fill_Screen(GREEN);
				Draw_String_Size(10, 10,  "KrugMinion and KandalaftMinion have been saved!", WHITE, BLACK, 1, &font_ubuntu_mono_24);
				uint16_t best_time = EEPROM_read_best();
				if (game_time < best_time)
				{
					Draw_String_Size(10, 50,  "New best time!", WHITE, BLACK, 1, &font_ubuntu_mono_24);
					EEPROM_write_best(game_time);
				}
				//Move big motor to unlock pos
				if (EEPROM_read_lock_pos())
				{
					LM_wave(LM_SPEED, -1, 18);
					EEPROM_write_lock_pos(0);  //unlocked
				}
			
				state = 8;
			break;
				
			case 8:
				if (Reset)
				{
					reset();
					state = 0;
				}
			break;
			
			default:  //timeout
				if (Reset)
				{
					reset();
					state = 0;
					
				}
			break;					
		}
	}
}

void reset()
{
	//Neopixels off
	SS_clear();
	Fill_Screen(YELLOW);
	intro();  //show intro sequence on lcd
	Reset = 0;
	Confirm = 0;
	Start = 0;
	Hint = 0;
	game_time = 300;
	encoder_pos = 0;
	last_encoder_pos = 0;
	time_update = 0;
	distance = 0;
	loading_bar_update = 0;
	barpos = 0;
	guess[0] = -1;
	guess[1] = -1;
	guess[2] = -1;
	guess[3] = -1;
	key_pressed = 0;
	cnt = 0;
	
	//move dial off of hall effect
	SM_drive(SM_SPEED, 1, 10);
	NVIC_EnableIRQ(EXTI4_IRQn);  //re-enable hall effect intrpt
	
	//lock door
	if (!EEPROM_read_lock_pos())
	{
		LM_wave(LM_SPEED, 1, 18);
		EEPROM_write_lock_pos(1);  //locked
	}
}

void update_game_time()
{
	SS_send_digit(7, (game_time / 60), 1);
	SS_send_digit(6, ((game_time % 60) / 10), 0);
	SS_send_digit(5, ((game_time % 60) % 10), 0);
	SS_send_digit(4, 0xF, 0);
	SS_send_digit(3, 0xF, 0);
	SS_send_digit(2, 0xF, 0);
	SS_send_digit(1, 0xF, 0);
	SS_send_digit(0, 0xF, 0);
}
void intro()
{
	//show Gru picture
	Draw_String_Size(10, 10, "KrugMinion and KandalaftMinion have been stolen by Vector! You must help save them!", WHITE, BLACK, 1, &font_ubuntu_mono_24);
	
	//Show stored best time
	uint16_t best = EEPROM_read_best();
	sprintf(str, "Best Time: %d:%d%d", (best/60), ((best % 60) / 10), ((best % 60) % 10));
	Draw_String_Size(50, 120, str, WHITE, BLACK, 1, &font_ubuntu_mono_24);

	//show any other pics
	Draw_String_Size(50, 150, "Press START", WHITE, BLACK, 1, &font_ubuntu_mono_24);
}

void main_setup()
{
	Display_Init(); //set up LCD
	Rotate_Display(1);  //rotate to landscape
	// Splash screen
	Draw_Bitmap((TFT_WIDTH - jeff->width) / 2, (TFT_HEIGHT - jeff->height) / 2,
                jeff);
	delayMS(4000);

	SS_spi_init();	//set up seven segment

	LM_setup();  //large motor

	keypad_setup();

	sonar_setup();

	HE_setup();  //hall effect
	
	GPIO_setup();

	Rotary_Encoder_Init();

	SM_setup(); //Small motor
	
	Neopixel_Init();
	
	EEPROM_setup();
	
	p3_code[0] = 2;
	p3_code[1] = 0;
	p3_code[2] = 1;
	p3_code[3] = 0;
	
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
	if ((GPIOA->IDR & 0x10) == 0)
	{
		HE_int = 1;
	}
	EXTI->PR = 0x10;
}

void EXTI15_10_IRQHandler()
{
	for (volatile int i = 0; i < 30000; i++); // delay
	
	if ((GPIOB->IDR & 0x400) == 0)
		Reset = 1;
	if ((GPIOC->IDR & 0x800) == 0)
		Confirm = 1;
	if ((GPIOC->IDR & 0x1000) == 0)
		Start = 1;
	if ((GPIOA->IDR & 0x8000) == 0)
		Hint = 1;
	
  EXTI->PR = 0x9C00;
}
