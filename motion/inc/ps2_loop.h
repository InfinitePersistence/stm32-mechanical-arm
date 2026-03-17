/**
 * ============================================================================
 * @file    z_loop.h
 * @brief   PS2 手柄主循环处理模块 - 头文件
 * 
 * @author  W
 * @date    2019年12月03日
 * @org     杭州众灵科技
 * @website www.ZL-robot.com
 * ============================================================================
 */

#ifndef __LOOP_H__
#define __LOOP_H__

#include "main.h"

/**
 * @brief  PS2 手柄主循环处理函数
 * @note   周期性读取并处理 PS2 手柄的所有输入（按键/摇杆）
 * @param  void
 * @return void
 */
void loop_ps2(void);


#endif
