# 阶段一：MVP 基础功能搭建

> 更新时间：2026-05-18

---

## 一、项目进度总览

### ✅ 已完成模块

| 模块 | 文件 | 完成度 | 说明 |
|------|------|--------|------|
| **全局契约** | `User/core/bsp_blackbox.h/.c` | 100% | 系统状态枚举、事件结构体、阈值宏、全局变量 |
| **精准延时** | `User/tim/bsp_delay.h/.c` | 100% | DWT 周期计数器，`delay_us()` / `delay_ms()` |
| **DHT11 温湿度** | `User/sensor/bsp_sensor.c` | 100% | 单总线协议：起始信号→应答→40bit 读取→校验→解析 |
| **烟雾 ADC+DMA** | `User/sensor/bsp_sensor.c` | 100% | ADC1 连续转换 + DMA2_Stream0 循环搬运 |
| **蜂鸣器** | `User/sensor/bsp_buzzer.h/.c` | 100% | 高电平触发有源蜂鸣器 |
| **OLED 显示** | `User/oled/bsp_oled.h/.c` | 100% | SSD1306 I2C 驱动 + 6x8 字库 + 三态界面 |
| **主状态机** | `User/main.c` | 100% | NORMAL→ALARM→REPLAY 三态调度 + 看门狗 |
| **LED 指示灯** | `User/led/bsp_led.h/.c` | 已有 | RGB LED，状态机用绿/红/蓝区分 |
| **看门狗** | `User/iwdg/bsp_iwdg.h/.c` | 已有 | IWDG 1s 超时，主循环喂狗 |

### 🔶 骨架已有，待实现

| 模块 | 文件 | 还差什么 |
|------|------|---------|
| **W25Q64 存储** | `User/w25q64/bsp_spi_flash.h/.c` | SPI 底层读写 + 扇区擦除 + `BlackBox_SaveEvent/ReadEvent` 环形存储 |
| **EC11 旋钮** | `User/ec11/bsp_ec11.h/.c` | TIM 编码器模式 + EXTI 按键中断 + 回放翻页 |

---

## 二、当前功能演示流程

```
上电 → RGB 自检 → 进入 STATE_NORMAL
                         │
                    [OLED 显示实时温湿度]
                    [绿灯常亮]
                         │
              用手握住 DHT11 升温(>35°C)
              或哈气加湿(>80%)
              或烟雾 ADC 超标(>2000)
                         │
                         ▼
                  STATE_ALARM
                    [蜂鸣器响]
                    [红灯常亮]
                    [OLED 显示 DANGER]
                    [事件写入 Flash(待B完成)]
                         │
              所有数值恢复正常
                         │
                         ▼
                  STATE_NORMAL (自动解除)
```

---

## 三、硬件接线表

### STM32F407 引脚分配

| 模块 | 模块引脚 | STM32 引脚 | 说明 |
|------|---------|-----------|------|
| **OLED (I2C)** | VCC | 3.3V | |
| | GND | GND | |
| | SCL | **PB6** | I2C1_SCL (硬件 I2C) |
| | SDA | **PB7** | I2C1_SDA (硬件 I2C) |
| **DHT11** | 3v3 | 3.3V | |
| | GND | GND | |
| | I/O | **PG9** | 单总线数据 |
| | NC | 不接 | |
| **有源蜂鸣器** | 3v3 | 3.3V | |
| | GND | GND | |
| | SIG | **PB8** | 高电平触发 (SIG=3.3V 响) |
| | NC | 不接 | |
| **烟雾传感器** | VCC | 5V / 3.3V | 按传感器规格 |
| | GND | GND | |
| | AO | **PA1** | ADC1_CH1 模拟输入 |
| **RGB LED** | R / G / B | PF6 / PF7 / PF8 | 板载 LED (已有) |
| **按键** | KEY1 / KEY2 | PA0 / PC13 | 板载按键 (已有) |

### 接线图速查

```
OLED (4pin)              DHT11 (4pin)             蜂鸣器 (4pin)
┌──────┐                ┌──────┐                ┌──────┐
│ VCC  │── 3.3V         │ 3v3  │── 3.3V         │ 3v3  │── 3.3V
│ GND  │── GND          │ GND  │── GND          │ GND  │── GND
│ SCL  │── PB6          │ I/O  │── PG9          │ SIG  │── PB8
│ SDA  │── PB7          │ NC   │── 不接         │ NC   │── 不接
└──────┘                └──────┘                └──────┘
```

---

## 四、文件结构

```
User/
├── main.c                        ← 主状态机
├── stm32f4xx_conf.h              ← 标准库配置
├── stm32f4xx_it.h/.c             ← 中断服务函数
│
├── core/                         ← 全局数据契约
│   ├── bsp_blackbox.h            ← SystemState_t + BlackBoxEvent_t + 阈值
│   └── bsp_blackbox.c            ← g_SystemState 定义
│
├── sensor/                       ← 成员 A：安防感知与警报
│   ├── bsp_sensor.h/.c           ← DHT11 + 烟雾 ADC/DMA + Check_Alarm
│   └── bsp_buzzer.h/.c           ← 蜂鸣器
│
├── w25q64/                       ← 成员 B：数据存储（待实现）
│   └── bsp_spi_flash.h/.c        ← SPI Flash 环形存储
│
├── oled/                         ← OLED 显示
│   └── bsp_oled.h/.c             ← SSD1306 I2C 驱动 + 三态界面
│
├── ec11/                         ← 成员 C：旋钮交互（待实现）
│   └── bsp_ec11.h/.c             ← 编码器模式 + EXTI
│
├── led/                          ← RGB LED (已有)
├── key/                          ← 按键 (已有)
├── tim/                          ← 基本定时器 + 精准延时
│   ├── bsp_basic_tim.h/.c
│   └── bsp_delay.h/.c            ← DWT 微秒延时
├── iwdg/                         ← 独立看门狗 (已有)
└── usart/                        ← 串口 DMA (已有)
```

---

## 五、阈值配置

在 `User/core/bsp_blackbox.h` 中修改：

```c
#define SMOKE_ALARM_THRESHOLD    2000    /* 烟雾 ADC (0~4095) */
#define TEMP_ALARM_THRESHOLD     35.0f   /* 温度 °C */
#define HUMI_ALARM_THRESHOLD     80.0f   /* 湿度 %RH */
```

---

## 六、下一步计划 (阶段二)

1. **成员 B** 实现 `bsp_spi_flash.c`：W25Q64 SPI 通信 + 环形事件存储
2. **成员 C** 实现 `bsp_ec11.c`：旋钮编码器模式 + 回放翻页
3. **联调**：A 触发警报 → B 写入 Flash → C 回放读出 → 完整闭环
