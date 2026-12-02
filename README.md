# EGR 326 Final Project

## Pinout

--LCD--
PB1 - DC
PB2 - CS
PB3 - SCK 
PB5 - MOSI 
PB6 - Reset

--Hall Effect--
PA4 (Interrupt)

--7-segment--
PB13 - SPI2 SCK (AF5)
PB14 - CS (GPIO)
PB15 - SPI2 MOSI (AF5)

--Big Motor for Lock--
PC7-10 Stepper Phases

--Keypad--
PC0-PC6

--Sonar--
PA0 - Echo - TIM5
PA6 - Trig - TIM3

--Neopixel--
PB4 - (AF2)

--Small Motor for Dial--
PA9-12 Stepper Phases


--Buttons--
PC11 - RESET
PC12 - CONFIRM
PC14 - START
PC15 - HINT


--Rotary Encoder--
PA8 -> encoder clk
PA7 -> encoder dt
PB0 -> encoder button

--EEPROM--
PB8 - SCL
PB9 - SDA

--Buzzer--
