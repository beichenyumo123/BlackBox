#ifndef __BSP_DELAY_H
#define __BSP_DELAY_H

#include "stm32f4xx.h"

void Delay_Init(void);
void delay_us(uint32_t nus);
void delay_ms(uint32_t nms);

#endif /* __BSP_DELAY_H */
