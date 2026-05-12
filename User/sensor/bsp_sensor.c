#include "bsp_sensor.h"

/* ============ 全局变量 ============ */
volatile uint16_t g_adc_buf[1];         /* ADC1 DMA 搬运目标 */
static float g_current_temp = 0.0f;     /* 当前温度 */
static float g_current_humi = 0.0f;     /* 当前湿度 */
static uint16_t g_current_smoke = 0;    /* 当前烟雾 ADC */

/* ============ DHT11 ============ */

void DHT11_Init(void)
{
    /* TODO: 配置单总线 GPIO，使用已有 bsp_basic_tim 做微秒延时 */
}

uint8_t DHT11_ReadData(float *temp, float *humi)
{
    /* TODO: 单总线时序读取 40bit 数据，校验后解析温湿度 */
    return 0; /* 返回 0 表示成功 */
}

/* ============ 烟雾 ADC + DMA ============ */

void SmokeADC_DMA_Init(void)
{
    /* TODO:
     * 1. 配置 ADC1 对应 GPIO (PA0 或具体引脚，按原理图确定)
     * 2. 配置 ADC1 为连续转换模式
     * 3. 配置 DMA2_Stream0 为 ADC1 专用通道，循环模式
     * 4. 使能 ADC1 DMA 请求
     */
}

uint16_t Smoke_GetValue(void)
{
    return g_adc_buf[0];
}

/* ============ 统合接口 ============ */

void Sensor_InitAll(void)
{
    DHT11_Init();
    SmokeADC_DMA_Init();
}

void Sensor_ReadAll(void)
{
    DHT11_ReadData(&g_current_temp, &g_current_humi);
    g_current_smoke = Smoke_GetValue();
}

void Check_Alarm(void)
{
    if (g_current_smoke > SMOKE_ALARM_THRESHOLD || g_current_temp > TEMP_ALARM_THRESHOLD)
    {
        g_SystemState = STATE_ALARM;
    }
}

void Sensor_FillEvent(BlackBoxEvent_t *evt)
{
    evt->temp      = g_current_temp;
    evt->humi      = g_current_humi;
    evt->smoke_val = g_current_smoke;
}
