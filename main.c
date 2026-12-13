/*
 Title: main.c
 Author: Allie Perna & Alex Yeakle
 Course: EGR 326
 Assignment: Final Project
 Instructor: Dr. Krug
 Description: Main function for the project
*/

#include "final_project.h"

// Interrupt variables
volatile int HE_int = 0;
volatile int Reset = 0;
volatile int Confirm = 0;
volatile int Start = 0;
volatile int Hint = 0;
volatile int time_update = 0;  
volatile int led_update = 0;

int state = 0;  //main state machine state
volatile int game_time = 300;  //game time in seconds (gets updated in IRQ)
char str[100]; //general use string
int iwdg_cnt = 0; //how many times # has been pressed to disable kicking the dog
int iwdg_run = 1; //Kick the dog by default

// Puzzle 1 variables
int encoder_pos = 0;  //calculated position of rotary encoder
int last_encoder_pos = 0;  //previous rotary encoder position
int fstate = 0;  //Neopixel on/off state

// Puzzle 2 variables
float distance = 0;  //sonar current distance
volatile int loading_bar_update = 0;  //loading bar printing interrupt 
uint8_t loading_bar[6];  //values to be displayed for loading bar
int barpos = 0;  //loading bar counter

int p3_code[4];  //puzzle 3 correct code
int key_pressed = 0;  //keypad current value
int guess[4];  //user entered code
int cnt = 0;  //counter

