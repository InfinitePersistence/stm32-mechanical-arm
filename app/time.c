#include "time.h"

// 使用 SysTick 的内核时钟（AHB = 72MHz），每 1μs 计数 72 次
static uint32_t fac_us;  // 1 微秒对应的 SysTick 计数次数

// 初始化：设置 SysTick 每 1ms 中断一次？不，我们不用中断，只用计数
void Timer_Init(void)
{
    // 关闭 SysTick 并设置为使用 AHB 时钟（72MHz）
    SysTick->CTRL = 0;                                   
    SysTick->LOAD = 0xFFFFFF;                            // 重装载值设为最大值
    SysTick->VAL  = 0;                                    // 清空当前值
    SysTick->CTRL = SysTick_CTRL_ENABLE_Msk |            // 使能 SysTick
                    SysTick_CTRL_CLKSOURCE_Msk;          // 使用 AHB 时钟（72MHz）

    // 计算 1 微秒需要的 tick 数
    fac_us = SystemCoreClock / 1000000;                   // 72MHz 时 = 72
}

// 微秒延时（阻塞）
void delay_us(uint32_t us)
{
    uint32_t ticks = us * fac_us;                          // 需要等待的 tick 总数
    uint32_t start = SysTick->VAL;                         // 起始计数值（递减计数器）
    uint32_t current, t;

    while (1)
    {
        current = SysTick->VAL;                            // 当前计数值（递减）
        if (current <= start)                               // 正常递减，未溢出
            t = start - current;
        else                                                 // 溢出（从 0 跳回最大值）
            t = (start + (SysTick->LOAD + 1)) - current;    // 计算已过 tick 数

        if (t >= ticks) break;                              // 达到延时时间
    }
}

// 毫秒延时（调用微秒延时实现）
void delay_ms(uint32_t ms)
{
    while (ms--)
    {
        delay_us(1000);
    }
}

// 秒延时
void delay_s(uint32_t s)
{
    while (s--)
    {
        delay_ms(1000);
    }
}
