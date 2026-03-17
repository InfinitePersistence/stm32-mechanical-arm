#ifndef __UART_H
#define __UART_H

#include "stm32f10x.h"
#include "stm32f10x_rcc.h"
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

// 函数声明
void uart_init(uint32_t baud);
void uart_send_byte(uint8_t data);
int uart_read_byte(uint8_t *out);
void uart3_init(uint32_t baud);
//USART2的收发说明
void uart3_send_byte(uint8_t data);
void uart3_send_str(const char *s);
int  uart3_read_byte(uint8_t *out);



#define U1RX_MAX_LEN 128

extern char 		U1Rx_DATA[ U1RX_MAX_LEN ] ;  		//数据接收区
extern uint8_t U1RX_LEN ;												//数据接收长度
extern bool  	U1RX_IDLE_FLAG ;


#endif 
