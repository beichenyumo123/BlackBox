#include "bsp_spi_flash.h"

static uint32_t g_event_count = 0;  /* 当前已存储事件数 */

/* ============ 底层 SPI 驱动 ============ */

void SPI_Flash_Init(void)
{
    /* TODO:
     * 1. 配置 SPI 对应的 GPIO (SCK/MISO/MOSI/CS)
     * 2. 配置 SPI 为主模式，8bit，CPOL=0,CPHA=0，预分频 4
     * 3. 发送 0xAB 读取 ID 验证通信
     */
}

uint16_t SPI_Flash_ReadID(void)
{
    /* TODO: 发送 0xAB 命令 + 3 字节 dummy，返回 Manufacturer ID + Device ID */
    return 0xEF13; /* W25Q64 预期返回值 */
}

void SPI_Flash_EraseSector(uint32_t addr)
{
    /* TODO:
     * 1. 写使能 (0x06)
     * 2. 扇区擦除 (0x20) + 24bit 地址
     * 3. 等待忙标志清除
     */
}

void SPI_Flash_PageWrite(uint32_t addr, uint8_t *buf, uint16_t len)
{
    /* TODO:
     * 1. 写使能 (0x06)
     * 2. 页写入 (0x02) + 24bit 地址 + 数据（一页最多 256 字节）
     * 3. 等待忙标志清除
     */
}

void SPI_Flash_Read(uint32_t addr, uint8_t *buf, uint16_t len)
{
    /* TODO: 发送 0x03 + 24bit 地址，然后持续读取 len 字节 */
}

/* ============ 黑匣子高级接口（环形存储） ============ */

uint8_t BlackBox_SaveEvent(BlackBoxEvent_t *event)
{
    /*
     * TODO: 环形存储逻辑
     * 1. 计算当前写入地址 = FLASH_EVENT_START_ADDR + g_event_count * EVENT_SIZE
     * 2. 若超出扇区容量，擦除并从起始地址重新开始（环形覆盖）
     * 3. 调用 SPI_Flash_PageWrite 写入 event
     * 4. g_event_count++，若超过 MAX_EVENT_COUNT 则回绕
     */
    return 0;
}

uint8_t BlackBox_ReadEvent(uint32_t index, BlackBoxEvent_t *event)
{
    if (index >= g_event_count) return 1; /* 越界 */

    uint32_t addr = FLASH_EVENT_START_ADDR + index * EVENT_SIZE;
    SPI_Flash_Read(addr, (uint8_t *)event, EVENT_SIZE);
    return 0;
}

uint32_t BlackBox_GetEventCount(void)
{
    return g_event_count;
}
