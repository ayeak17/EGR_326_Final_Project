#include "buzzer.h"

/* Buzzer_init()
 * Configures PA1 as TIM2_CH2 (AF1) and initializes TIM2 PWM
 */
void Buzzer_init(void)
{
    // Enable GPIOA peripheral clock
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;

    // Configure PA1 as Alternate Function mode (MODER1 = 10)
    GPIOA->MODER &= ~(3UL << (1U * 2U));
    GPIOA->MODER |=  (2UL << (1U * 2U));

    // Select AF1 (TIM2_CH2) for PA1 in AFRL (AFR[0], bits [7:4])
    GPIOA->AFR[0] &= ~(0xFUL << (1U * 4U));
    GPIOA->AFR[0] |=  (1UL   << (1U * 4U));

    // Initialize timer and PWM channel
    TIM2_init();
    TIM2_CH2_PWM_init();
}

/* TIM2_init()
 * Configures TIM2 with a 1 MHz tick (1 us resolution) and 4000 Hz initial frequency
 */
void TIM2_init(void)
{
    // Enable TIM2 peripheral clock on APB1
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;

    // Prescale timer clock to 1 MHz (1 us per tick, matching PIC18F T4CLKCON setup)
    TIM2->PSC = (TIM2_CLK_HZ / 1000000UL) - 1UL;

    // Set initial period to 250 us (4000 Hz)
    TIM2->ARR = 250UL - 1UL;

    // Enable auto-reload preload and reset counter
    TIM2->CR1 |= TIM_CR1_ARPE;
    TIM2->CNT  = 0UL;

    // Start TIM2
    TIM2->CR1 |= TIM_CR1_CEN;
}

/* TIM2_CH2_PWM_init()
 * Configures TIM2 Channel 2 in PWM Mode 1 with 5% initial duty cycle
 */
void TIM2_CH2_PWM_init(void)
{
    // Set PWM Mode 1 on Channel 2 (OC2M = 110) and enable CCR2 preload
    TIM2->CCMR1 &= ~(TIM_CCMR1_OC2M | TIM_CCMR1_CC2S);
    TIM2->CCMR1 |=  (6UL << TIM_CCMR1_OC2M_Pos) | TIM_CCMR1_OC2PE;

    // Set initial duty cycle to 5%
    TIM2->CCR2 = ((TIM2->ARR + 1UL) * 5UL) / 100UL;

    // Force update event to load ARR and CCR2 shadow registers
    TIM2->EGR |= TIM_EGR_UG;

    // Keep output disabled initially (matches CCP2CON = 0x1C with EN = 0)
    TIM2->CCER &= ~TIM_CCER_CC2E;
}

/* write_buzzer_dc(dc)
 * Sets new duty cycle if within 0-49%
 */
void write_buzzer_dc(int dc)
{
    if (dc >= 0 && dc < 50)
    {
        TIM2->CCR2 = ((TIM2->ARR + 1UL) * (uint32_t)dc) / 100UL;
    }
}

/* write_buzzer_freq(freq)
 * Sets new buzzer frequency within range (3922-10000 Hz)
 */
void write_buzzer_freq(int freq)
{
    if (freq > 3922 && freq < 10000)
    {
        uint32_t timer_period = 1000000UL / (uint32_t)freq; // Period in us (1 MHz ticks)
        TIM2->ARR  = timer_period - 1UL;
        TIM2->CCR2 = (timer_period * 5UL) / 100UL;          // Reset duty cycle to 5%
    }
}

/* write_buzzer(freq, dc)
 * Updates frequency and duty cycle, then enables PWM output for 200 ms
 */
void write_buzzer(int freq, int dc)
{
    write_buzzer_freq(freq);
    write_buzzer_dc(dc);

    TIM2->EGR  |= TIM_EGR_UG;     // Latch updated ARR/CCR2 values immediately
    TIM2->CCER |= TIM_CCER_CC2E;  // Enable TIM2_CH2 output on PA1
    delayMS(200);
    TIM2->CCER &= ~TIM_CCER_CC2E; // Disable TIM2_CH2 output
}