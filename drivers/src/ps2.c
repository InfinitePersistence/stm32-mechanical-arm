/****************************************************************************
 * 文件名   : ps2.c
 * 功能描述 : PS2 手柄驱动（软件 SPI 模拟）
 *
 * 硬件连接：
 *   - PA12 (CLK)  推挽输出，空闲为高
 *   - PA13 (ATT)  推挽输出，空闲为高（片选）
 *   - PA14 (CMD)  推挽输出，用于发送数据
 *   - PA15 (DAT)  上拉输入（空闲高电平）
 *
 * 通信协议要点：
 *   - 低位先行（LSB first）
 *   - 时钟下降沿触发，主机在下降沿发送数据，手柄在下降沿输出数据
 *   - 完整一帧为 9 字节
 *
 * 注意事项：
 *   - 时序依赖 delay_us()，需根据主频校准
 *   - 本驱动使用软件 GPIO 模拟，未使用硬件 SPI
 ****************************************************************************/

#include "ps2.h"
#include "ps2_spi.h"

/*-----------------------------------------
   函数: ps2_init
   描述: 初始化 PS2 通信引脚
-----------------------------------------*/
void ps2_init(void)
{
    ps2_spi_init();   // 调用底层 SPI 初始化
}

/*-----------------------------------------
   函数: ps2_transfer
   描述: 发送一个字节并接收一个字节（低位先行）
   参数: dat - 要发送的字节
   返回: 接收到的字节
-----------------------------------------*/
uint8_t ps2_transfer(uint8_t dat)
{
    uint8_t rd_data = 0;   // 接收数据缓冲区
    uint8_t i;

    for (i = 0; i < 8; i++)
    {
        // 将当前发送位（低位优先）输出到 CMD 线
        // PS2_CMD 宏期望一个布尔值，但 (dat & (1<<i)) 可能为 0 或非0，
        // 转换为 (BitAction) 时，非0会被视为 BitAction_SET，0 为 BitAction_RESET
        PS2_CMD((dat >> i) & 0x01);

        // 产生时钟脉冲：高 -> 低 -> 高
        PS2_CLK(1);
        delay_us(6);        // 时钟高电平保持时间
        PS2_CLK(0);
        delay_us(6);        // 时钟低电平保持时间（手柄在该期间输出数据）
        PS2_CLK(1);

        // 在时钟低电平期间或刚恢复高电平时读取 DAT 线
        if (PS2_DAT)
        {
            rd_data |= (1 << i);   // 若为高，对应位置1
        }
    }
    return rd_data;
}

/*-----------------------------------------
   函数: ps2_write_read
   描述: 读取一帧完整的手柄数据（9字节）
   参数: get_buf - 指向至少 9 字节的缓冲区，用于存放结果
-----------------------------------------*/
void ps2_write_read(uint8_t *get_buf)
{
    PS2_ATT(0);       // 片选仍可直接使用引脚宏

    get_buf[0] = ps2_spi_transfer(START_CMD);
    get_buf[1] = ps2_spi_transfer(ASK_DAT_CMD);
    // 后续字节发送占位数据（可改为发送0）
    get_buf[2] = ps2_spi_transfer(get_buf[0]);
    get_buf[3] = ps2_spi_transfer(get_buf[0]);
    get_buf[4] = ps2_spi_transfer(get_buf[0]);
    get_buf[5] = ps2_spi_transfer(get_buf[0]);
    get_buf[6] = ps2_spi_transfer(get_buf[0]);
    get_buf[7] = ps2_spi_transfer(get_buf[0]);
    get_buf[8] = ps2_spi_transfer(get_buf[0]);

    PS2_ATT(1);
	return;
}
