#include "protocol.h"
#include <stdio.h>

int uart_selftest(void)
{
    uint16_t cr1 = USART1->CR1;

    int ue = (cr1 & USART_CR1_UE) ? 1 : 0;
    int te = (cr1 & USART_CR1_TE) ? 1 : 0;
    int re = (cr1 & USART_CR1_RE) ? 1 : 0;

    printf("\r\n[UART1 STATUS]\r\n");
    printf("UE:%s  TX:%s  RX:%s\r\n",
           ue ? "ON" : "OFF",
           te ? "ON" : "OFF",
           re ? "ON" : "OFF");

    return 0;
}

