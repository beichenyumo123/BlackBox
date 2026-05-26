#ifndef __BSP_SPI_FLASH_H
#define __BSP_SPI_FLASH_H

#include "stm32f4xx.h"
#include "core/bsp_blackbox.h"

/* ============ 内部 Flash 底层操作（替代 W25Q64） ============ */
#define FLASH_EVENT_SECTOR       FLASH_Sector_8
#define FLASH_EVENT_BASE_ADDR    0x08080000

void SPI_Flash_Init(void);
uint16_t SPI_Flash_ReadID(void);
void SPI_Flash_EraseSector(uint32_t addr);
void SPI_Flash_PageWrite(uint32_t addr, uint8_t *buf, uint16_t len);
void SPI_Flash_Read(uint32_t addr, uint8_t *buf, uint16_t len);

/* ============ 黑匣子高级接口 ============ */

/* 保存一条事件 —— 报警时由 main.c 调用 */
uint8_t BlackBox_SaveEvent(BlackBoxEvent_t *event);

/* 按序号读取一条事件 —— 回放时由 main.c 调用 */
uint8_t BlackBox_ReadEvent(uint32_t index, BlackBoxEvent_t *event);

/* 获取当前已存储事件总数 */
uint32_t BlackBox_GetEventCount(void);

#endif /* __BSP_SPI_FLASH_H */
