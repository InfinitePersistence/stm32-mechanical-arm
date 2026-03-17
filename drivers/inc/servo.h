#ifndef __SERVO_H__
#define __SERVO_H__

#include "stm32f10x.h"
#include <stdlib.h>
#include <stdio.h>
#include "servo_action_group.h"

// 舵机初始位置角度
#define Servo_Init_Position_0	0	
#define Servo_Init_Position_1	0
#define Servo_Init_Position_2	0
#define Servo_Init_Position_3	0
#define Servo_Init_Position_4	0
#define Servo_Init_Position_5	0
		
#define ACC_CCR		74		// 前CCR加速 前10°加速	1 -> max_step
#define DEC_CCR		74		// 后CCR减速 后10°减速	max_step -> 1

// 通用宏定义（避免重复定义）
#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif

// 舵机状态结构体（新增动态步长相关字段）
typedef struct {
    int current_angle;    	// 当前角度
    int target_angle;    	 // 目标角度
    uint16_t current_ccr; 	// 当前PWM比较值
    uint16_t target_ccr;  	// 目标PWM比较值
    uint8_t is_moving;    	// 运动状态 (0:停止, 1:运动中)
    uint8_t stop_flag;    	// 停止标志 (0:否, 1:停止)
    int total_diff;       	// 总CCR差值（当前→目标的总差值）
    int moved_steps;     	// 已移动的步数（累计CCR变化量）
	uint16_t max_step;		// 根据时间算出最大步长
} Servo_t;


// 函数声明
void Servo_Init(void);		// 舵机初始化函数
void Servo_Move(int id, int angle, int time);	// 舵机指令下发	
void Servo_Stop(int id);    // 舵机急停   	




void Servo_Updata_hostcom(void);


extern Servo_t Servo[6];

#endif	//__SERVO_H__
