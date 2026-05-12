#ifndef __BSP_BUZZER_H
#define __BSP_BUZZER_H

#include "stm32f4xx.h"

/* 蜂鸣器引脚定义 —— 请根据实际硬件修改 */
#define BUZZER_PIN           GPIO_Pin_0
#define BUZZER_PORT          GPIOB
#define BUZZER_CLK           RCC_AHB1Periph_GPIOB

void Buzzer_GPIO_Config(void);
void Buzzer_On(void);
void Buzzer_Off(void);

#endif /* __BSP_BUZZER_H */
