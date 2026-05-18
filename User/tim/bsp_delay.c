/**
  ******************************************************************************
  * @file    bsp_delay.c
  * @brief   基于 DWT (Data Watchpoint and Trace) 周期计数器的精确延时
  * @note    SystemCoreClock = 168MHz, 1us = 168 个时钟周期
  ******************************************************************************
  */

#include "bsp_delay.h"

/**
  * @brief  使能 DWT 周期计数器
  */
void Delay_Init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL   |= DWT_CTRL_CYCCNTENA_Msk;
}

/**
  * @brief  微秒级延时
  * @param  nus: 延时的微秒数
  */
void delay_us(uint32_t nus)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t ticks = nus * (SystemCoreClock / 1000000);
    while ((DWT->CYCCNT - start) < ticks);
}

/**
  * @brief  毫秒级延时
  * @param  nms: 延时的毫秒数
  */
void delay_ms(uint32_t nms)
{
    while (nms--)
    {
        delay_us(1000);
    }
}
