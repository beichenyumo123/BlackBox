/**
  ******************************************************************************
  * @file    bsp_sensor.c
  * @brief   DHT11 温湿度 + 烟雾 ADC/DMA + 阈值报警
  * @note    核心考点: DHT11 单总线微秒时序 + ADC1 连续转换挂 DMA
  ******************************************************************************
  */

#include "sensor/bsp_sensor.h"
#include "tim/bsp_delay.h"

/* ==================== 全局变量 ==================== */
volatile uint16_t g_adc_buf[SMOKE_ADC_SAMPLE_NUM]; /* ADC1 DMA 循环搬运目标 */
float    g_current_temp  = 0.0f;
float    g_current_humi  = 0.0f;
uint16_t g_current_smoke = 0;
uint8_t  g_dht11_err     = 0;   /* DHT11 最近一次错误码 (供调试) */

/* ==================== 快速 GPIO 操作宏 ==================== */
#define DHT11_HIGH()   (DHT11_PORT->BSRRL = DHT11_PIN)
#define DHT11_LOW()    (DHT11_PORT->BSRRH = DHT11_PIN)
#define DHT11_READ()   ((DHT11_PORT->IDR  & DHT11_PIN) != 0)

/* ==================== DHT11 方向切换 ==================== */
static void DHT11_SetOutput(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin   = DHT11_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_PORT, &GPIO_InitStructure);
}

static void DHT11_SetInput(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin   = DHT11_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN;
    GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;
    GPIO_Init(DHT11_PORT, &GPIO_InitStructure);
}

/* ==================== DHT11 超时等待辅助函数（基于 DWT） ==================== */

/* 等待引脚变低，超时返回 1 */
static uint8_t DHT11_WaitLow_us(uint32_t timeout_us)
{
    uint32_t start  = DWT->CYCCNT;
    uint32_t ticks  = timeout_us * (SystemCoreClock / 1000000);
    while (DHT11_READ())
    {
        if ((DWT->CYCCNT - start) >= ticks) return 1;
    }
    return 0;
}

/* 等待引脚变高，超时返回 1 */
static uint8_t DHT11_WaitHigh_us(uint32_t timeout_us)
{
    uint32_t start  = DWT->CYCCNT;
    uint32_t ticks  = timeout_us * (SystemCoreClock / 1000000);
    while (!DHT11_READ())
    {
        if ((DWT->CYCCNT - start) >= ticks) return 1;
    }
    return 0;
}

/* ==================== DHT11 初始化 ==================== */
void DHT11_Init(void)
{
    RCC_AHB1PeriphClockCmd(DHT11_CLK, ENABLE);
    DHT11_SetOutput();
    DHT11_HIGH(); /* 总线空闲高电平 */
    delay_ms(1500); /* DHT11 上电后需稳定 1s 以上 */
}

/* ==================== DHT11 单总线读数据 ==================== */

/**
  * @brief  从 DHT11 读取温湿度
  * @retval 0=成功, 1=无应答, 2=应答异常, 3=校验错误
  */
uint8_t DHT11_ReadData(float *temp, float *humi)
{
    uint8_t buf[5] = {0};

    __disable_irq(); /* 关全局中断，保证时序不被破坏 */

    /* --- 1. 主机发送起始信号: 拉低 18ms, 拉高 30us --- */
    DHT11_LOW();
    delay_ms(18);
    DHT11_HIGH();
    delay_us(30);

    /* --- 2. 切换为输入，等待 DHT11 响应 --- */
    DHT11_SetInput();

    /* DHT11 应答: 拉低 80us, 再拉高 80us */
    if (DHT11_WaitLow_us(200))  { g_dht11_err = 1; __enable_irq(); return 1; }
    if (DHT11_WaitHigh_us(200)) { g_dht11_err = 1; __enable_irq(); return 1; }
    if (DHT11_WaitLow_us(200))  { g_dht11_err = 1; __enable_irq(); return 1; }

    /* --- 3. 读取 40bit 数据 (5 字节) --- */
		uint8_t i = 0,j;
    for (; i < 5; i++)
    {
        for (j = 0; j < 8; j++)
        {
            /* 每 bit 开始: DHT11 拉低 50us */
            if (DHT11_WaitHigh_us(200)) { g_dht11_err = 2; __enable_irq(); return 2; }

            /* 延时 30us 后采样 (介于 26us 和 70us 之间) */
            delay_us(30);

            buf[i] <<= 1;
            if (DHT11_READ())
            {
                buf[i] |= 0x01;
                /* 若为 '1'，需要等它变低，进入下一 bit */
                if (DHT11_WaitLow_us(200)) { g_dht11_err = 2; __enable_irq(); return 2; }
            }
        }
    }

    __enable_irq();

    /* --- 4. 校验和 --- */
    if (buf[4] != (uint8_t)(buf[0] + buf[1] + buf[2] + buf[3]))
    {
        g_dht11_err = 3;
        return 3;
    }

    /* --- 5. DHT11 数据格式:
     *   buf[0] = 湿度整数, buf[1] = 湿度小数(固定为 0)
     *   buf[2] = 温度整数, buf[3] = 温度小数(固定为 0)
     *   buf[4] = 校验和
     */
    *humi = (float)buf[0] + (float)buf[1] * 0.1f;
    *temp = (float)buf[2] + (float)buf[3] * 0.1f;

    g_dht11_err = 0;
    return 0;
}

/* ==================== 烟雾 ADC + DMA ==================== */

