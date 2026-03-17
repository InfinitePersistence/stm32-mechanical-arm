#ifndef __SERVO_ACTION_GROUP_H__
#define __SERVO_ACTION_GROUP_H__

#include "stm32f10x.h"
#include <string.h>
#include "servo.h"
#include "ag_store.h"
#include "w25q64.h"

#define ACTION_MAX	20	//运动组最长步数

//------------ 全局变量 --------
extern int Action_group[ACTION_MAX*3*6];	
extern uint16_t par_id;	
extern uint16_t Action_group_ID;	// 运动组ID

extern uint8_t Action_exec_flag, Action_busy_flag;	// 运动标志位，忙标志位
extern uint16_t count, max_time;					// 步数，最长执行时间


//------------ 存储/读取运动组 --------
extern void Action_group_Init_W25(void);
extern void Action_group_Wirte_W25(uint16_t Action_group_ID);	// 存储运动组指令到W25Q64
extern void Action_group_Read_W25(uint16_t Action_group_ID);	// 读取运动组指令

//------------ 运动组运动 --------
extern void Action_group_loop(void);	// 运动组驱动函数
extern void Action_group_Move(void);	// 运动组开始运动指令函数
	
#endif	//__SERVO_ACTION_GROUP_H__




