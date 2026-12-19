#include <LPC214X.H>
void delay_s(unsigned int i)
{
	T0PC = 0x0;
	T0TC = 0X0;
	T0TCR = 0X0;
	T0PR = 15000000 -1;
	T0TCR = 1 << 0;
	while(T0TC < i);
	T0TCR = 0X0;
}
void delay_ms(unsigned int i)
{
    T0PC = 0x0;
	T0TC = 0X0;
	T0TCR = 0X0;
	T0PR = 15000 -1;
	T0TCR = 1 << 0;
	while(T0TC < i);
	T0TCR = 0X0;
}
void delay_us(unsigned int i)
{
	T0PC = 0x0;
	T0TC = 0X0;
	T0TCR = 0X0;
	T0PR = 15 -1;
	T0TCR = 1 << 0;
	while(T0TC < i);
	T0TCR = 0X0;
}
void Timer1_init(void)
{
	T1TCR = 0X0;
	T1TCR = 0X02;
	T1PR = 15000 - 1;
	T1TCR = 0X01;
}

