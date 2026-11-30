#ifndef ROTARY_ENC_H
#define ROTARY_ENC_H

#include "stm32f4xx.h"
#include <stdio.h>

void RE_setup(void);
int read_encoder(int count);

#endif
