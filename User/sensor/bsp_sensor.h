#ifndef __BSP_SENSOR_H
#define __BSP_SENSOR_H

#include "stm32f4xx.h"
#include "core/bsp_blackbox.h"

/* ============ DHT11 接口 ============ */
void DHT11_Init(void);
uint8_t DHT11_ReadData(float *temp, float *humi);

/* ============ 烟雾传感器 (ADC1 + DMA) ============ */
void SmokeADC_DMA_Init(void);
uint16_t Smoke_GetValue(void);

/* ============ 统合接口 ============ */
void Sensor_InitAll(void);
void Sensor_ReadAll(void);

/* 判断是否触发报警阈值 */
void Check_Alarm(void);

/* 报警时刻填充事件结构体，供 main.c 调用 */
void Sensor_FillEvent(BlackBoxEvent_t *evt);

/* DMA 缓冲，存最新 ADC 采样值 */
extern volatile uint16_t g_adc_buf[];

#endif /* __BSP_SENSOR_H */
