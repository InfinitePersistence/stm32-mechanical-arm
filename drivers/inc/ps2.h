/****************************************************************************
 * 文件名   : ps2.h
 * 作者     : W
 * 日期     : 2019年12月03日
 * 所属     : 杭州众灵科技
 * 论坛     : www.ZL-robot.com
 * 功能描述 : PS2 手柄接口定义与按键映射
 ****************************************************************************/

#ifndef __PS2_H__
#define __PS2_H__

#include "stm32f10x.h"
#include "ps2_delay.h"

/*-----------------------------------------
   PS2 通信命令定义
-----------------------------------------*/
#define START_CMD       0x01    // 开始通信命令
#define ASK_DAT_CMD     0x42    // 请求数据命令

/*-----------------------------------------
   PS2 模式标识（手柄返回的 ID）
-----------------------------------------*/
#define PS2_MODE_GRN    0x41    // 绿灯模式（数字模式）
#define PS2_MODE_RED    0x73    // 红灯模式（模拟模式）

/*-----------------------------------------
   按键检测宏（依赖外部数组 ps2_buf[9]）
   说明：手柄返回数据为低有效（按下为0），故宏取反后为1表示按下。
-----------------------------------------*/
// 左侧十字方向键
#define PS2_LEFT_UP     (!(ps2_buf[3] & 0x10))
#define PS2_LEFT_RIGHT  (!(ps2_buf[3] & 0x20))
#define PS2_LEFT_DOWN   (!(ps2_buf[3] & 0x40))
#define PS2_LEFT_LEFT   (!(ps2_buf[3] & 0x80))

// 功能键
#define PS2_SELECT      (!(ps2_buf[3] & 0x01))
#define PS2_START       (!(ps2_buf[3] & 0x08))

// 右侧动作键（在 ps2_buf[4] 中）
#define PS2_RIGHT_UP    (!(ps2_buf[4] & 0x10))
#define PS2_RIGHT_RIGHT (!(ps2_buf[4] & 0x20))
#define PS2_RIGHT_DOWN  (!(ps2_buf[4] & 0x40))
#define PS2_RIGHT_LEFT  (!(ps2_buf[4] & 0x80))

// 肩部按键
#define PS2_LEFT_2      (!(ps2_buf[4] & 0x01))
#define PS2_RIGHT_2     (!(ps2_buf[4] & 0x02))
#define PS2_LEFT_1      (!(ps2_buf[4] & 0x04))
#define PS2_RIGHT_1     (!(ps2_buf[4] & 0x08))

/*-----------------------------------------
   摇杆轴值转换（转换为有符号数，中心为0）
   PS2 返回原始值 0x00~0xFF，中心约 0x7F/0x80。
-----------------------------------------*/
#define PS2_RIGHT_X     ((int)(ps2_buf[5] - 0x7F))
#define PS2_RIGHT_Y     ((int)(ps2_buf[6] - 0x80))
#define PS2_LEFT_X      ((int)(ps2_buf[7] - 0x7F))
#define PS2_LEFT_Y      ((int)(ps2_buf[8] - 0x80))

/*-----------------------------------------
   PS2 管脚映射宏（硬件连接：PA12~PA15）
-----------------------------------------*/
#define PS2_DAT         GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_15)   // 数据输入
#define PS2_CMD(x)      GPIO_WriteBit(GPIOA, GPIO_Pin_14, (BitAction)(x)) // 命令输出
#define PS2_ATT(x)      GPIO_WriteBit(GPIOA, GPIO_Pin_13, (BitAction)(x)) // 片选输出
#define PS2_CLK(x)      GPIO_WriteBit(GPIOA, GPIO_Pin_12, (BitAction)(x)) // 时钟输出

/*-----------------------------------------
   函数声明
-----------------------------------------*/
void ps2_init(void);                    // 初始化 PS2 引脚
uint8_t ps2_transfer(uint8_t dat);      // 发送/接收一个字节
void ps2_write_read(uint8_t *get_buf);  // 读取一帧手柄数据（9字节）

#endif /* __PS2_H__ */
