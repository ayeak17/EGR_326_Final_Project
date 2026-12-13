/*
 Title: final_project.h
 Author: Allie Perna & Alex Yeakle
 Course: EGR 326
 Assignment: Final Project
 Instructor: Dr. Krug
 Description: Main header file to include all components
*/
#ifndef _FINAL_PROJ_
#define _FINAL_PROJ_

//Motor speed settings
#define SM_SPEED 10
#define LM_SPEED 10

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stm32f446xx.h>

//Functions
void main_setup(void);
void intro(void);
void update_game_time();
void reset();
int map(int x, int in_min, int in_max, int out_min, int out_max);

//GPIO
#include "gpio.h"

//LCD
#include "ILI9341.h"
#include "RccConfig.h"
#include "font_ubuntu_mono_24.h"
#include "spi.h"
//Pictures
#include "my_photos.h"

//7-segment
#include "seven_segment.h"

//Big Motor
#include "large_motor.h"

//Keypad
#include "keypad.h"

//Sonar
#include "sonar.h"

//Hall effect
#include "hall_effect.h"

//Small motor
#include "small_motor.h"

//Rotary Encoder
#include "rotary_encoder.h"

//EEPROM
#include "eeprom.h"

//Buzzer
#include "buzzer.h"

//Neopixel
#include "neopixel.h"

//IWDG
#include "iwdg.h"

#endif
