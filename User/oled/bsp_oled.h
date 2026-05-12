#ifndef __BSP_OLED_H
#define __BSP_OLED_H

#include "stm32f4xx.h"
#include "core/bsp_blackbox.h"

/* OLED 引脚定义 —— 请根据实际 I2C 硬件修改 */
#define OLED_I2C               I2C1
#define OLED_I2C_CLK           RCC_APB1Periph_I2C1

void OLED_Init(void);
void OLED_Clear(void);

/* 三种状态对应的显示函数 */
void OLED_ShowNormal(void);   /* 实时温湿度 + 烟雾浓度 */
void OLED_ShowAlarm(void);    /* 报警画面：DANGER! 闪烁 */
void OLED_ShowReplay(void);   /* 回放历史记录 */

/* 回放时显示指定索引的事件 */
void OLED_ShowEvent(uint32_t index);

#endif /* __BSP_OLED_H */
