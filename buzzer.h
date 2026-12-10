#ifndef BUZZER_H
#define BUZZER_H

#include "stm32f4xx.h"
#include <stdint.h>
#include "systick_delay.h"

#define TIM2_CLK_HZ 16000000UL

void Buzzer_init(void);
void TIM2_init(void);
void TIM2_CH2_PWM_init(void);
void write_buzzer_dc(int dc);
void write_buzzer_freq(int freq);
void write_buzzer(int freq, int dc);

#endif /* BUZZER_H */
