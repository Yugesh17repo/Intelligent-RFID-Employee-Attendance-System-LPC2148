#include <LPC214X.H>
#include "userio.h"
//---------- defines ----------//
#define DATA_PINS 20
#define RS 17
#define EN 18
#define RW 19

//---------- func decl ----------//
void WRITE_DATA(unsigned char data);
void WRITE_CMD(unsigned char cmd);
//--------------------------//

void Lcd_Init(void)
{
	PINSEL1 &= ~(0x3FFFU << 2);
	IODIR0 |= (0x0f << DATA_PINS);
	IODIR0 |= (1 << RS);
	IODIR0 |= (1 << EN);
	IODIR0 |= (1 << RW);
	IOCLR0  = (1 << RS) | (1 << RW) | (1 << EN);
	
	delay_ms(20);
	
  IOCLR0 = (0x0f << DATA_PINS);
  IOSET0 = (0x03 << DATA_PINS);
	delay_us(1);
  IOSET0 = (1 << EN);
   delay_us(2);
  IOCLR0 = (1 << EN);
   delay_ms(5);
	
  IOCLR0 = (0x0f << DATA_PINS);
  IOSET0 = (0x03 << DATA_PINS);
	delay_us(1);
  IOSET0 = (1 << EN);
   delay_us(2);
  IOCLR0 = (1 << EN);
   delay_us(200);
	
  IOCLR0 = (0x0f << DATA_PINS);
  IOSET0 = (0x03 << DATA_PINS);
	delay_us(1);
  IOSET0 = (1 << EN);
   delay_us(2);
  IOCLR0 = (1 << EN);
   delay_us(200);
	 
  IOCLR0 = (0x0f << DATA_PINS);
  IOSET0 = (0x02 << DATA_PINS);
	delay_us(1);
  IOSET0 = (1 << EN);
  delay_us(2);
  IOCLR0 = (1 << EN);
  delay_us(200);
	 
  
	WRITE_CMD(0x28);
	WRITE_CMD(0x0C);
	WRITE_CMD(0x01);
	WRITE_CMD(0x06);
}


void WRITE_CMD(unsigned char cmd)
{
	IOCLR0 = 1 << RS;
	IOCLR0 = 1 << RW;
	
	IOCLR0 = 0X0F << DATA_PINS;
	IOSET0 = (((cmd >> 4)& 0x0f) << DATA_PINS);
	delay_us(1);
	IOSET0 = (1 << EN);
	delay_us(2);
	IOCLR0 = (1 << EN);
	delay_us(2);
	
	IOCLR0 = 0X0F << DATA_PINS;
	IOSET0 = ((cmd & 0x0f) << DATA_PINS);
	delay_us(1);
	IOSET0 = (1 << EN);
	delay_us(2);
	IOCLR0 = (1 << EN);
	delay_us(2);
	
	if (cmd == 0x01 || cmd == 0x02)
        delay_ms(5);
    else
        delay_us(160);
}


void WRITE_DATA(unsigned char data)
{
	IOSET0 =(1 << RS);
	IOCLR0 = (1 << RW);
	
	IOCLR0 = (0x0f << DATA_PINS);
	IOSET0 =  (((data >> 4)& 0x0f) << DATA_PINS);
	delay_us(1);
	IOSET0 = (1 << EN);
	delay_us(2);
	IOCLR0 = (1 << EN);
	delay_us(2);
	
	IOCLR0 = 0X0F << DATA_PINS;
	IOSET0 = ((data & 0x0f) << DATA_PINS);
	delay_us(1);
	IOSET0 = (1 << EN);
	delay_us(2);
	IOCLR0 = (1 << EN);
	delay_us(2);
	
  delay_us(160);
}


void Str_Lcd(const char *s)
{
	while(*s)
	{
		WRITE_DATA(*s++);
	}

}