void SmokeADC_DMA_Init(void)
{
    GPIO_InitTypeDef   GPIO_InitStructure;
    ADC_InitTypeDef    ADC_InitStructure;
    ADC_CommonInitTypeDef ADC_CommonInitStructure;
    DMA_InitTypeDef    DMA_InitStructure;

    /* --- 时钟使能 --- */
    RCC_AHB1PeriphClockCmd(SMOKE_ADC_GPIO_CLK, ENABLE);
    RCC_APB2PeriphClockCmd(SMOKE_ADC_CLK, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA2, ENABLE);

    /* --- GPIO: 模拟输入 --- */
    GPIO_InitStructure.GPIO_Pin   = SMOKE_ADC_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AN;
    GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;
    GPIO_Init(SMOKE_ADC_GPIO_PORT, &GPIO_InitStructure);

    /* --- DMA2 Stream0 Channel0: ADC1 专用通道, 循环模式 --- */
    DMA_InitStructure.DMA_Channel           = DMA_Channel_0;
    DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&(SMOKE_ADC->DR);
    DMA_InitStructure.DMA_Memory0BaseAddr    = (uint32_t)g_adc_buf;
    DMA_InitStructure.DMA_DIR                = DMA_DIR_PeripheralToMemory;
    DMA_InitStructure.DMA_BufferSize         = SMOKE_ADC_SAMPLE_NUM;
    DMA_InitStructure.DMA_PeripheralInc      = DMA_PeripheralInc_Disable;
    DMA_InitStructure.DMA_MemoryInc          = DMA_MemoryInc_Enable;
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;
    DMA_InitStructure.DMA_MemoryDataSize     = DMA_MemoryDataSize_HalfWord;
    DMA_InitStructure.DMA_Mode               = DMA_Mode_Circular;
    DMA_InitStructure.DMA_Priority           = DMA_Priority_High;
    DMA_InitStructure.DMA_FIFOMode           = DMA_FIFOMode_Disable;
    DMA_Init(DMA2_Stream0, &DMA_InitStructure);

    DMA_Cmd(DMA2_Stream0, ENABLE);

    /* --- ADC 通用配置: 独立模式, 4 分频 --- */
    ADC_CommonInitStructure.ADC_Mode               = ADC_Mode_Independent;
    ADC_CommonInitStructure.ADC_Prescaler          = ADC_Prescaler_Div4;
    ADC_CommonInitStructure.ADC_DMAAccessMode      = ADC_DMAAccessMode_Disabled;
    ADC_CommonInitStructure.ADC_TwoSamplingDelay   = ADC_TwoSamplingDelay_5Cycles;
    ADC_CommonInit(&ADC_CommonInitStructure);

    /* --- ADC1 独立配置: 连续转换, 软件触发 --- */
    ADC_InitStructure.ADC_Resolution           = ADC_Resolution_12b;
    ADC_InitStructure.ADC_ScanConvMode         = DISABLE;
    ADC_InitStructure.ADC_ContinuousConvMode   = ENABLE;
    ADC_InitStructure.ADC_ExternalTrigConvEdge = ADC_ExternalTrigConvEdge_None;
    ADC_InitStructure.ADC_DataAlign            = ADC_DataAlign_Right;
    ADC_InitStructure.ADC_NbrOfConversion      = 1;
    ADC_Init(SMOKE_ADC, &ADC_InitStructure);

    /* 配置采样通道与采样时间 */
    ADC_RegularChannelConfig(SMOKE_ADC, SMOKE_ADC_CHANNEL, 1, ADC_SampleTime_480Cycles);

    /* 使能 DMA 请求 (连续转换必须) */
    ADC_DMACmd(SMOKE_ADC, ENABLE);

    /* 使能 ADC */
    ADC_Cmd(SMOKE_ADC, ENABLE);

    /* 软件触发首次转换 (连续模式下只需触发一次) */
    ADC_SoftwareStartConv(SMOKE_ADC);
}

uint16_t Smoke_GetValue(void)
{
    return g_adc_buf[0];
}

/* ==================== 统合接口 ==================== */

void Sensor_InitAll(void)
{
    Delay_Init();
    DHT11_Init();
    SmokeADC_DMA_Init();
}

void Sensor_ReadAll(void)
{
    /* DHT11 最高采样率 1Hz，两次读取之间至少间隔 1 秒 */
    static uint32_t last_cyccnt = 0;
    uint32_t now = DWT->CYCCNT;
    uint32_t interval = (now - last_cyccnt) / (SystemCoreClock / 1000000);

    if (last_cyccnt == 0 || interval >= 1000000)
    {
        last_cyccnt = now;
        DHT11_ReadData(&g_current_temp, &g_current_humi);
        /* 读取失败时 g_current_temp/humi 保持原值（不被修改） */
    }
    g_current_smoke = Smoke_GetValue();
}

/**
  * @brief  判断是否触发报警阈值
  *         任一超标 → 报警；全部恢复 → 自动解除
  */
void Check_Alarm(void)
{
    if (g_current_temp  > TEMP_ALARM_THRESHOLD ||
        g_current_humi  > HUMI_ALARM_THRESHOLD  ||
        g_current_smoke > SMOKE_ALARM_THRESHOLD)
    {
        g_SystemState = STATE_ALARM;
    }
    else if (g_SystemState == STATE_ALARM)
    {
        g_SystemState = STATE_NORMAL; /* 自动解除报警 */
    }
}

/**
  * @brief  报警时填充事件结构体，供 main.c 写入 Flash
  */
void Sensor_FillEvent(BlackBoxEvent_t *evt)
{
    evt->temp      = g_current_temp;
    evt->humi      = g_current_humi;
    evt->smoke_val = g_current_smoke;
}
