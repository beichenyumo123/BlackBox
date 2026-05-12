#include "bsp_ec11.h"
#include "w25q64/bsp_spi_flash.h"
#include "oled/bsp_oled.h"

static uint32_t g_replay_index = 0; /* 回放模式事件索引 */

void EC11_Init(void)
{
    /* TODO:
     * 1. 配置 A/B 相 GPIO 为 AF 模式，复用功能为 TIM
     * 2. 配置 TIM 为编码器模式 (TIM_EncoderInterfaceConfig)
     * 3. 配置按键引脚为输入上拉，并使能 EXTI 下降沿中断
     * 4. 配置 NVIC 中断优先级
     */
}

int16_t EC11_GetCounter(void)
{
    return (int16_t)TIM_GetCounter(EC11_TIM);
}

void EC11_ResetCounter(void)
{
    TIM_SetCounter(EC11_TIM, 0);
}

void EC11_UpdateReplayIndex(int16_t delta)
{
    uint32_t max_cnt = BlackBox_GetEventCount();
    if (max_cnt == 0) return;

    if (delta > 0)
    {
        g_replay_index = (g_replay_index + 1) % max_cnt;
    }
    else if (delta < 0)
    {
        g_replay_index = (g_replay_index == 0) ? (max_cnt - 1) : (g_replay_index - 1);
    }

    OLED_ShowEvent(g_replay_index);
}

/* ============ 按键外部中断服务 ============ */

void EC11_KEY_IRQHandler(void)
{
    if (EXTI_GetITStatus(EC11_KEY_EXTI_PIN) != RESET)
    {
        EXTI_ClearITPendingBit(EC11_KEY_EXTI_PIN);

        if (g_SystemState == STATE_REPLAY)
        {
            /* 回放态按旋钮 → 退出回放 */
            g_SystemState = STATE_NORMAL;
        }
        else
        {
            /* 非回放态按旋钮 → 进入回放 */
            g_replay_index = 0;
            g_SystemState = STATE_REPLAY;
        }
    }
}
