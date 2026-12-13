#include "eeprom.h"

//Store best time at bytes 3-2
uint16_t EEPROM_read_best()
{
	char hi, lo;
	I2C1_byteRead(EEPROM_ADDR_FIXED, 0x4, &hi);
	I2C1_byteRead(EEPROM_ADDR_FIXED, 0x2, &lo);
	
	return (uint16_t)((hi << 8) | lo);
}

//store last motor position at byte 1
//1 = locked
//0 = unlocked
int EEPROM_read_lock_pos()
{
	char temp;
	I2C1_byteRead(EEPROM_ADDR_FIXED, 0x1, &temp);
	
	return (int)temp;
}

//Store best time at bytes 3-2
void EEPROM_write_best(uint16_t btime)
{
	I2C1_byteWrite(EEPROM_ADDR_FIXED, 0x2, (char)btime);
	delayMS(1);
	I2C1_byteWrite(EEPROM_ADDR_FIXED, 0x4, (char)(btime >> 8));
}

//store last motor position at byte 1
void EEPROM_write_lock_pos(uint8_t p)
{
	I2C1_byteWrite(EEPROM_ADDR_FIXED, 0x1, p);
}

int I2C1_byteWrite(char saddr, char maddr, char data)
{
	  volatile int tmp;
    while(I2C1->SR2 & 2); //wait until bus not busy
    I2C1->CR1 |= 0x100; //generate start
    while(!(I2C1->SR1 & 1)); //wait until start flag is set
    I2C1->DR = saddr << 1; //transmit slave adress
    while(!(I2C1->SR1 & 2)); //wait until addr flag set
    tmp = I2C1->SR2; //clear addr flag
    while(!(I2C1->SR1 & 0x80)); //wait until data register empty
    I2C1->DR = maddr; //send memory addr
    while(!(I2C1->SR1 & 0x80)); //wait until data register empty
    I2C1->DR = data; //send data
    while(!(I2C1->SR1 & 4)); //wait until data register empty
    I2C1->CR1 |= 0x200; //generate stop
    return 0;
}

int I2C1_byteRead(char saddr, char maddr, char* data)
{
    volatile int tmp;
    while(I2C1->SR2 & 2); //wait until bus not busy
	
    I2C1->CR1 |= 0x100; //generate start
    while(!(I2C1->SR1 & 1)); //wait until start flag is set
	
    I2C1->DR = saddr << 1; //transmit slave adress and write
    while(!(I2C1->SR1 & 2)); //wait until addr flag set
	  tmp = I2C1->SR2; //clear addr flag
	
    while(!(I2C1->SR1 & 0x80)); //wait until data register empty
	
    I2C1->DR = maddr; //send memory addr
    while(!(I2C1->SR1 & 0x80)); //wait until data register empty
	
    I2C1->CR1 |= 0x100; //generate restart
    while(!(I2C1->SR1 & 1)); //wait until start flag is set
	
    I2C1->DR = saddr << 1 | 1; //transmit slave adress and read
    while(!(I2C1->SR1 & 2)); //wait until addr flag set
	
    I2C1->CR1 &= ~0x400; //DISABLE ack
    tmp = I2C1->SR2; //clear addr flag
    I2C1->CR1 |= 0x200; //generate stop after data received
    while(!(I2C1->SR1 & 0x40)); //wait until RXNE flag is set
		
    *data++ = I2C1->DR; //read data from DR
		
    return 0;
}

void EEPROM_setup()
{
	RCC->AHB1ENR |= 0x2; //GPIOB
	RCC->APB1ENR |= 0x200000;  //enable I2C1
	RCC->APB2ENR |= 0x4000;     // SYSCFG clock
	
	GPIOB->MODER |= 0xA0000;  //set PB8 PB9 as alt function
	GPIOB->AFR[1] |= 0x44;    //set to alt function 4 (SCL, SDA on PB8, PB9)
	GPIOB->OTYPER |= 0x300;  //set PB8 PB9 to open drain

	I2C1->CR1 |= 0x8000;  //software reset
	I2C1->CR1 &= ~0x8000;
	I2C1->CR2 &= ~0x3F;  //clear peripheral clock freq
	I2C1->CR2 |= 0x10;   //set clock frequency to 16MHz
	I2C1->CCR |= 0x50;   //set to 100 kHz clock standard mode
	I2C1->TRISE = 17;
	I2C1->CR1 |= 0x1; //enable
	
}
