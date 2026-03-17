#ifndef __W25Q64_H
#define 	__W25Q64_H


#include "stm32f10x.h"
#include <stdint.h>

void w25_init(void);//底层化flash
uint32_t w25_read_jedec_id(void);

void w25_cs_low(void);
void w25_cs_high(void);
uint8_t spi2_txrx(uint8_t data);

static void w25_write_enable(void);
static uint8_t w25_read_status1(void);
static void w25_wait_busy(void);
void w25_erase_sector4k(uint32_t addr);
void w25_page_program(uint32_t addr, const uint8_t* buf, uint16_t len);

// ======================通用接口=================================
void w25_erase_range(uint32_t addr, uint32_t len);	// 擦除扇区
void w25_write(uint32_t addr, const uint8_t* buf, uint32_t len);
void w25_read(uint32_t addr, uint8_t* buf, uint32_t len);
#endif
