#ifndef __BSP_OLED_H
#define __BSP_OLED_H

#include "stm32f4xx.h"
#include "core/bsp_blackbox.h"

/* ========== 硬件引脚: I2C1, PB6=SCL, PB7=SDA ========== */
#define OLED_I2C               I2C1
#define OLED_I2C_CLK           RCC_APB1Periph_I2C1

#define OLED_I2C_SCL_PIN       GPIO_Pin_6
#define OLED_I2C_SDA_PIN       GPIO_Pin_7
#define OLED_I2C_GPIO_PORT     GPIOB
#define OLED_I2C_GPIO_CLK      RCC_AHB1Periph_GPIOB

/* SSD1306 I2C 地址: 0x3D 左移 1 位 = 0x7A (部分白屏模块用 0x7A) */
#define OLED_ADDR              0x7A

/* 屏幕尺寸 */
#define OLED_WIDTH             128
#define OLED_HEIGHT            64
#define OLED_PAGES             8

void OLED_Init(void);
void OLED_Clear(void);
void OLED_ClearLine(uint8_t page);
void OLED_ShowString(uint8_t page, uint8_t col, const char *str);
void OLED_ShowFloat(uint8_t page, uint8_t col, float val, uint8_t decimals);

/* 三种状态显示 */
void OLED_ShowNormal(void);
void OLED_ShowAlarm(void);
void OLED_ShowReplay(void);
void OLED_ShowEvent(uint32_t index);

#endif /* __BSP_OLED_H */
