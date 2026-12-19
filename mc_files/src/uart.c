#include <LPC214X.H>
#include <LPC21XX.H>
#include"userio.h"
#include<string.h>


//---------- defines----------//
#define RX_BUF_SIZE  64                  /* Power of 2: holds up to 6 back-to-back RFID cards */
#define RX_BUF_MASK  (RX_BUF_SIZE - 1)   /* 63 (0x3F) for 1-cycle wrap-around */

#define RFID_STX     0x02                /* Start byte of 10-byte RFID frame */
#define RFID_ETX     0x03                /* End byte of 10-byte RFID frame */
#define RFID_LEN     8                   /* 8 ASCII characters per card */


/* UART1 Circular Buffer (RFID Reader) */
static volatile unsigned char u1_buf[RX_BUF_SIZE] = {0};
static volatile unsigned char u1_head = 0;   /* Written ONLY by u1() ISR */
static volatile unsigned char u1_tail = 0;   /* Written ONLY by rfid_get_card() */

/* UART0 Circular Buffer (Linux PC Replies) */
static volatile unsigned char pc_gve = 0;

/* UART1 ISR  RFID Reader (VIC Channel 7, Slot 0  Highest Priority) */
void u1(void) __irq
{
    unsigned char iir = U1IIR & 0x0E;
    volatile unsigned char dummy;

    if (iir == 0x04 || iir == 0x0C)          /* RDA (8 bytes) or CTI (timeout flush) */
    {
        while (U1LSR & 0x01)                 /* Drain hardware 16-byte RX FIFO */
        {
            unsigned char ch = U1RBR;        /* Reading U1RBR clears hardware interrupt */
            unsigned char next = (u1_head + 1) & RX_BUF_MASK;

            if (next != u1_tail)             /* Safe overflow guard: never corrupt RAM */
            {
                u1_buf[u1_head] = ch;
                u1_head = next;
            }
        }
    }
    else
    {
        dummy = U1LSR;                       /* Clear RLS (Overrun/Parity/Framing) errors */
    }

    VICVectAddr = 0x00;                      /* Acknowledge VIC interrupt */
}
void u0(void) __irq
{	unsigned char ch;
	unsigned char iir = U0IIR & 0x0E;
	volatile unsigned dummy;
	if(iir == 0x04 || iir == 0x0C){
		while(U0LSR & 0X01){
		ch = U0RBR;
		if(ch != '\r' && ch != '\n')
		pc_gve = ch;     //grab the pc value//
		}
	}
	else dummy = U0LSR;
	VICVectAddr = 0x0;
}

 unsigned int rfid_get_card(char *out_card)
{

    static unsigned char receiving = 0;
    static unsigned char idx = 0;


    while (u1_tail != u1_head)
    {
        unsigned char ch = u1_buf[u1_tail];
        u1_tail = (u1_tail + 1) & RX_BUF_MASK;

        if (ch == RFID_STX)                  /* 1. Start byte (0x02): reset & begin */
        {
            receiving = 1;
            idx = 0;
            continue;
        }

        if (!receiving)                      /* 2. Ignore noise before 0x02 */
            continue;

        if (ch == RFID_ETX)                  /* 3. End byte (0x03): validate length */
        {
            receiving = 0;
            if (idx == RFID_LEN)
            {
                out_card[RFID_LEN] = '\0';
                return 1;                    /* Clean 8-byte card ID ready */
            }
            continue;
        }

        if (idx < RFID_LEN)                  /* 4. Store digit directly into caller's array */
        {
            out_card[idx++] = (char)ch;
            continue;
        }

        receiving = 0;                       /* 5. Oversized/corrupted frame: reset */
    }

    return 0;
}

void uart0_init(unsigned int baud)
{
    PINSEL0 = (PINSEL0 & ~0x0F) | 0x05;      /* P0.0 = TXD0, P0.1 = RXD0 */
    U0LCR = 0x83;                            /* 8N1, DLAB = 1 */
    U0DLM = 0;
    switch (baud)
    {
        case 9600:   U0DLL = 97; break;      /* For PCLK = 15 MHz */
        case 57600:  U0DLL = 16; break;
        case 115200: U0DLL = 8;  break;
        default:     U0DLL = 97; break;
    }
    U0LCR = 0x03;                            /* DLAB = 0 */
    U0FCR = 0x07;                            /* Enable & reset FIFOs, 8-byte RX trigger */
    U0IER = 0x01;                            /* Enable RDA + CTI interrupts */

    /* VIC Setup: UART0 = Channel 6, Slot 1 */
    VICIntSelect &= ~(1 << 6);               /* IRQ mode */
    VICVectAddr1 = (unsigned int)u0;
    VICVectCntl1 = (1 << 5) | 6;
    VICIntEnable = (1 << 6);
}
void uart1_init(unsigned int baud)
{
    PINSEL0 = (PINSEL0 & ~(0x0F << 16)) | (0x05 << 16); /* P0.8 = TXD1, P0.9 = RXD1 */
    U1LCR = 0x83;                            /* 8N1, DLAB = 1 */
    U1DLM = 0;
    switch (baud)
    {
        case 9600:   U1DLL = 97; break;      /* For PCLK = 15 MHz */
        case 57600:  U1DLL = 16; break;
        case 115200: U1DLL = 8;  break;
        default:     U1DLL = 97; break;
    }
    U1LCR = 0x03;                            /* DLAB = 0 */
    U1FCR = 0x07;                            /* Enable & reset FIFOs, 8-byte RX trigger */
    U1IER = 0x01;                            /* Enable RDA + CTI interrupts */

    /* VIC Setup: UART1 = Channel 7, Slot 0 (Higher priority for RFID) */
    VICIntSelect &= ~(1 << 7);               /* IRQ mode */
    VICVectAddr0 = (unsigned int)u1;
    VICVectCntl0 = (1 << 5) | 7;
    VICIntEnable = (1 << 7);
}

