#include <LPC214X.H>
#include "userio.h"

//extern volatile unsigned int flag;

void EINT_IRQ(void) __irq
{
    flag = 1;
    EXTINT = (1 << 0);          /* Clear EINT0 interrupt flag */
    VICVectAddr = 0x0;          /* Acknowledge VIC */
}

void ENIT_EN(void)
{
    PINSEL1 = (PINSEL1 & ~0x03U) | 0x01U;  /* P0.16 = EINT0 only (keeps LCD P0.17-P0.23 safe) */
    EXTMODE  |= (1 << 0);                  /* EINT0 edge-sensitive */
    EXTINT    = (1 << 0);                  /* Clear any pending EINT0 flag before enabling */

    VICIntSelect &= ~(1 << 14);            /* Channel 14 (EINT0) as IRQ */
    VICVectAddr2  = (unsigned int)EINT_IRQ;/* Slot 2 (Slot 0 = UART1, Slot 1 = UART0) */
    VICVectCntl2  = (1 << 5) | 14;         /* Enable Slot 2 for Channel 14 */
    VICIntEnable  = (1 << 14);             /* Enable EINT0 in VIC */
}
