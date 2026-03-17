// main.c
#include "stm32f10x.h"
#include "uart.h"
#include "cmd.h"
#include <stdio.h>
#include "servo_action_group.h"
#include "servo.h"
#include "w25q64.h"
#include "main.h"
#include "ps2_setup.h"
#include "ps2.h"
#include "ps2_spi.h"
#include "ps2_loop.h"


u8 i=0;
u8 ps2_buf[9]={0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
u8 ps2_mode=0;
u8 cmd_return[100];


static void delay(uint32_t count)
{
    uint32_t i, j;
    for (i = 0; i < count; i++)
        for (j = 0; j < 1000; j++);
}

int main(void)
{
    int version = 4;

    uart_init(115200);      // USART1 调试
    uart3_init(9600);       // USART3 蓝牙（TXD3/RXD3）
    cmd_init();
    Servo_Init();

	setup_systick();
	setup_spi();
	setup_ps2();
    w25_init();
    delay(10);
	
    printf("init success!\r\n");
    printf("version : %d\r\n", version);
    while (1)
    {
        cmd_poll();   // 正常业务循环
		loop_ps2();
		
		
		
    }
}

