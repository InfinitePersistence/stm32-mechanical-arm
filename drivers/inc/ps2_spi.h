/****************************************************************************
 * 文件名   : ps2_spi.h
 * 功能描述 : PS2 手柄软件 SPI 底层接口定义
 *
 * 硬件连接（固定使用 PA12~PA15）：
 *   - PA12 (CLK)  推挽输出，空闲为高
 *   - PA13 (ATT)  推挽输出，空闲为高（片选）
 *   - PA14 (CMD)  推挽输出，用于发送数据
 *   - PA15 (DAT)  上拉输入（空闲高电平）
 *
 * 说明：
 *   - 本模块提供最底层的 SPI 位操作，不包含 PS2 协议帧处理。
 *   - 时序依赖外部的 `delay_us()` 函数，请确保其已实现。
 ****************************************************************************/

#ifndef __PS2_SPI_H
#define __PS2_SPI_H

#include "stm32f10x.h"

/*-----------------------------------------
   PS2 管脚映射宏（直接操作 GPIOA）
-----------------------------------------*/
#define PS2_CS          GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_15)   	  // 数据输入
#define PS2_CMD(x)      GPIO_WriteBit(GPIOA, GPIO_Pin_14, (BitAction)(x)) // 命令输出
#define PS2_ATT(x)      GPIO_WriteBit(GPIOA, GPIO_Pin_13, (BitAction)(x)) // 片选输出
#define PS2_CLK(x)      GPIO_WriteBit(GPIOA, GPIO_Pin_12, (BitAction)(x)) // 时钟输出

/*-----------------------------------------
   函数声明
-----------------------------------------*/
/**
 * @brief 初始化 PS2 通信所需的 GPIO 引脚
 * @note  该函数会禁用 JTAG/SWD 以释放 PA15，执行后无法再使用调试器。
 */
void ps2_spi_init(void);

/**
 * @brief 通过软件 SPI 发送一个字节并接收一个字节（低位先行）
 * @param dat 要发送的字节
 * @return 接收到的字节
 */
uint8_t ps2_spi_transfer(uint8_t dat);

#endif /* __PS2_SPI_H */
