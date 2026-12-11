#include "iwdg.h"

void IWDG_Init(void) 
{
	IWDG->KR = 0xCCCC;      // start watchdog timer
    IWDG->KR = 0x5555;      // PR and RLR registers
    IWDG->PR = 0x0005;      // prescaler divider = 128  (32 kHz / 128)
    IWDG->RLR = 0xEA6;       // 15 sec
    while (IWDG->SR != 0);  // wait until registers finish updating
    IWDG->KR = 0xAAAA;      // reset counter 
    
}

void IWDG_Kick(void) {
    IWDG->KR = 0xAAAA;      // kick the dog bark bark
}
