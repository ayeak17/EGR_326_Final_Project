#ifndef ROTARY_ENC_H
#define ROTARY_ENC_H

#include "stm32f4xx.h"
#include <stdio.h>

#define DT_PORT GPIOA
#define DT_PIN 9
#define CLK_PORT GPIOA
#define CLK_PIN 8

int read_encoder(int count);
void Rotary_Encoder_Init(void);


#endif
