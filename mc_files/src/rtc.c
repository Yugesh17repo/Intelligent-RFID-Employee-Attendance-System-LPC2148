#include <LPC214X.H>
#include<string.h>
#include"userio.h"
#define PCLK 15000000
#define PREINT_VAL ((int)(PCLK / 32768) -1)
#define PREFRAC_VAL (PCLK -((PREINT_VAL +1)*32768))

typedef struct
{
unsigned short int year;
unsigned short int month;
unsigned short int dom;
unsigned short int dow;
unsigned short int sec;
unsigned short int min;
unsigned short int hour;
}rtc_time;

//extern volatile unsigned int flag;
volatile unsigned char rtc_valid = 0;
const char *days[7] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
static int last_sec = -1;

unsigned int get_max_days(unsigned int m, unsigned int y)
{
    if (m == 2) {
        return ((y % 4 == 0 && y % 100 != 0) || (y % 400 == 0)) ? 29 : 28;
    }
    if (m == 4 || m == 6 || m == 9 || m == 11) {
        return 30;
    }
    return 31;
}

void print_2_digits(unsigned int val)					  //helper function
{
    WRITE_DATA((unsigned char)((val / 10) + '0'));
    WRITE_DATA((unsigned char)((val % 10) + '0'));
}

unsigned int getdigits(void)
{
    unsigned int digits[2] = {0, 0};
    int i = 0;
    unsigned int val;

    while (i < 2) {
        val = keyvalue();
        if (val == 99) {
            flag = 1;
            WRITE_CMD(0x01);
            return 0;
        }
        if (val == 10 && i > 0) {
            i--;
            WRITE_CMD(0x10);
            WRITE_DATA(' ');
            WRITE_CMD(0x10);
            delay_ms(200);
        } else if (val < 10) {
            digits[i] = val;
            WRITE_DATA((unsigned char)(val + '0'));
            i++;
            delay_ms(200);
        }
    }
    return (digits[0] * 10) + digits[1];
}

unsigned int get_year(void)
{
    unsigned int digits[4] = {0, 0, 0, 0};
    int i = 0;
    unsigned int val;

    while (i < 4) {
        val = keyvalue();
        if (val == 99) {
            flag = 1;
            WRITE_CMD(0x01);
            return 0;
        }
        if (val == 10 && i > 0) {
            i--;
            WRITE_CMD(0x10);
            WRITE_DATA(' ');
            WRITE_CMD(0x10);
            delay_ms(200);
        } else if (val < 10) {
            digits[i] = val;
            WRITE_DATA((unsigned char)(val + '0'));
            i++;
            delay_ms(200);
        }
    }
    return (digits[0] * 1000) + (digits[1] * 100) + (digits[2] * 10) + digits[3];
}

void lastsec_reset(void)
{
	last_sec = -1;
}

void rtc_int(void)
{
	unsigned int check_ctc;
	PCONP  |=(1 << 9);   //To Enable Rtc Write Opetation//
	CCR = (1 << 4)|(1 << 0);

	check_ctc = CTC; //In orrder to check the crystal battary is wking//
	delay_ms(100);

	if(CTC == check_ctc)
	{
		WRITE_CMD(0x01);
		Str_Lcd("mnul booting");
		CCR = (1 << 1);
		PREINT = PREINT_VAL;
		PREFRAC = PREFRAC_VAL;
		SEC = 58;
		MIN = 59;
		HOUR = 12;
		DOW = 1;
		DOM = 27;
		MONTH = 11;
		YEAR = 2026;
		CCR = (1 << 0);
		delay_ms(1000);
	}
	else 
	{
		WRITE_CMD(0x01);
		Str_Lcd("vbat booting");

		if(YEAR < 2026){
		SEC = 58;
		MIN = 59;
		HOUR = 12;
		DOW = 1;
		DOM = 27;
		MONTH = 11;
		YEAR = 2026;
		CCR =(1 << 4) | (1 << 0);
		}

		delay_ms(1000);
	}
	WRITE_CMD(0x01);
}
static int n;

