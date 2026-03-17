/****************************************************************************
 * 文件名   : ps2_spi.c
 * 功能描述 : PS2 手柄软件 SPI 底层实现
 *
 * 实现细节：
 *   - 时钟下降沿触发，主机在下降沿发送数据，在低电平期间读取输入。
 *   - 单字节传输遵循 LSB first（低位先行）。
 *   - 时序由 `delay_us()` 控制，需根据实际主频调整。
 *
 * 依赖：
 *   - 需要外部提供微秒级延时函数 `delay_us(uint32_t us)`。
 ****************************************************************************/

#include "ps2_spi.h"
#include "ps2_delay.h"

/*-----------------------------------------
   函数: ps2_spi_init
   描述: 初始化 PS2 通信引脚
-----------------------------------------*/
void ps2_spi_init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_StructInit(&GPIO_InitStructure);
    // 使能 GPIOA 和 AFIO 时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_AFIO, ENABLE);

    // 完全禁用 JTAG/SWD，释放 PA13/PA14/PA15 作为普通 IO
    GPIO_PinRemapConfig(GPIO_Remap_SWJ_Disable, ENABLE);

    // 配置 PA12(CLK), PA13(ATT), PA14(CMD) 为推挽输出
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_12 | GPIO_Pin_13 | GPIO_Pin_14;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    // 配置 PA15(DAT) 为上拉输入（空闲高电平）
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_15;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    // 初始化引脚状态：片选高，命令高，时钟高（空闲状态）
    PS2_ATT(1);
    PS2_CMD(1);
    PS2_CLK(1);
}

/*-----------------------------------------
   函数: ps2_spi_transfer
   描述: 发送一个字节并接收一个字节（低位先行）
   参数: dat - 要发送的字节
   返回: 接收到的字节
-----------------------------------------*/
uint8_t ps2_spi_transfer(uint8_t dat)
{
    uint8_t rd_data = 0;   // 接收数据缓冲区
    uint8_t i;

    for (i = 0; i < 8; i++)
    {
        // 将当前发送位（低位优先）输出到 CMD 线
        PS2_CMD((dat >> i) & 0x01);

        // 产生时钟脉冲：高 -> 低 -> 高
        PS2_CLK(1);
        delay_us(6);        // 时钟高电平保持时间
        PS2_CLK(0);
        delay_us(6);        // 时钟低电平保持时间（手柄在该期间输出数据）
        PS2_CLK(1);

        // 在时钟低电平期间或刚恢复高电平时读取 DAT 线
        if (PS2_CS)
        {
            rd_data |= (1 << i);   // 若为高，对应位置1
        }
    }
    return rd_data;
}
