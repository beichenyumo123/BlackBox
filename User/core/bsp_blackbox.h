#ifndef __BSP_BLACKBOX_H
#define __BSP_BLACKBOX_H

#include "stm32f4xx.h"

/* ==================== 系统状态枚举 ==================== */
typedef enum {
    STATE_NORMAL = 0,   /* 正常巡检，OLED 显示实时环境数据 */
    STATE_ALARM,        /* 烟雾超标触发报警，蜂鸣器响，后台写 Flash */
    STATE_REPLAY        /* 旋钮按下进入回放模式，翻阅历史记录 */
} SystemState_t;

/* ==================== 黑匣子事件记录结构体 ==================== */
typedef struct {
    uint32_t timestamp;      /* 时间戳（基本定时器自增模拟秒数） */
    uint8_t  trigger_src;    /* 触发源: 1=烟雾, 2=温度, 3=湿度 */

    /* 事故瞬间环境数据 */
    float    temp;           /* 峰值温度 (DHT11) */
    float    humi;           /* 峰值湿度 (DHT11) */
    uint16_t smoke_val;      /* 烟雾 ADC 模拟量数值 */

    /* 联动执行状态 */
    uint8_t  buzzer_status;  /* 0=安静, 1=警报鸣叫中 */
} BlackBoxEvent_t;

/* ==================== 系统阈值配置 ==================== */
#define SMOKE_ALARM_THRESHOLD    4000    /* 烟雾 ADC 报警阈值 (12bit ADC: 0~4095) */
#define TEMP_ALARM_THRESHOLD     10.0f   /* 温度报警阈值 (°C)，DHT11 量程 0~50 */
#define HUMI_ALARM_THRESHOLD     80.0f   /* 湿度报警阈值 (%RH)，DHT11 量程 20~90 */

/* ==================== W25Q64 存储配置 ==================== */
#define FLASH_EVENT_START_ADDR   0x000000    /* 事件存储起始扇区 */
#define FLASH_SECTOR_SIZE        4096        /* W25Q64 每扇区 4KB */
#define MAX_EVENT_COUNT          100         /* 最多存储 100 条事件 */
#define EVENT_SIZE               sizeof(BlackBoxEvent_t)

/* ==================== 全局状态变量 ==================== */
extern SystemState_t g_SystemState;

#endif /* __BSP_BLACKBOX_H */
