#ifndef __MY_TIME_H
#define __MY_TIME_H

#include "stm32f10x.h"

/* 初始化 SysTick 延时（必须放在系统时钟初始化之后） */
void Timer_Init(void);

/* 阻塞式延时函数 */
void delay_us(uint32_t us);   // 微秒延时（最大约 1.86 秒，长延时请用 delay_ms）
void delay_ms(uint32_t ms);   // 毫秒延时
void delay_s(uint32_t s);     // 秒延时


#endif
