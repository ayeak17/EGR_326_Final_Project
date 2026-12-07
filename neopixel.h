#include <stdio.h>
#include <stm32f446xx.h>
#include "systick_delay.h"

#ifndef __NEOPIXEL_H__
#define __NEOPIXEL_H__

void Neopixel_Init(void);
void Neopixel_reset();
void Neopixel_0();
void Neopixel_1();
void Neopixel_send_byte(uint8_t byte);
void Neopixel_write_color(uint8_t r, uint8_t g, uint8_t b);
void Neopixel_write_position(int pos, uint8_t r, uint8_t g, uint8_t b);
void Neopixel_write_8(uint8_t r, uint8_t g, uint8_t b);
void Neopixel_clear();

#endif
