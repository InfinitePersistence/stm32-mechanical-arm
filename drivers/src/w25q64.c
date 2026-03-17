#include "w25q64.h"
#include "stm32f10x_gpio.h"
#include "stm32f10x_rcc.h"
#include "stm32f10x_spi.h"
#include <string.h>

/*
 * W25Q64 使用 SPI2
 *   PB13 -> SPI1_SCK  	-> W25 CLK
 *   PB15 -> SPI1_MOSI 	-> W25 SI
 *   PB14 -> SPI1_MISO 	-> W25 SO
 *   PB12 -> CS     		-> W25 CS
 */


#define W25_CS_PORT   GPIOB
#define W25_CS_PIN    GPIO_Pin_12

void w25_cs_low(void)  { GPIO_ResetBits(W25_CS_PORT, W25_CS_PIN); }	// CS 拉低：选中 Flash
void w25_cs_high(void) { GPIO_SetBits(W25_CS_PORT, W25_CS_PIN); }		// CS 拉高



//初始化 SPI1和GPIO
static void spi2_gpio_spi_init(void)
{
    GPIO_InitTypeDef gpio;
    SPI_InitTypeDef  spi;

		RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
		RCC_APB1PeriphClockCmd(RCC_APB1Periph_SPI2, ENABLE);

    //  SCK,  MOSI -> AF PP
    gpio.GPIO_Pin = GPIO_Pin_13 | GPIO_Pin_15;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    gpio.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_Init(GPIOB, &gpio);

    //  MISO 
    gpio.GPIO_Pin = GPIO_Pin_14;
    gpio.GPIO_Mode = GPIO_Mode_IN_FLOATING;//浮空输入
    GPIO_Init(GPIOB, &gpio);

    // CS 
    gpio.GPIO_Pin = W25_CS_PIN;
    gpio.GPIO_Mode = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(W25_CS_PORT, &gpio);
		
		//默认拉高cs
    w25_cs_high();
		
		//复位
    SPI_I2S_DeInit(SPI2);
		
		
		
    spi.SPI_Direction = SPI_Direction_2Lines_FullDuplex;		//全双工
    spi.SPI_Mode = SPI_Mode_Master;													//主机
    spi.SPI_DataSize = SPI_DataSize_8b;											//8位数据帧
    spi.SPI_CPOL = SPI_CPOL_Low;     												// Mode 0-空闲时 SCK 为低电平
    spi.SPI_CPHA = SPI_CPHA_1Edge;   												// CPHA=0：第1个边沿采样（Mode 0
    spi.SPI_NSS = SPI_NSS_Soft;															// 软件管理 NSS（CS 用 GPIO 控制）
    spi.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_64; 	// 分频，先慢<<<<------------------------------
    spi.SPI_FirstBit = SPI_FirstBit_MSB;										// 高位先传（W25 默认 
    spi.SPI_CRCPolynomial = 7;															// CRC 多项式
    SPI_Init(SPI2, &spi);


		//使能
    SPI_Cmd(SPI2, ENABLE);
}



/*
 * SPI2 发送 1 字节并同时接收 1 字节
 *
 * 参数 data：要发送的数据
 * 返回值：同时收到的数据
 */
uint8_t spi2_txrx(uint8_t data)
{		
		//等待缓冲区空
    while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_TXE) == RESET) {}
			SPI_I2S_SendData(SPI2, data);//写入发送寄存器,启动一帧传输
			//等待缓冲区非空(收到数据)
    while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_RXNE) == RESET) {}
			//读DR并返回字节
    return (uint8_t)SPI_I2S_ReceiveData(SPI2);
}



//w25初始化,
void w25_init(void)
{
    spi2_gpio_spi_init();
}

/*
 * 读取 W25Q64 的 JEDEC ID
 * 指令 0x9F：Read JEDEC ID
 * 典型返回 3 字节：
 *   Manufacturer ID (Winbond: 0xEF)
 *   Memory Type      (常见 0x40)
 *   Capacity         (W25Q64 常见 0x17)
 *
 * 返回值：把 3 字节拼成 24 位：0xMMTTCC
 * 例如：0xEF4017
 */
uint32_t w25_read_jedec_id(void)
{
    uint8_t m, t, c;
		
	//拉低cs来选中flash
    w25_cs_low();
	
    spi2_txrx(0x9F);     // JEDEC ID指令
	
	//连续读 3 个字节（通过发送 dummy 0xFF 来产生时钟）
    m = spi2_txrx(0xFF);
    t = spi2_txrx(0xFF);
    c = spi2_txrx(0xFF);
	//  结束事务拉低
    w25_cs_high();

		//拼接然后返回
    return ((uint32_t)m << 16) | ((uint32_t)t << 8) | c;
}

