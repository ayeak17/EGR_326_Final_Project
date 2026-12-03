#include "rotary_encoder.h"

//PA7 - dt
//PA8 - clk
//PB0 - button

void RE_setup()
{
	__disable_irq();
	RCC -> AHB1ENR |= 0x3; //GPIOA,B
	RCC -> APB2ENR |= 0x4000; //syscfg
	
	GPIOA -> MODER &= ~0x180; //input on PA7,8
	GPIOB -> MODER &= ~0x1; //input on PB0
	
	GPIOA -> PUPDR |= 0x14000; //pullup on PA7,8
	GPIOB -> PUPDR |= 0x1; //pullup on PB0
			       
	SYSCFG -> EXTICR[0] &= ~0x000F;
	SYSCFG -> EXTICR[0] |= 0x0001; //set pin 0 of B
	EXTI->IMR |= 0x1;  //unmask line 1
	EXTI->FTSR |= 0x1; //set falling edge
	
	SYSCFG -> EXTICR[1] &= ~0xFF00; //pins 7,8 for A
	//EXTI->IMR |= 0x100; //unmask line 8
	EXTI->FTSR |= 0x180; //falling edge
	

	//NVIC_EnableIRQ(EXTI0_IRQn);  //currently not in use
	//NVIC_EnableIRQ(EXTI9_5_IRQn);
	__enable_irq();
}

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