void rfid_flush(void)
{
u1_tail   = u1_head;
}
void u0tx(unsigned char data)
{
while(((U0LSR >> 5)& 1) == 0);
U0THR = data;
}


void uart_str(const char *data)
{
    while (*data)
    {
        u0tx((unsigned char)(*data++));
    }
}
static void uartdigit(unsigned int val)
{
	u0tx((unsigned char)((val/10)+'0'));
	u0tx((unsigned char)((val%10)+'0'));
}
void snd_rtc(const char *card)
{
	unsigned int t0,t1,year;
	pc_gve = 0;
	if(is_admin_card(card))
	{
		u0tx('A');
		uart_str(card);
		u0tx('$');
		delay_ms(10);
		return;
	}

	do
	{
		t0 = CTIME0;
		t1 = CTIME1;
	}while(t0 != CTIME0||t1 != CTIME1);
	
	u0tx('U');
	uart_str(card);
	u0tx(' ');

	year = ((t1 >> 16)&0xfff);
	uartdigit(t1 & 0x1f);  u0tx('/');
	uartdigit((t1 >> 8) & 0x0f); u0tx('/');
	uartdigit(year / 100);
	uartdigit(year % 100); u0tx(' ');

	uartdigit((t0 >> 16) & 0x1f); u0tx(':');
	uartdigit((t0 >> 8) & 0x3f); u0tx(':');
	uartdigit(t0 & 0x3f);
	u0tx('$');
	delay_ms(10);
}
/*void pc_rev(void)
{ 
 unsigned int ch,t1 = T1TC;
  WRITE_CMD(0x01); 
  while((unsigned int)(T1TC - t1) < 1000){
  if(pc_gve == 0){
  WRITE_CMD(0x80);
  WRITE_DATA((ch++)+'0');
  delay_ms(100);
  continue;
  }
  		switch(pc_gve)
		{
		case 'A':
		case 'a':
		WRITE_CMD(0x01);
		WRITE_CMD(0x80);
		Str_Lcd("Admin card");
		break;
		case 'U':
		case 'u':
		WRITE_CMD(0x01);
		WRITE_CMD(0x80);
		Str_Lcd("User card");
		break;
		case 'I':
		case 'i':
		WRITE_CMD(0x01);
		WRITE_CMD(0x80);
		Str_Lcd("IN");
		break;
		case 'O':
		case 'o':
		WRITE_CMD(0x01);
		WRITE_CMD(0x80);
		Str_Lcd("OUT");
		break;
		default:
		Str_Lcd("error");
		}
		delay_ms(900);
		lastsec_reset();
		pc_gve = 0;
		WRITE_CMD(0x01);
		return;
  	}
	WRITE_CMD(0x01);
	WRITE_CMD(0x80);
	Str_Lcd("pc timeout");
	WRITE_CMD(0x01);
}*/
void pc_rev(void)
{
    unsigned int t1 = T1TC;
    char new_card[9];

    while ((unsigned int)(T1TC - t1) < 2000)
    {
        if (pc_gve == 0) continue;

        if (pc_gve == 'A' || pc_gve == 'a')
        {
            pc_gve = 0;
            WRITE_CMD(0x01);
            WRITE_CMD(0x80); Str_Lcd("ADMIN MODE");

            while (1)
            {
                if (pc_gve == 'E' || pc_gve == 'e')
                {
                    pc_gve = 0;
                    WRITE_CMD(0x01);
                    WRITE_CMD(0x80); Str_Lcd("ADMIN EXIT");
                    delay_ms(800);
                    break;
                }
                if (pc_gve == 'S' || pc_gve == 's')
                {
                    pc_gve = 0;
                    rfid_flush();
                    WRITE_CMD(0x01);
                    WRITE_CMD(0x80); Str_Lcd("TAP NEW CARD...");

                    while (rfid_get_card(new_card) == 0);

                    u0tx('S');
                    uart_str(new_card);
                    u0tx('$');

                    WRITE_CMD(0x01);
                    WRITE_CMD(0x80); Str_Lcd("CARD SENT!");
                    delay_ms(800);
                    WRITE_CMD(0x01);
                    WRITE_CMD(0x80); Str_Lcd("ADMIN MODE");
                }
            }
        }
        else
        {
            WRITE_CMD(0x01);
            WRITE_CMD(0x80);
            if      (pc_gve == 'I') Str_Lcd("IN");
            else if (pc_gve == 'O') Str_Lcd("OUT");
            else if (pc_gve == 'N') Str_Lcd("NOT FOUND");
            else                    Str_Lcd("ERROR");
            pc_gve = 0;
            delay_ms(900);
        }

        lastsec_reset();
        rfid_flush();
        WRITE_CMD(0x01);
        return;
    }

    WRITE_CMD(0x01);
    WRITE_CMD(0x80); Str_Lcd("PC TIMEOUT");
    delay_ms(900);
    lastsec_reset();
    WRITE_CMD(0x01);
    return;
}
  