// 常用指令
#define W25_CMD_WREN      0x06
#define W25_CMD_RDSR1     0x05
#define W25_CMD_SE_4K     0x20
#define W25_CMD_PP        0x02
#define W25_CMD_READ      0x03

// SR1 位定义
#define W25_SR1_WIP       0x01   // Write In Progress
#define W25_SR1_WEL       0x02   // Write Enable Latch

static void w25_write_enable(void)
{
    w25_cs_low();
    spi2_txrx(W25_CMD_WREN);
    w25_cs_high();
}

static uint8_t w25_read_status1(void)
{
    uint8_t sr;
    w25_cs_low();
    spi2_txrx(W25_CMD_RDSR1);
    sr = spi2_txrx(0xFF);
    w25_cs_high();
    return sr;
}

static void w25_wait_busy(void)
{
    // 等待 WIP=0
    while (w25_read_status1() & W25_SR1_WIP) {;}
}

void w25_erase_sector4k(uint32_t addr)
{
    w25_write_enable();

    w25_cs_low();
    spi2_txrx(W25_CMD_SE_4K);
    spi2_txrx((addr >> 16) & 0xFF);
    spi2_txrx((addr >> 8) & 0xFF);
    spi2_txrx(addr & 0xFF);
    w25_cs_high();

    w25_wait_busy();
}

void w25_read(uint32_t addr, uint8_t* buf, uint32_t len)
{
    w25_cs_low();
    spi2_txrx(W25_CMD_READ);
    spi2_txrx((addr >> 16) & 0xFF);
    spi2_txrx((addr >> 8) & 0xFF);
    spi2_txrx(addr & 0xFF);

    for (uint32_t i = 0; i < len; i++)
        buf[i] = spi2_txrx(0xFF);

    w25_cs_high();
}

void w25_page_program(uint32_t addr, const uint8_t* buf, uint16_t len)
{
    // 页编程最大 256B，且不能跨页
    if (len == 0) return;
    if (len > 256) len = 256;

    w25_write_enable();

    w25_cs_low();
    spi2_txrx(W25_CMD_PP);
    spi2_txrx((addr >> 16) & 0xFF);
    spi2_txrx((addr >> 8) & 0xFF);
    spi2_txrx(addr & 0xFF);

    for (uint16_t i = 0; i < len; i++)
        spi2_txrx(buf[i]);

    w25_cs_high();

    w25_wait_busy();
}


//自动擦除扇区

#define W25_SECTOR_SIZE   4096
#define W25_PAGE_SIZE     256

void w25_erase_range(uint32_t addr, uint32_t len)
{
    if (len == 0) return;

    uint32_t start = addr & ~(W25_SECTOR_SIZE - 1);                  // 向下对齐 4KB
    uint32_t end   = (addr + len + W25_SECTOR_SIZE - 1) & ~(W25_SECTOR_SIZE - 1); // 向上对齐 4KB

    for (uint32_t a = start; a < end; a += W25_SECTOR_SIZE)
    {
        w25_erase_sector4k(a);
    }
}

//自动拆页写

void w25_write(uint32_t addr, const uint8_t* buf, uint32_t len)
{
    if (len == 0) return;

    while (len)
    {
        uint32_t page_off = addr & (W25_PAGE_SIZE - 1);       // 当前地址在页内偏移
        uint32_t space    = W25_PAGE_SIZE - page_off;         // 本页剩余空间
        uint16_t chunk    = (len < space) ? (uint16_t)len : (uint16_t)space;

        // 这一段写保证不会跨页
        w25_page_program(addr, buf, chunk);

        addr += chunk;
        buf  += chunk;
        len  -= chunk;
    }
}














//================================================================
/*
为什么要
    m = spi1_txrx(0xFF);
    t = spi1_txrx(0xFF);
    c = spi1_txrx(0xFF);
SPI 的时钟永远是“主机（STM32）产生的”，从机（W25Q64）自己不会“推送数据”和“自动打时钟”。
想从它那儿读出 3 个字节，就必须让 STM32 继续输出 24 个 SCK 脉冲，
它才有机会把 3 个字节一位一位移出来给




JEDEC ID 是什么
JEDEC ID 是 Flash 芯片出厂就“烧”在芯片里的身份信息
读到 EF4017：大概率接线/模式正确，芯片确实是 W25Q64（或兼容）
读到 FFFFFF：经常代表 MISO 悬空/没选中芯片/没打到时钟（线或 CS 问题）
读到 000000：可能 MISO 被拉低/短路/模式错误等



*/

