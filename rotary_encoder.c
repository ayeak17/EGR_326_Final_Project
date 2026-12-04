#include "rotary_encoder.h"

//PA7 - dt
//PA8 - clk
//PB0 - button

//Takes in the current position (count) and adds or subtracts depending on direction
int read_encoder(int count)
{
	static int last_state = 0;
	int clk_val = 0;
        int dt_val = 0;

            if ((GPIOA->IDR & 0x0040) != 0) {
                clk_val = 1;
            }
            if ((GPIOA->IDR & 0x0080) != 0) {
                dt_val = 1;
            }

            // encoder reading
            if (clk_val != last_state) {
                if (clk_val == 0) {
                    if (dt_val != clk_val) {
                        count = count + 1;
                    } else {
                        count = count - 1;
                    }

                
                last_state = clk_val;
		}
	    }
	return count;
}

void Rotary_Encoder_Init(void)

{
  //Enable GPIOA and TIM1 clocks 
		RCC->AHB1ENR |= 0x1;  //GPIOA
		RCC->APB2ENR |= 0x1;
    (void)RCC->APB2ENR; // Readback delay for clock stabilization

    //Clear and set PA8 (DT) and PA9 (CLK) to Alternate Function mode (0b10) 
    DT_PORT->MODER  &= ~(3U << (DT_PIN * 2));
    CLK_PORT->MODER &= ~(3U << (CLK_PIN * 2));
    DT_PORT->MODER  |=  (2U << (DT_PIN * 2));
    CLK_PORT->MODER |=  (2U << (CLK_PIN * 2));

    //Map PA8 and PA9 to AF1 (TIM1_CH1 and TIM1_CH2) in AFR[1] 
    GPIOA->AFR[1] &= ~((0xFU << ((DT_PIN - 8) * 4)) | (0xFU << ((CLK_PIN - 8) * 4)));
    GPIOA->AFR[1] |=  ((1U   << ((DT_PIN - 8) * 4)) | (1U   << ((CLK_PIN - 8) * 4)));

    //Clear pull resistors (change to 1U if no external pull-ups exist) 
    DT_PORT->PUPDR  &= ~(3U << (DT_PIN * 2));
    CLK_PORT->PUPDR &= ~(3U << (CLK_PIN * 2));

    //Configure TIM1 Encoder Mode 3 (counts on both TI1 and TI2 edges) 
		TIM1->SMCR |= 0x3;

    //Map CC1->TI1 (01), CC2->TI2 (01), and add max input debounce filter (0xF) 
		TIM1->CCMR1 |= ((1U << 0) | (2U << 8));

    //Non-inverted polarity on both channels 
    TIM1->CCER = 0;

    //Full 16-bit range, no prescaler 
    TIM1->PSC = 0;
    TIM1->ARR = 0xFFFF;
    TIM1->CNT = 0;

    // Enable Timer 1 
    TIM1->CR1 |= 0x1;

}
