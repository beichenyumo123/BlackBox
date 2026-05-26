#ifndef __BSP_SENSOR_H
#define __BSP_SENSOR_H

#include "stm32f4xx.h"
#include "core/bsp_blackbox.h"

/* ============ DHT11 引脚定义（请根据实际接线修改） ============ */
#define DHT11_PORT              GPIOG
#define DHT11_PIN               GPIO_Pin_9
#define DHT11_CLK               RCC_AHB1Periph_GPIOG

/* ============ 烟雾传感器 ADC 引脚定义 ============ */
#define SMOKE_ADC               ADC1
#define SMOKE_ADC_CLK           RCC_APB2Periph_ADC1
#define SMOKE_ADC_CHANNEL       ADC_Channel_1
#define SMOKE_ADC_GPIO_PORT     GPIOA
#define SMOKE_ADC_GPIO_PIN      GPIO_Pin_1
#define SMOKE_ADC_GPIO_CLK      RCC_AHB1Periph_GPIOA

/* ============ ADC1 通道序号（对应 DMA 配置） ============ */
#define SMOKE_ADC_SAMPLE_NUM    1

/* ============ DHT11 接口 ============ */
void    DHT11_Init(void);
uint8_t DHT11_ReadData(float *temp, float *humi);

/* ============ 烟雾传感器 (ADC1 + DMA) ============ */
void     SmokeADC_DMA_Init(void);
uint16_t Smoke_GetValue(void);

/* ============ 统合接口 ============ */
void Sensor_InitAll(void);
void Sensor_ReadAll(void);
void Check_Alarm(void);
void Sensor_FillEvent(BlackBoxEvent_t *evt);

/* ============ 当前传感器数据（extern 供外部读取） ============ */
extern volatile uint16_t g_adc_buf[];
extern float g_current_temp;
extern float g_current_humi;
extern uint16_t g_current_smoke;
extern uint8_t  g_dht11_err;   /* DHT11 最近一次错误码: 0=OK, 1=无应答, 2=应答异常, 3=校验错 */

#endif /* __BSP_SENSOR_H */
