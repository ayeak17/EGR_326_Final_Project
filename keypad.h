#ifndef KEYPAD_H
#define KEYPAD_H

#include <stm32f446xx.h>
#include "systick_delay.h"
#include <string.h>
#include <stdio.h>


void keypad_setup(void);
int read_keypad(void);
char print_keys_str(int key_val);

#endif
