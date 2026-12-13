#include <stdio.h>
#include <stm32f446xx.h>
#include "systick_delay.h"

#ifndef _EEPROM_H
#define _EEPROM_H

#define EEPROM_ADDR_FIXED 0b1010001  //A0 connected to 5V

void EEPROM_setup();
int I2C1_byteRead(char saddr, char maddr, char* data);
int I2C1_byteWrite(char saddr, char maddr, char data);
uint16_t EEPROM_read_best();
int EEPROM_read_lock_pos();
void EEPROM_write_best(uint16_t btime);
void EEPROM_write_lock_pos(uint8_t p);

#endif
