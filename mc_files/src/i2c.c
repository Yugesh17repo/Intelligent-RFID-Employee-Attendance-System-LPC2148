#include <LPC21XX.H>
#include <string.h>
#include "userio.h"

#define FOSC 12000000

#define CCLK (FOSC*5)
#define PCLK (CCLK/4)
#define SPEED 100000
#define DIV ((PCLK/SPEED)/2)

#define SCL 0x00000010
#define SDA 0x00000050

unsigned char admin_count = 0;
char admin_cards[MAX_ADMINS][CARD_LEN + 1];

void i2c_init(void)
{
    PINSEL0 &= ~(0x0F << 4);
    PINSEL0 |= 0x00000050;    /* P0.2 = SCL0, P0.3 = SDA0 */
    I2SCLL   = DIV;
    I2SCLH   = DIV;
    I2CONSET = (1 << 6);
}

static void start(void)
{
    I2CONSET = (1 << 5);
    I2CONCLR = (1 << 3);
    while (((I2CONSET >> 3) & 1) == 0);
    I2CONCLR = (1 << 5);
}

static void stop(void)
{
    I2CONSET = (1 << 4);
    I2CONCLR = (1 << 3);
}

static void write(unsigned char dat)
{
    I2DAT    = dat;
    I2CONCLR = (1 << 3);
    while (((I2CONSET >> 3) & 1) == 0);
}

static unsigned char MACK(void)
{
    I2CONSET = (1 << 2);
    I2CONCLR = (1 << 3);
    while (((I2CONSET >> 3) & 1) == 0);
    I2CONCLR = (1 << 2);
    return I2DAT;
}

static unsigned char NACK(void)
{
    I2CONCLR = (1 << 2);
    I2CONCLR = (1 << 3);
    while (((I2CONSET >> 3) & 1) == 0);
    return I2DAT;
}

static void eeprom_write(unsigned short addr, const unsigned char *buf, unsigned int len)
{
    unsigned int i;
    start();
    write(EEPROM_ADDR << 1);
    write((addr >> 8) & 0xFF);
    write(addr & 0xFF);
    for (i = 0; i < len; i++) write(buf[i]);
    stop();
    delay_ms(10);
}

static void eeprom_read(unsigned short addr, unsigned char *buf, unsigned int len)
{
    unsigned int i;
    start();
    write(EEPROM_ADDR << 1);
    write((addr >> 8) & 0xFF);
    write(addr & 0xFF);
    start();
    write((EEPROM_ADDR << 1) | 1);
    for (i = 0; i < len - 1; i++) buf[i] = MACK();
    buf[i] = NACK();
    stop();
}

void admin_eeprom_save(void)
{
    unsigned char raw[2 + (MAX_ADMINS * CARD_LEN)];
    unsigned char i;

    raw[0] = ADMIN_MAGIC;
    raw[1] = admin_count;
    for (i = 0; i < MAX_ADMINS; i++)
        memcpy(&raw[2 + (i * CARD_LEN)], admin_cards[i], CARD_LEN);

    eeprom_write(0x0000, raw, sizeof(raw));
}

void admin_eeprom_load(void)
{
    unsigned char raw[2 + (MAX_ADMINS * CARD_LEN)];
    unsigned char i;

    eeprom_read(0x0000, raw, sizeof(raw));
    if (raw[0] != ADMIN_MAGIC || raw[1] > MAX_ADMINS)
    {
        memset(admin_cards, 0, sizeof(admin_cards));
        admin_count = 0;
        return;
    }

    admin_count = raw[1];
    for (i = 0; i < MAX_ADMINS; i++)
    {
        memcpy(admin_cards[i], &raw[2 + (i * CARD_LEN)], CARD_LEN);
        admin_cards[i][CARD_LEN] = '\0';
    }
}

int is_admin_card(const char *id)
{
    unsigned char i;
    for (i = 0; i < admin_count; i++)
        if (strcmp(admin_cards[i], id) == 0) return 1;
    return 0;
}

int admin_set_slot(unsigned char slot, const char *new_id)
{
    if (slot >= MAX_ADMINS) return 0;
    strncpy(admin_cards[slot], new_id, CARD_LEN);
    admin_cards[slot][CARD_LEN] = '\0';
    if (slot >= admin_count) admin_count = slot + 1;
    admin_eeprom_save();
    return 1;
}
/*int main()
{
unsigned char arr[10];
memset(arr,0,sizeof(arr));
Timer1_init();
Lcd_Init();
i2c_init();
Str_Lcd("HI");
delay_ms(1000);

WRITE_CMD(0x01);
WRITE_CMD(0x80);
Str_Lcd("writing");
delay_ms(2000);

eeprom_write(0x0000,"12555657",8);

//memset(&admin_cards, 0 ,sizeof(admin_cards));
//admin_count = 0;

//admin_eeprom_load();
eeprom_read(0x0000,arr,8);
arr[8] = '\0';


WRITE_CMD(0x01);
WRITE_CMD(0x80);

Str_Lcd(arr);
delay_ms(1000);

if((strcmp(arr,"12555657") == 0))
{
WRITE_CMD(0x01);
WRITE_CMD(0x80);

Str_Lcd("I2c");
delay_ms(1000);
}
else 
{
WRITE_CMD(0x01);
WRITE_CMD(0x80);
Str_Lcd("eeprom error");
delay_ms(1000);
}
} */
 