static int wait_for_card_tap(char *out_card)
{
	rfid_flush();
	flag = 0;
	while(1)
	{
		if(rfid_get_card(out_card)) return 1;
		if(flag == 1) {flag = 0;return 0;}
	}
}

/* Called repeatedly from main()'s while(1): non-blocking in normal mode (n == 0) */
void rtc_fun(void)
{
    unsigned int t0, t1,sec, sel,v,input_val;
	
    if (flag == 1) {
        delay_ms(100); //key debounce//
        if (n == 0) {
            n = 1;
        }
        flag = 0;
    }

    switch (n)
    {
	case 0: // NORMAL OPERATION
		if(SEC != last_sec){
		do{
			t0 = CTIME0;
		    	t1 = CTIME1;
		  }while(t0 != CTIME0 || t1 != CTIME1);

		    sec = (t0 & 0x3f);
                    last_sec = sec;
                    
                    WRITE_CMD(0x80);
                    print_2_digits((t0 >>16)&0x1f); WRITE_DATA(':');
                    print_2_digits((t0 >> 8)&0x3f);  WRITE_DATA(':');
                    print_2_digits(sec);

                    WRITE_CMD(0x80+12);
                    Str_Lcd((char *)days[((t0 >> 24)&0x07)]);

                    WRITE_CMD(0xc0);
                    print_2_digits((t1&0x1f)); WRITE_DATA('/');
                    print_2_digits((t1 >> 8)&0x0f); WRITE_DATA('/');

                    print_2_digits(((t1 >> 16)& 0x0fff) / 100);
                    print_2_digits(((t1 >> 16)& 0x0fff) % 100);
		}

	break;

        case 1: /* EINT0 EDIT MENU (Matches Attendify-RFID Spec) */
            WRITE_CMD(0x01);
            WRITE_CMD(0x80); Str_Lcd("1.ADMIN 2.RTC");
            WRITE_CMD(0xC0); Str_Lcd("3.EXIT");

            sel = keyvalue();
            delay_ms(200);

            if (sel == 1) {
		    n = 5;
            } else if (sel == 2) {
                n = 2;
            } else if (sel == 3 || sel == 99) {
                flag = 0;
                n = 0;
                last_sec = -1;
                rfid_flush();          /* Drop any accidental card tap during setup */
                WRITE_CMD(0x01);
                /*if (!rtc_valid) {
                    WRITE_CMD(0x80); Str_Lcd("RTC NOT SET!");
                    WRITE_CMD(0xC0); Str_Lcd("PRESS EDIT KEY");
                }*/
            }
			WRITE_CMD(0x01);
          break;

        case 2: // RTC SUBMENU 
            WRITE_CMD(0x01);
            WRITE_CMD(0x80); Str_Lcd("1.TIME  2.DATE");
            WRITE_CMD(0xC0); Str_Lcd("3.BACK");

            sel = keyvalue();
            delay_ms(200);

            if      (sel == 1) n = 3;
            else if (sel == 2) n = 4;
            else if (sel == 3) n = 1;
            else if (sel == 99) { flag = 0; n = 0; last_sec = -1; rfid_flush(); WRITE_CMD(0x01); }
            break;

        case 3: // EDIT TIME (HH / MM) 
            WRITE_CMD(0x01);
            WRITE_CMD(0x80); Str_Lcd("1.HH(00-23)");
            WRITE_CMD(0xC0); Str_Lcd("2.MM(00-59) 3.BK");

            v = keyvalue();
            delay_ms(200);

            if (v == 3)  { n = 2; break; }
            if (v == 99) { flag = 0; n = 0; last_sec = -1; rfid_flush(); WRITE_CMD(0x01); break; }

            if (v == 1) {
                WRITE_CMD(0x01);
                WRITE_CMD(0x80); Str_Lcd("SET HH(00-23):");
                WRITE_CMD(0xC0);
                input_val = getdigits();
                if (n != 3) break;
                if (input_val <= 23) {
                    CCR &= ~(1 << 0); HOUR = input_val; CCR |= (1 << 0);
                    WRITE_CMD(0x01); Str_Lcd("Saved!");
                } else {
                    WRITE_CMD(0x01); Str_Lcd("Invalid Hour!");
                }
                delay_ms(800);
            } else if (v == 2) {
                WRITE_CMD(0x01);
                WRITE_CMD(0x80); Str_Lcd("SET MM(00-59):");
                WRITE_CMD(0xC0);
                 input_val = getdigits();
                if (n != 3) break;
                if (input_val <= 59) {
                    CCR &= ~(1 << 0); MIN = input_val; SEC = 0; CCR |= (1 << 0);
                    WRITE_CMD(0x01); Str_Lcd("Saved!");
                } else {
                    WRITE_CMD(0x01); Str_Lcd("Invalid Min!");
                }
                delay_ms(800);
            }
            break;

        case 4: // EDIT DATE (DD / MM / YYYY / DoW) 
            WRITE_CMD(0x01);
            WRITE_CMD(0x80); Str_Lcd("1.DD 2.MM 3.YY");
            WRITE_CMD(0xC0); Str_Lcd("4.DoW 5.Back");

            v = keyvalue();
            delay_ms(200);

            if (v == 5)  { n = 2; break; }
            if (v == 99) { flag = 0; n = 0; last_sec = -1; rfid_flush(); WRITE_CMD(0x01); break; }

            switch (v) {
                case 1:
                    WRITE_CMD(0x01);
                    WRITE_CMD(0x80); Str_Lcd("SET DD(01-31):");
                    WRITE_CMD(0xC0);
                    input_val = getdigits();
                    if (n != 4) break;
                    if (input_val >= 1 && input_val <= get_max_days(MONTH ? MONTH : 1, YEAR ? YEAR : 2026)) {
                        CCR &= ~(1 << 0); DOM = input_val; CCR |= (1 << 0);
                        WRITE_CMD(0x01); Str_Lcd("Saved!");
                    } else {
                        WRITE_CMD(0x01); Str_Lcd("Invalid Day!");
                    }
                    delay_ms(800);
                    break;

                case 2:
                    WRITE_CMD(0x01);
                    WRITE_CMD(0x80); Str_Lcd("SET MM(01-12):");
                    WRITE_CMD(0xC0);
                    input_val = getdigits();
                    if (n != 4) break;
                    if (input_val >= 1 && input_val <= 12) {
                        CCR &= ~(1 << 0);
                        MONTH = input_val;
                        if (DOM > get_max_days(MONTH, YEAR ? YEAR : 2026)) {
                            DOM = get_max_days(MONTH, YEAR ? YEAR : 2026);
                        }
                        CCR |= (1 << 0);
                        WRITE_CMD(0x01); Str_Lcd("Saved!");
                    } else {
                        WRITE_CMD(0x01); Str_Lcd("Invalid Month!");
                    }
                    delay_ms(800);
                    break;

                case 3:
                    WRITE_CMD(0x01);
                    WRITE_CMD(0x80); Str_Lcd("SET YYYY:");
                    WRITE_CMD(0xC0);
                    input_val = get_year();
                    if (n != 4) break;
                    if (input_val >= 2026 && input_val <= 2099) {
                        CCR &= ~(1 << 0);
                        YEAR = input_val;
                        if (MONTH >= 1 && MONTH <= 12 && DOM > get_max_days(MONTH, YEAR)) {
                            DOM = get_max_days(MONTH, YEAR);
                        }
                        CCR |= (1 << 0);
                        WRITE_CMD(0x01); Str_Lcd("Saved!");
                    } else {
                        WRITE_CMD(0x01); Str_Lcd("Invalid Year!");
                    }
                    delay_ms(800);
                    break;

                case 4:
                    WRITE_CMD(0x01);
                    WRITE_CMD(0x80); Str_Lcd("SET DoW(0-6):");
                    WRITE_CMD(0xC0);
                    input_val = keyvalue();
                    if (input_val <= 6) {
                        CCR &= ~(1 << 0); DOW = input_val; CCR |= (1 << 0);
                        WRITE_CMD(0x01); Str_Lcd("Saved!");
                    } else {
                        WRITE_CMD(0x01); Str_Lcd("Invalid DoW!");
                    }
                    delay_ms(800);
                    break;

                default:
                    break;
            }

            // Mark RTC ready once DD, MM, and YYYY are all valid 
            if (YEAR >= 2026 && YEAR <= 2099 && MONTH >= 1 && MONTH <= 12 &&
                DOM >= 1 && DOM <= get_max_days(MONTH, YEAR)) {
                //rtc_valid = 1;
            }
            break;

	case 5: /* LOCAL 3-ADMIN EEPROM MENU (No PC needed) */
        {
            char tap_card[12];
            unsigned char slot, i;

            WRITE_CMD(0x01);
            WRITE_CMD(0x80); Str_Lcd("ADM SLOT: 1 2 3");
            WRITE_CMD(0xC0); Str_Lcd("4.VIEW  5.BACK");

            v = keyvalue();
            delay_ms(200);

            if (v == 5)  { n = 1; break; }
            if (v == 99) { flag = 0; n = 0; last_sec = -1; rfid_flush(); WRITE_CMD(0x01); break; }

            if (v == 4)
            {
                if (admin_count == 0)
                {
                    WRITE_CMD(0x01); WRITE_CMD(0x80); Str_Lcd("NO ADMIN SAVED!");
                    delay_ms(1200);
                    break;
                }
                for (i = 0; i < admin_count; i++)
                {
                    WRITE_CMD(0x01);
                    WRITE_CMD(0x80); Str_Lcd("ADMIN "); WRITE_DATA((unsigned char)('1' + i)); WRITE_DATA(':');
                    WRITE_CMD(0xC0); Str_Lcd(admin_cards[i]);
                    delay_ms(1500);
                }
                break;
            }

            if (v >= 1 && v <= MAX_ADMINS)
            {
                slot = (unsigned char)(v - 1);

                /* Authorize with existing Admin card only if at least 1 is already saved */
                if (admin_count > 0)
                {
                    WRITE_CMD(0x01);
                    WRITE_CMD(0x80); Str_Lcd("TAP EXISTING");
                    WRITE_CMD(0xC0); Str_Lcd("ADMIN CARD...");

                    if (!wait_for_card_tap(tap_card))
                    {
                        WRITE_CMD(0x01); Str_Lcd("CANCELLED"); delay_ms(800); break;
                    }
                    if (!is_admin_card(tap_card))
                    {
                        WRITE_CMD(0x01); Str_Lcd("ACCESS DENIED!"); delay_ms(1000); break;
                    }
                }

                WRITE_CMD(0x01);
                WRITE_CMD(0x80); Str_Lcd("SLOT "); WRITE_DATA((unsigned char)('1' + slot)); Str_Lcd(": TAP NEW");
                WRITE_CMD(0xC0); Str_Lcd("ADMIN CARD...");

                if (!wait_for_card_tap(tap_card))
                {
                    WRITE_CMD(0x01); Str_Lcd("CANCELLED"); delay_ms(800); break;
                }

                admin_set_slot(slot, tap_card);
                admin_eeprom_load();

                WRITE_CMD(0x01);
                if (strcmp(admin_cards[slot], tap_card) == 0)
                {
                    WRITE_CMD(0x80); Str_Lcd("ADMIN SAVED!");
                    WRITE_CMD(0xC0); Str_Lcd(admin_cards[slot]);
                }
                else
                {
                    WRITE_CMD(0x80); Str_Lcd("EEPROM ERROR!");
                }
                delay_ms(1500);
            }
            break;
	}
    }
}

