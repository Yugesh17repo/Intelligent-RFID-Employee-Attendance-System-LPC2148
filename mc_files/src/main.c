#include <LPC214X.H>
#include "userio.h"
volatile unsigned int flag = 0;
int main()
{ 
char card[9]= {0};
Timer1_init();
Lcd_Init();
uart0_init(9600);
uart1_init(9600);
Key_Init();
i2c_init();
ENIT_EN();
rtc_int();
admin_eeprom_load();
rfid_flush();
while(1)
{
if(rfid_get_card(card) == 1)
{
snd_rtc(card);
WRITE_CMD(0x01);
WRITE_CMD(0x80);
Str_Lcd(card);

pc_rev();
delay_ms(900);
}
else
{
 rtc_fun();
  flag = 0;
}
}	
}

