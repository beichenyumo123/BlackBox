/**
  ******************************************************************************
  * @file    bsp_spi_flash.c
  * @brief   内部 Flash 事件存储（替代 W25Q64）
  * @note    使用 STM32F407 内部 Flash 扇区 8 (0x08080000, 128KB)
  *          扇区擦除后所有位 = 1，编程只能 1→0，按 32-bit 写入
  ******************************************************************************
  */

#include "bsp_spi_flash.h"
#include <string.h>

static uint32_t g_event_count = 0;

/* ==================== 内部 Flash 初始化 ==================== */

void SPI_Flash_Init(void)
{
    uint32_t i;

    g_event_count = 0;
    for (i = 0; i < MAX_EVENT_COUNT; i++)
    {
        uint32_t addr = FLASH_EVENT_BASE_ADDR + i * EVENT_SIZE;
        /* 擦除后全为 0xFF，若 timestamp ≠ 0xFFFFFFFF 则该槽位有效 */
        if (*(volatile uint32_t *)addr != 0xFFFFFFFF)
        {
            g_event_count++;
        }
        else
        {
            break; /* 遇到第一个空槽即停止 */
        }
    }
}

/* ==================== 底层兼容接口（内部 Flash 无需 SPI） ==================== */

uint16_t SPI_Flash_ReadID(void)
{
    return 0xFFFF; /* 内部 Flash，无芯片 ID */
}

void SPI_Flash_EraseSector(uint32_t addr)
{
    (void)addr;
    __disable_irq();
    FLASH_Unlock();
    FLASH_EraseSector(FLASH_EVENT_SECTOR, VoltageRange_3);
    while (FLASH_GetFlagStatus(FLASH_FLAG_BSY));
    FLASH_Lock();
    __enable_irq();
}

void SPI_Flash_PageWrite(uint32_t addr, uint8_t *buf, uint16_t len)
{
    uint16_t i;

    __disable_irq();
    FLASH_Unlock();

    for (i = 0; i < len; i += 4)
    {
        FLASH_ProgramWord(addr + i, *(uint32_t *)(buf + i));
        while (FLASH_GetFlagStatus(FLASH_FLAG_BSY));
    }

    FLASH_Lock();
    __enable_irq();
}

void SPI_Flash_Read(uint32_t addr, uint8_t *buf, uint16_t len)
{
    memcpy(buf, (void *)addr, len);
}

/* ==================== 黑匣子事件存储 ==================== */

uint8_t BlackBox_SaveEvent(BlackBoxEvent_t *event)
{
    uint32_t addr;

    /* 环形覆盖：事件数达到上限时擦除扇区，从头开始 */
    if (g_event_count >= MAX_EVENT_COUNT)
    {
        __disable_irq();
        FLASH_Unlock();
        FLASH_EraseSector(FLASH_EVENT_SECTOR, VoltageRange_3);
        while (FLASH_GetFlagStatus(FLASH_FLAG_BSY));
        FLASH_Lock();
        __enable_irq();
        g_event_count = 0;
    }

    addr = FLASH_EVENT_BASE_ADDR + g_event_count * EVENT_SIZE;

    {
        uint32_t *p = (uint32_t *)event;
        uint32_t i;
        uint32_t word_count = EVENT_SIZE / 4;

        __disable_irq();
        FLASH_Unlock();
        for (i = 0; i < word_count; i++)
        {
            FLASH_ProgramWord(addr + i * 4, p[i]);
            while (FLASH_GetFlagStatus(FLASH_FLAG_BSY));
        }
        FLASH_Lock();
        __enable_irq();
    }

    g_event_count++;
    return 0;
}

uint8_t BlackBox_ReadEvent(uint32_t index, BlackBoxEvent_t *event)
{
    if (index >= g_event_count) return 1;

    uint32_t addr = FLASH_EVENT_BASE_ADDR + index * EVENT_SIZE;
    memcpy(event, (void *)addr, EVENT_SIZE);
    return 0;
}

uint32_t BlackBox_GetEventCount(void)
{
    return g_event_count;
}