int main()
{
	main_setup();  //initialize everything
	reset();  //set up for round
	IWDG_Init();  //enable the watchdog
	
	while (1)
	{
		if (time_update) //update time on 7 seg
		{
			time_update = 0;  //reset interrupt flag
			SS_clear();  //clear the 7 seg
			update_game_time();  //print current game time to screen
			
			if (game_time == 0)  //out of time - game over
			{
				Neopixel_write_8(255,0,0);  //show RED on LEDs
				TIM13->CR1 &= ~0x1;  //stop the game timer
				Draw_Bitmap(30, 30, fail);  //show the failure picture
				Draw_String_Size(100, 120, "GAME OVER", RED, WHITE, 2, &font_ubuntu_mono_24);
				Draw_String_Size(150, 180, "Press RESET", RED, WHITE, 1, &font_ubuntu_mono_24);
				state = -1;  //wait for reset
			}
		}
		
		key_pressed = read_keypad(); //read the keypad to check for IWDG disable sequence
			if (key_pressed == 10) //'*'
			{
				++iwdg_cnt;
				if (iwdg_cnt >= 3)
				{
					iwdg_run = 0;  //disable kicking the dog
					iwdg_cnt = 0;
				}
			}
			if (key_pressed == 12) //'#'
			{
				iwdg_run = 1;  //re-enable kick
			}
			
		//kick the dog bark bark
		if (iwdg_run)
			IWDG_Kick();
		
		switch (state)
		{
			case 0: //wait for start
				if (!HE_int)
				{
					SM_drive(SM_SPEED, -1, 8); //move small motor to 0 deg at hall effect
				}
				
				if (HE_int)
				{
					NVIC_DisableIRQ(EXTI4_IRQn); //disable hall effect interrupt 
				}
			
				if (Start)  //start button pressed
				{
					write_buzzer(4000, 10);  //button sound
					state = 1;  //move to next state
					Start = 0;
					HE_int = 0;
					Confirm = 0;
					Reset = 0;
					Hint = 0;
				}
				
				if (Reset)  //lock override mode (for testing)
				{
					if (Hint)
					{
						Draw_String_Size(0, 120, "Best time reset and door unlocked", WHITE, BLACK, 1, &font_ubuntu_mono_24);
						if (EEPROM_read_lock_pos())
						{
							EEPROM_write_lock_pos(0);   //write unlock position
							LM_wave(LM_SPEED, -1, 18);  //unlock
						}
						EEPROM_write_best(300);  //write a best time of 300 sec = 5 min
						delayMS(4000);
						Fill_Screen(YELLOW);
						intro();  //display introduction again
						
					}
					Hint = 0;
					Reset = 0;
				}
					

				break; 

			case 1: //puzzle 1 setup
				Fill_Screen(YELLOW);  //clear lcd
				Draw_String_Size(0, 0, "Vector jammed the distress signal! Sweep through the frequency spectrum to find it!", BLACK, YELLOW, 1, &font_ubuntu_mono_24);
				Draw_String_Size(0, 140, "Press CONFIRM to lock signal", BLUE, YELLOW, 1, &font_ubuntu_mono_24);
				Neopixel_clear(); //LEDs off

				//begin 5 min timer
				game_time = 300;
				update_game_time();  //show the time
				TIM13 -> CR1 = 0x1;  //begin counting
				TIM12 -> DIER |= 0x1; //enable interrupt for LED blink

				state = 2;
				break;

			case 2: //Puzzle 1 - 
				last_encoder_pos = encoder_pos;
				encoder_pos = TIM1->CNT;  //read encoder value
				if (encoder_pos > 120)  //left side of dial (CCW)
				{
					encoder_pos = 0;
				}
				else if (encoder_pos > 96)  //right side of dial (CW)
				{
					encoder_pos = 96;
				}	
				
				//write to motor
				int change = encoder_pos - last_encoder_pos;  //how much to move motor
				int delta = abs(52 - encoder_pos);  //how far away dial is from goal for led blink
				TIM12->ARR = map(delta, 0, 52, 20, 500);  //set the ARR to a value between 20-500ms based on absolute distance from 52
				if (TIM12->CNT > TIM12->ARR)  //do not allow the count to exceed the new ARR
					TIM12->CNT = 0;
				
				SM_drive(SM_SPEED, change, abs(change));  //drive the motor to new position

				if (led_update)  //led blink based on TIM12 settings
				{
					led_update = 0;
					if (fstate)  //if it's on, turn it off
					{
						fstate = 0;
						Neopixel_clear();
					}
					else
					{
						fstate = 1;
						Neopixel_write_8(255,255,0); //yellow
					}
				}
			
						if (encoder_pos > 49 && encoder_pos < 55)  //within goal range
						{
						//write all green to leds
							Neopixel_write_8(0, 255, 0);
							Neopixel_write_8(255,255,0);
							if (Confirm)  //Confirm button pressed
							{
								write_buzzer(4000, 10);  //button sound
								Draw_String_Size(80, 100, "Signal Locked!", WHITE, BLACK, 1, &font_ubuntu_mono_24);
								TIM13->CR1 &= ~0x1;  //pause game timer
								TIM13->SR = ~0x1;    //reset any pending interrupt
								SS_send_digit(7, 0xA, 0); //blank timer digits for transition
								SS_send_digit(6, 0xA, 0);
								SS_send_digit(5, 0xA, 0);
								state = 3;
								Confirm = 0;
							}
						}
						else
						{
							if (Confirm) //ignore incorrect attempt
							{
								Confirm = 0;
							}
				}
			
				break;
				
			case 3:  //set up puzzle 2
				Neopixel_clear(); //led off
				Fill_Screen(YELLOW);
				Draw_String_Size(0, 60, "Vector placed a laser across the control center, find the correct distance away from the sensor to deactivate!", BLACK, YELLOW, 1, &font_ubuntu_mono_24);
			
				//Use TIM13 CH1 for 416 ms count for loading bar
				TIM13->SR = ~0x2;  //clear any CC1 pending
				TIM13->DIER |= 0x2;  //enable CC1 interrupt
				TIM13->CR1 |= 0x1;  //resume game timer
				state = 4;
			break;
			
			case 4: //puzzle2
				
				if (loading_bar_update)  
				{
					distance = sonar_read_distance();
					loading_bar_update = 0;  //reset interrupt variable
					if (distance < 11.5 && distance > 8.5) //if within goal range, set current segment
					{
						loading_bar[barpos] = 0x1;  //segment G (middle segment)
						barpos++;  //increment counter
					}
					else  //if distance falls outside of goal range, reset progres made
					{
						//set all to segment D (bottom segment)
						loading_bar[0] = 0x8;
						loading_bar[1] = 0x8;
						loading_bar[2] = 0x8;
						loading_bar[3] = 0x8;
						loading_bar[4] = 0x8;
						loading_bar[5] = 0x8;
						barpos = 0;
					}
					// write all segments at once	
					SS_send_data(7, 0x00);
					SS_send_data(6, loading_bar[0]);
					SS_send_data(5, loading_bar[1]);
					SS_send_data(4, loading_bar[2]);
					SS_send_data(3, loading_bar[3]);
					SS_send_data(2, loading_bar[4]);
					SS_send_data(1, loading_bar[5]);
					SS_send_data(0, 0x00);
					
					if (barpos > 5)  //success
					{
						//blink green led
						Neopixel_write_8(0, 255, 0);
						Draw_String_Size(100, 100, "Laser defeated!", WHITE, BLACK, 1, &font_ubuntu_mono_24);
						TIM13->CR1 &= ~0x1;  //pause game timer
						TIM13->SR = ~0x1;    //clear any pending interrupt
						TIM13->DIER &= ~0x2; 
						SS_send_digit(7, 0xA, 0);  //blank digits for transition
						SS_send_digit(6, 0xA, 0);
						SS_send_digit(5, 0xA, 0);
						Confirm = 0;
						Hint = 0;
						state = 5;  
					}
				}
				
			break;
				
			case 5: //set up puzzle 3
				Neopixel_clear(); //LEDs off
				Fill_Screen(YELLOW);
				Draw_String_Size(0, 0, "Enter 4-digit Deactivation code to release KrugMinion and KandalaftMinion", BLACK, YELLOW, 1, &font_ubuntu_mono_24);
				Draw_String_Size(80, 100, "[ _ _ _ _ ]", WHITE, BLACK, 1, &font_ubuntu_mono_24);
				Draw_String_Size(10, 140, "Press CONFIRM to enter", BLUE, YELLOW, 1, &font_ubuntu_mono_24);
				TIM13->CR1 |= 0x1;  //resume game timer
				cnt = 0;  //reset counter
				
				state = 6;
			break;
			
			case 6: //puzzle 3
				if (key_pressed && cnt < 4)  
				{
					if (key_pressed == 11)
						guess[cnt] = 0;
					else if (key_pressed < 10)
					{
						guess[cnt] = key_pressed;  //store the keypad press
					}
					else
						continue;
					
					//button sound
					write_buzzer(4000, 10);
					
					switch (cnt) {  //show button has been pressed and number stored on LCD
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
				
				if (Hint)  //hint button pressed, display hint
				{
					Hint = 0;
					write_buzzer(4000, 10);
					Draw_String_Size(0, 170,  "HINT: Vector's favorite year: 201_", BLUE, YELLOW, 1, &font_ubuntu_mono_24);
					game_time -= 15;
				}
				
				if (Confirm && cnt == 4)  //confirm button pressed and 4 digits entered
				{
					Confirm = 0;
					write_buzzer(4000, 10);  //button sound
					int correct = 1;  //assume correct
					for (int n = 0; n < 4; n++)
					{
						if (guess[n] != p3_code[n])
						{
							correct = 0; //if a digit doesn't match, set flag flase
						}
					}
					if (!correct)
					{ //incorrect code sequence
							Neopixel_write_8(255,0,0); //flash LED red
							delayMS(500);
							Neopixel_clear();
							delayMS(500);
							Neopixel_write_8(255,0,0); 
							delayMS(500);
							Neopixel_clear();
							delayMS(500);
							Neopixel_write_8(255,0,0); 
							delayMS(500);
							Neopixel_clear();
							
						
							Draw_Bitmap(0, 20, vector);  
							Draw_String_Size(200, 60,  "OH YEAH!", RED, WHITE, 1, &font_ubuntu_mono_24);
							delayMS(2000);
							state = 5;
							continue;  //redraw from puzzle 3 setup state
					}
					else
					{  //correct code entered
						Draw_String_Size(100, 130,  "Correct!", WHITE, BLACK, 1, &font_ubuntu_mono_24);
						state = 7;
					}
				}
				else if (Confirm)   //ignore incomplete attempts
					Confirm = 0;
			break;
				
			case 7:  //victory state
				TIM13->CR1 &= ~0x1; //Stop the timer
			
				//display victory screen
				Fill_Screen(GREEN);
				Draw_String_Size(0, 10,  "KrugMinion and KandalaftMinion have been saved!", BLACK, GREEN, 1, &font_ubuntu_mono_24);
				Draw_String_Size(0, 80,  "Press RESET to play again", BLUE, GREEN, 1, &font_ubuntu_mono_24);
			
				//Move big motor to unlock pos after checking that its locked
				if (EEPROM_read_lock_pos())
				{
					LM_wave(LM_SPEED, -1, 18); //unlock
					EEPROM_write_lock_pos(0);  //write unlocked
					Draw_String_Size(120, 210,  "Unlocked", BLACK, GREEN, 1, &font_ubuntu_mono_24);
				}
				
				uint16_t best_time = EEPROM_read_best();  //read the stored best time out of eeprom
				if (300-game_time < best_time)
				{
					Draw_String_Size(100, 120,  "New best time!", WHITE, BLACK, 1, &font_ubuntu_mono_24);
					EEPROM_write_best(300-game_time);
				}
				
			
				state = 8;
			break;
				
			case 8:  //end state - wait for reset
				if (Reset)
				{
					Reset = 0;
					write_buzzer(4000, 10);  //button sound
					reset();
					state = 0;
				}
			break;
			
			default:  //timeout
				
				if (Reset)
				{
					Reset = 0;
					write_buzzer(4000, 10);  //button sound
					reset();
					state = 0;
					
				}
			break;					
		}
	}
}

void reset()  //reset all variables and restart from the beginning
{
	Neopixel_clear();
	SS_clear();
	Fill_Screen(YELLOW);
	intro();  //show intro sequence on lcd
	HE_int = 0;
	Reset = 0;
	Confirm = 0;
	Start = 0;
	Hint = 0;
	iwdg_cnt = 0;
	game_time = 300;
	fstate = 0;
	led_update = 0;
	encoder_pos = 0;
	TIM1->CNT = 0;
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

void update_game_time()  //write the current game time to the 7 seg in m:ss form
{
	SS_send_digit(7, (game_time / 60), 1);
	SS_send_digit(6, ((game_time % 60) / 10), 0);
	SS_send_digit(5, ((game_time % 60) % 10), 0);
	SS_send_digit(4, 0xF, 0); //blank
	SS_send_digit(3, 0xF, 0);
	SS_send_digit(2, 0xF, 0);
	SS_send_digit(1, 0xF, 0);
	SS_send_digit(0, 0xF, 0);
}

void intro()  //show the introduction sequence on the LCD
{
	Draw_Bitmap(40, 0, krug_minion);
	Draw_String_Size(0, 140, "KrugMinion and KandalaftMinion have been stolen by Vector! You must help save them!", BLACK, YELLOW, 1, &font_ubuntu_mono_24);
	
	//Show stored best time
	uint16_t best = EEPROM_read_best();
	if (best >= 300)
	{
		sprintf(str, "Best Time: -:--");
	}
	else
	{
		sprintf(str, "Best Time: %d:%d%d", (best/60), ((best % 60) / 10), ((best % 60) % 10));
		
	}
	Draw_String_Size(80, 215, str, BLUE, YELLOW, 1, &font_ubuntu_mono_24);

	Draw_String_Size(110, 120, "Press START", WHITE, BLACK, 1, &font_ubuntu_mono_24);
}

int map(int x, int in_min, int in_max, int out_min, int out_max)  //based on arduino's map function
{ //convert a value in one range to another
	if (x < in_max && x > in_min)
	{
		return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
	}
	return -1;
}

void main_setup() //initial setup
{
	Display_Init(); //set up LCD
	Rotate_Display(1);  //rotate to landscape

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
	
	Buzzer_init();
	
	//set puzzle 3 correct answer
	p3_code[0] = 2;
	p3_code[1] = 0;
	p3_code[2] = 1;
	p3_code[3] = 0;
	
	RCC -> APB1ENR |= 0xC0; //TIM12,13
	
	//LED Timer setup
	TIM12 -> PSC = 16000-1;  //tick = 1ms
	TIM12 -> ARR = 500;
	TIM12 -> CNT = 0;
	TIM12 -> CCR1 = 20;   //50% duty cycle
	TIM12 -> EGR |= 0x1; //reinitialize
	TIM12 -> SR = ~0x1; //clear flag
	TIM12 -> CR1 |= 0x1;  //start
	
	//Game timer setup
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
	NVIC_EnableIRQ(TIM8_BRK_TIM12_IRQn);
	
}

// Interrupt handlers
void TIM8_BRK_TIM12_IRQHandler() //neopixel timer
{
	if (TIM12 -> SR & 0x1)
	{
		TIM12 -> SR = ~0x1;
		(void)TIM12->SR;
		led_update = 1;
	}
}

void TIM8_UP_TIM13_IRQHandler()  //game clock and puzzle 2 loading bar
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

void EXTI4_IRQHandler()  //hall effect
{
	for (volatile int i = 0; i < 30000; i++); // delay
	if ((GPIOA->IDR & 0x10) == 0)
	{
		HE_int = 1;
	}
	EXTI->PR = 0x10;
}

void EXTI15_10_IRQHandler()  //buttons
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
