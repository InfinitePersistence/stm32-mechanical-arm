/****************************************************************************
	*	@笔者	：	W
	*	@日期	：	2019年12月03日
	*	@所属	：	杭州众灵科技
	*	@论坛	：	www.ZL-robot.com
 ****************************************************************************/

#ifndef __SETUP_H__
#define __SETUP_H__

#include "ps2_timer.h"
#include "ps2_spi.h"
#include "ps2.h"
#include "main.h"

/*******初始化函数声明*******/
void setup_systick(void);	//初始化滴答时钟，1S增加一次systick_ms的值
void setup_spi(void);		//初始化spi
void setup_ps2(void);			//初始化PS2手柄

#endif
