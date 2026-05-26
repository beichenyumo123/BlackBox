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
#include "tim/bsp_delay.h"
#include "iwdg/bsp_iwdg.h"
#include "sensor/bsp_sensor.h"
#include "sensor/bsp_buzzer.h"
#include "w25q64/bsp_spi_flash.h"
#include "oled/bsp_oled.h"
#include "ec11/bsp_ec11.h"

/* ==================== 系统时间戳 ==================== */
volatile uint32_t g_sys_tick = 0;

void SysTick_Handler(void)
{
    g_sys_tick++;
}

/* ==================== 模块初始化 ==================== */
static void bsp_all_init(void)
{
    Delay_Init();               /* DWT 精确延时（DHT11 依赖） */
    LED_GPIO_Config();          /* RGB LED */
    Key_GPIO_Config();          /* 按键 */
    Buzzer_GPIO_Config();       /* 有源蜂鸣器 */
    Sensor_InitAll();           /* DHT11 + 烟雾 ADC/DMA */
    SPI_Flash_Init();           /* W25Q64 */
    OLED_Init();                /* OLED 屏 */
    EC11_Init();               /* EC11 旋钮编码器模式 + EXTI */

    /* 独立看门狗: 预分频 64, 重载 625 → 1s 超时, 喂狗周期需 < 1s */
    IWDG_Config(IWDG_Prescaler_64, 625);
}

/* ==================== 确定触发源 ==================== */
static uint8_t GetTriggerSource(void)
{
    if (g_current_smoke > SMOKE_ALARM_THRESHOLD) return 1; /* 烟雾 */
    if (g_current_temp  > TEMP_ALARM_THRESHOLD)  return 2; /* 温度 */
    if (g_current_humi  > HUMI_ALARM_THRESHOLD)  return 3; /* 湿度 */
    return 0;
}

/* ==================== 主函数 ==================== */
int main(void)
{
    SystemState_t prev_state;
    uint32_t oled_last_refresh = 0;     /* OLED 刷新节流 */
    SystemState_t oled_prev_state = STATE_NORMAL; /* 用于状态切换时立即刷屏 */

    bsp_all_init();

    /* 上电自检：RGB 依次亮一遍 */
    LED_RED;    delay_ms(200);
    LED_GREEN;  delay_ms(200);
    LED_BLUE;   delay_ms(200);
    LED_RGBOFF;

    while (1)
    {
        prev_state = g_SystemState;

        /* 无论什么状态，都要读传感器和检查阈值（报警态可自动恢复） */
        Sensor_ReadAll();
        Check_Alarm();

        /*
         * OLED 刷新策略:
         *   - 状态切换时立即刷新 (保证按键/报警响应即时)
         *   - 同态内每 200ms 刷新一次 (消除肉眼可见闪烁)
         */
        uint8_t do_refresh = 0;
        if (g_SystemState != oled_prev_state)
        {
            do_refresh = 1;
            oled_prev_state = g_SystemState;
            oled_last_refresh = g_sys_tick;
        }
        else if (g_sys_tick - oled_last_refresh >= 100)
        {
            do_refresh = 1;
            oled_last_refresh = g_sys_tick;
        }

        switch (g_SystemState)
        {
        /* ---------- 正常巡检 ---------- */
        case STATE_NORMAL:
            Buzzer_Off();
            LED_GREEN;
            if (do_refresh) OLED_ShowNormal();
            break;

        /* ---------- 报警态 ---------- */
        case STATE_ALARM:
            LED_RED;
            Buzzer_On();

            /* 只在刚进入报警态时写一次 Flash，避免重复写入 */
            if (prev_state != STATE_ALARM)
            {
                BlackBoxEvent_t evt;
                Sensor_FillEvent(&evt);
                evt.timestamp     = g_sys_tick;
                evt.trigger_src   = GetTriggerSource();
                evt.buzzer_status = 1;
                BlackBox_SaveEvent(&evt);
            }

            if (do_refresh) OLED_ShowAlarm();
            break;

        /* ---------- 回放态 ---------- */
        case STATE_REPLAY:
            Buzzer_Off();
            LED_BLUE;
            if (do_refresh) OLED_ShowReplay();
            break;

        default:
            break;
        }

        IWDG_Feed(); /* 喂狗 */
    }
}
