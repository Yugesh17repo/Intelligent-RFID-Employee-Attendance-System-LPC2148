#ifndef _USERIO_H_
#define _USERIO_H_

//---------- Lcd Decl ----------//
void Lcd_Init(void);
void WRITE_DATA(unsigned char data);
void WRITE_CMD(unsigned char cmd);
void Str_Lcd(const char *s);

//---------- Timer's decl ----------//
extern void delay_s(unsigned int i);
extern void delay_ms(unsigned int i);
extern void delay_us(unsigned int i);
extern void Timer1_init(void);

//---------- Key Decl ----------//
void Key_Init(void);
int colscan(void);
int rows(void);
int cols(void);
unsigned int keyvalue(void);

//---------- uart decl ---------//
void uart0_init(unsigned int baud);
void uart1_init(unsigned int baud);
unsigned int rfid_get_card(char *out_card);
void rfid_flush(void);
void u0tx(unsigned char data);
void uart_str(const char *data);
static void uartdigit(unsigned int val);
void snd_rtc(const char*);
void pc_rev(void);
//---------- Enit0 ------------//
void EINT_IRQ(void) __irq;
void ENIT_EN(void);


//---------- Rtc Decl ----------//
void rtc_int(void);
void rtc_fun(void);
void print_2_digits(unsigned int val);
void lastsec_reset(void);

//---------- I2C ------------//
#define EEPROM_ADDR  0x50
#define ADMIN_MAGIC  0xA5
#define MAX_ADMINS   3
#define CARD_LEN     8

extern unsigned char admin_count;
extern char admin_cards[MAX_ADMINS][CARD_LEN + 1];

void i2c_init(void);
void admin_eeprom_load(void);
void admin_eeprom_save(void);
int  is_admin_card(const char *id);
int  admin_set_slot(unsigned char slot, const char *new_id);

//----------main flag----------//
extern volatile unsigned int flag;

#endif



