#include "bsp_oled.h"
#include "w25q64/bsp_spi_flash.h"

/* 回放模式当前显示的事件索引 */
static uint32_t g_replay_index = 0;

void OLED_Init(void)
{
    /* TODO: I2C 初始化 + OLED 初始化序列 */
}

void OLED_Clear(void)
{
    /* TODO: 清屏 */
}

void OLED_ShowNormal(void)
{
    /* TODO: 显示大字体的温度、湿度、烟雾浓度进度条 */
}

void OLED_ShowAlarm(void)
{
    /* TODO: 全屏闪烁 "DANGER! 正在记录..." */
}

void OLED_ShowReplay(void)
{
    /* TODO:
     * 1. 从 SPI Flash 读取 g_replay_index 对应事件
     * 2. 排版显示时间戳、温度、湿度、烟雾值
     * 3. 提示 "旋转翻页 / 按下退出"
     */
    BlackBoxEvent_t evt;
    if (BlackBox_ReadEvent(g_replay_index, &evt) == 0)
    {
        /* 显示 evt 各项数据 */
    }
}

void OLED_ShowEvent(uint32_t index)
{
    g_replay_index = index;
    OLED_ShowReplay();
}
