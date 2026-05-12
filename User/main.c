/**
  ******************************************************************************
  * @file    main.c
  * @brief   黑匣子事件回放器 - 主程序（状态机调度）
  * @note    main.c 只做两件事:
  *          1. 开头调用各模块 Init
  *          2. while(1) 里跑状态机
  ******************************************************************************
  */

#include "stm32f4xx.h"
#include "core/bsp_blackbox.h"
#include "led/bsp_led.h"
#include "key/bsp_key.h"
#include "tim/bsp_basic_tim.h"
#include "iwdg/bsp_iwdg.h"
#include "sensor/bsp_sensor.h"
#include "sensor/bsp_buzzer.h"
#include "w25q64/bsp_spi_flash.h"
#include "oled/bsp_oled.h"
#include "ec11/bsp_ec11.h"

/* ==================== 模块初始化 ==================== */
static void bsp_all_init(void)
{
    LED_GPIO_Config();          /* RGB LED */
    Key_GPIO_Config();          /* 按键（保留原有） */
    Buzzer_GPIO_Config();       /* 有源蜂鸣器 */
    Sensor_InitAll();           /* DHT11 + 烟雾 ADC/DMA */
    SPI_Flash_Init();           /* W25Q64 */
    OLED_Init();                /* OLED 屏 */
    EC11_Init();               /* EC11 旋钮编码器模式 + 外部中断 */
    IWDG_Config();             /* 独立看门狗 */
}

/* ==================== 系统时间戳 ==================== */
static volatile uint32_t g_sys_tick = 0;

void SysTick_Handler(void)
{
    g_sys_tick++;
}

/* ==================== 主函数 ==================== */
int main(void)
{
    bsp_all_init();

    while (1)
    {
        switch (g_SystemState)
        {
        case STATE_NORMAL:
            /* 正常巡检：读传感器 -> 刷新 OLED -> 检查阈值 */
            Sensor_ReadAll();
            Check_Alarm();
            OLED_ShowNormal();
            break;

        case STATE_ALARM:
            /* 报警态：蜂鸣器响 -> 记录事件到 Flash -> OLED 报警画面 */
            Buzzer_On();
            {
                BlackBoxEvent_t evt;
                Sensor_FillEvent(&evt);
                evt.timestamp    = g_sys_tick;
                evt.trigger_src  = 1;
                evt.buzzer_status = 1;
                BlackBox_SaveEvent(&evt);
            }
            OLED_ShowAlarm();
            break;

        case STATE_REPLAY:
            /* 回放态：EC11 翻页 -> 读 Flash -> OLED 显示历史记录 */
            Buzzer_Off();
            OLED_ShowReplay();
            break;

        default:
            break;
        }

        IWDG_Feed(); /* 喂狗 */
    }
}
