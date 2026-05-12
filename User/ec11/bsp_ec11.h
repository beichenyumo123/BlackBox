#ifndef __BSP_EC11_H
#define __BSP_EC11_H

#include "stm32f4xx.h"
#include "core/bsp_blackbox.h"

/*
 * EC11 旋钮配置说明：
 * - A/B 相引脚配置为 TIM 编码器模式 (Encoder Mode)，硬件自动计数
 * - 按键引脚配置为 EXTI 外部中断，按下切换状态或退出回放
 */

/* 引脚定义 —— 请根据实际硬件修改 */
#define EC11_TIM               TIM3
#define EC11_TIM_CLK           RCC_APB1Periph_TIM3

#define EC11_A_PIN             GPIO_Pin_6
#define EC11_B_PIN             GPIO_Pin_7
#define EC11_PORT              GPIOA
#define EC11_PORT_CLK          RCC_AHB1Periph_GPIOA

#define EC11_KEY_PIN           GPIO_Pin_0
#define EC11_KEY_PORT          GPIOE
#define EC11_KEY_PORT_CLK      RCC_AHB1Periph_GPIOE
#define EC11_KEY_EXTI_PORT     EXTI_PortSourceGPIOE
#define EC11_KEY_EXTI_PIN      EXTI_PinSource0
#define EC11_KEY_IRQn          EXTI0_IRQn
#define EC11_KEY_IRQHandler    EXTI0_IRQHandler

void EC11_Init(void);
int16_t EC11_GetCounter(void);
void EC11_ResetCounter(void);

/* 回放模式：更新当前显示的事件索引（由 EC11 中断服务调用） */
void EC11_UpdateReplayIndex(int16_t delta);

#endif /* __BSP_EC11_H */
