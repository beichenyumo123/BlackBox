/**
  ******************************************************************************
  * @file    bsp_oled.c
  * @brief   SSD1306 OLED 驱动 (128x64, 软件模拟 I2C, 无需外部上拉电阻)
  *          引脚: PB6=SCL, PB7=SDA
  ******************************************************************************
  */

#include "bsp_oled.h"
#include "w25q64/bsp_spi_flash.h"
#include "sensor/bsp_sensor.h"

static uint32_t g_replay_index = 0;

/* ==================== 软件 I2C 底层 ==================== */

#define SCL_PORT  OLED_I2C_GPIO_PORT
#define SCL_PIN   OLED_I2C_SCL_PIN
#define SDA_PORT  OLED_I2C_GPIO_PORT
#define SDA_PIN   OLED_I2C_SDA_PIN

#define SCL_H()   GPIO_SetBits(SCL_PORT, SCL_PIN)
#define SCL_L()   GPIO_ResetBits(SCL_PORT, SCL_PIN)
#define SDA_H()   GPIO_SetBits(SDA_PORT, SDA_PIN)
#define SDA_L()   GPIO_ResetBits(SDA_PORT, SDA_PIN)

/* 168MHz 下约 ~50 周期 ≈ 0.3us, 整个 I2C 时钟约 100kHz 左右, SSD1306 兼容 */
static void IIC_Delay(void)
{
    volatile uint8_t i = 80;
    while (i--);
}

static void IIC_Start(void)
{
    SDA_H(); SCL_H(); IIC_Delay();
    SDA_L(); IIC_Delay();
    SCL_L();
}

static void IIC_Stop(void)
{
    SDA_L(); SCL_H(); IIC_Delay();
    SDA_H(); IIC_Delay();
}

static void IIC_SendByte(uint8_t dat)
{
    uint8_t i;
    for (i = 0; i < 8; i++)
    {
        if (dat & 0x80) SDA_H(); else SDA_L();
        dat <<= 1;
        IIC_Delay();
        SCL_H(); IIC_Delay();
        SCL_L();
    }
    /* 跳过 ACK 时钟: SSD1306 手册允许 master 不检测 ACK */
}

static void OLED_WriteCmd(uint8_t cmd)
{
    IIC_Start();
    IIC_SendByte(OLED_ADDR);
    IIC_SendByte(0x00);
    IIC_SendByte(cmd);
    IIC_Stop();
}

static void OLED_WriteData(const uint8_t *buf, uint16_t len)
{
    uint16_t i;
    IIC_Start();
    IIC_SendByte(OLED_ADDR);
    IIC_SendByte(0x40);
    for (i = 0; i < len; i++)
        IIC_SendByte(buf[i]);
    IIC_Stop();
}

/* ==================== SSD1306 初始化 ==================== */

void OLED_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_AHB1PeriphClockCmd(OLED_I2C_GPIO_CLK, ENABLE);

    /* PB6(SCL) / PB7(SDA) 配置为推挽输出 */
    GPIO_InitStructure.GPIO_Pin   = SCL_PIN | SDA_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(SCL_PORT, &GPIO_InitStructure);

    SCL_H();
    SDA_H();

    OLED_WriteCmd(0xAE);
    OLED_WriteCmd(0xD5); OLED_WriteCmd(0x80);
    OLED_WriteCmd(0xA8); OLED_WriteCmd(0x3F);
    OLED_WriteCmd(0xD3); OLED_WriteCmd(0x00);
    OLED_WriteCmd(0x40);
    OLED_WriteCmd(0x8D); OLED_WriteCmd(0x14);
    OLED_WriteCmd(0x20); OLED_WriteCmd(0x00);
    OLED_WriteCmd(0xA1);
    OLED_WriteCmd(0xC8);
    OLED_WriteCmd(0xDA); OLED_WriteCmd(0x12);
    OLED_WriteCmd(0x81); OLED_WriteCmd(0xCF);
    OLED_WriteCmd(0xD9); OLED_WriteCmd(0xF1);
    OLED_WriteCmd(0xDB); OLED_WriteCmd(0x40);
    OLED_WriteCmd(0xA4);
    OLED_WriteCmd(0xA6);
    OLED_WriteCmd(0xAF);

    OLED_Clear();
}

/* ==================== 基础绘图 ==================== */

void OLED_Clear(void)
{
    uint8_t page;
    static const uint8_t zero16[16] = {0};
    for (page = 0; page < OLED_PAGES; page++)
    {
        OLED_WriteCmd(0xB0 | page);
        OLED_WriteCmd(0x00);
        OLED_WriteCmd(0x10);
        uint8_t i;
        for (i = 0; i < 8; i++)
            OLED_WriteData(zero16, 16);
    }
}

static void OLED_SetCursor(uint8_t page, uint8_t col)
{
    OLED_WriteCmd(0xB0 | (page & 0x07));
    OLED_WriteCmd(0x00 | (col & 0x0F));
    OLED_WriteCmd(0x10 | ((col >> 4) & 0x0F));
}

void OLED_ClearLine(uint8_t page)
{
    static const uint8_t zero16[16] = {0};
    uint8_t i;
    OLED_SetCursor(page, 0);
    for (i = 0; i < 8; i++)
        OLED_WriteData(zero16, 16);
}

/* ==================== 6x8 ASCII 字库 (0x20~0x7E) ==================== */

/*
 * 每个字符 6 列 × 8 行，共 6 字节，按列存储(左→右)
 * 最后一列固定为 0x00 作为字符间距
 */
static const uint8_t Font6x8[95][6] = {
    {0x00,0x00,0x00,0x00,0x00,0x00}, /* ' ' 0x20 */
    {0x00,0x00,0x5F,0x00,0x00,0x00}, /* '!' */
    {0x00,0x07,0x00,0x07,0x00,0x00}, /* '"' */
    {0x14,0x7F,0x14,0x7F,0x14,0x00}, /* '#' */
    {0x24,0x2A,0x7F,0x2A,0x12,0x00}, /* '$' */
    {0x23,0x13,0x08,0x64,0x62,0x00}, /* '%' */
    {0x36,0x49,0x55,0x22,0x50,0x00}, /* '&' */
    {0x00,0x05,0x03,0x00,0x00,0x00}, /* ''' */
    {0x00,0x1C,0x22,0x41,0x00,0x00}, /* '(' */
    {0x00,0x41,0x22,0x1C,0x00,0x00}, /* ')' */
    {0x08,0x2A,0x1C,0x2A,0x08,0x00}, /* '*' */
    {0x08,0x08,0x3E,0x08,0x08,0x00}, /* '+' */
    {0x00,0x50,0x30,0x00,0x00,0x00}, /* ',' */
    {0x08,0x08,0x08,0x08,0x08,0x00}, /* '-' */
    {0x00,0x60,0x60,0x00,0x00,0x00}, /* '.' */
    {0x20,0x10,0x08,0x04,0x02,0x00}, /* '/' */

    {0x3E,0x51,0x49,0x45,0x3E,0x00}, /* '0' 0x30 */
    {0x00,0x42,0x7F,0x40,0x00,0x00}, /* '1' */
    {0x42,0x61,0x51,0x49,0x46,0x00}, /* '2' */
    {0x21,0x41,0x45,0x4B,0x31,0x00}, /* '3' */
    {0x18,0x14,0x12,0x7F,0x10,0x00}, /* '4' */
    {0x27,0x45,0x45,0x45,0x39,0x00}, /* '5' */
    {0x3C,0x4A,0x49,0x49,0x30,0x00}, /* '6' */
    {0x01,0x71,0x09,0x05,0x03,0x00}, /* '7' */
    {0x36,0x49,0x49,0x49,0x36,0x00}, /* '8' */
    {0x06,0x49,0x49,0x29,0x1E,0x00}, /* '9' */
    {0x00,0x36,0x36,0x00,0x00,0x00}, /* ':' 0x3A */
    {0x00,0x56,0x36,0x00,0x00,0x00}, /* ';' */
    {0x00,0x08,0x14,0x22,0x41,0x00}, /* '<' */
    {0x14,0x14,0x14,0x14,0x14,0x00}, /* '=' */
    {0x41,0x22,0x14,0x08,0x00,0x00}, /* '>' */
    {0x02,0x01,0x51,0x09,0x06,0x00}, /* '?' */
    {0x32,0x49,0x79,0x41,0x3E,0x00}, /* '@' */

    {0x7E,0x11,0x11,0x11,0x7E,0x00}, /* 'A' 0x41 */
    {0x7F,0x49,0x49,0x49,0x36,0x00}, /* 'B' */
    {0x3E,0x41,0x41,0x41,0x22,0x00}, /* 'C' */
    {0x7F,0x41,0x41,0x22,0x1C,0x00}, /* 'D' */
    {0x7F,0x49,0x49,0x49,0x41,0x00}, /* 'E' */
    {0x7F,0x09,0x09,0x01,0x01,0x00}, /* 'F' */
    {0x3E,0x41,0x41,0x51,0x32,0x00}, /* 'G' */
    {0x7F,0x08,0x08,0x08,0x7F,0x00}, /* 'H' */
    {0x00,0x41,0x7F,0x41,0x00,0x00}, /* 'I' */
    {0x20,0x40,0x41,0x3F,0x01,0x00}, /* 'J' */
    {0x7F,0x08,0x14,0x22,0x41,0x00}, /* 'K' */
    {0x7F,0x40,0x40,0x40,0x40,0x00}, /* 'L' */
    {0x7F,0x02,0x04,0x02,0x7F,0x00}, /* 'M' */
    {0x7F,0x04,0x08,0x10,0x7F,0x00}, /* 'N' */
    {0x3E,0x41,0x41,0x41,0x3E,0x00}, /* 'O' */
    {0x7F,0x09,0x09,0x09,0x06,0x00}, /* 'P' */
    {0x3E,0x41,0x51,0x21,0x5E,0x00}, /* 'Q' */
    {0x7F,0x09,0x19,0x29,0x46,0x00}, /* 'R' */
    {0x46,0x49,0x49,0x49,0x31,0x00}, /* 'S' */
    {0x01,0x01,0x7F,0x01,0x01,0x00}, /* 'T' */
    {0x3F,0x40,0x40,0x40,0x3F,0x00}, /* 'U' */
    {0x1F,0x20,0x40,0x20,0x1F,0x00}, /* 'V' */
    {0x7F,0x20,0x18,0x20,0x7F,0x00}, /* 'W' */
    {0x63,0x14,0x08,0x14,0x63,0x00}, /* 'X' */
    {0x03,0x04,0x78,0x04,0x03,0x00}, /* 'Y' */
    {0x61,0x51,0x49,0x45,0x43,0x00}, /* 'Z' 0x5A */
    {0x00,0x00,0x7F,0x41,0x41,0x00}, /* '[' */
    {0x02,0x04,0x08,0x10,0x20,0x00}, /* '\' */
    {0x41,0x41,0x7F,0x00,0x00,0x00}, /* ']' */
    {0x04,0x02,0x01,0x02,0x04,0x00}, /* '^' */
    {0x40,0x40,0x40,0x40,0x40,0x00}, /* '_' */

    {0x00,0x01,0x02,0x04,0x00,0x00}, /* '`' 0x60 */
    {0x20,0x54,0x54,0x54,0x78,0x00}, /* 'a' */
    {0x7F,0x48,0x44,0x44,0x38,0x00}, /* 'b' */
    {0x38,0x44,0x44,0x44,0x20,0x00}, /* 'c' */
    {0x38,0x44,0x44,0x48,0x7F,0x00}, /* 'd' */
    {0x38,0x54,0x54,0x54,0x18,0x00}, /* 'e' */
    {0x08,0x7E,0x09,0x01,0x02,0x00}, /* 'f' */
    {0x08,0x14,0x54,0x54,0x3C,0x00}, /* 'g' */
    {0x7F,0x08,0x04,0x04,0x78,0x00}, /* 'h' */
    {0x00,0x44,0x7D,0x40,0x00,0x00}, /* 'i' */
    {0x20,0x40,0x44,0x3D,0x00,0x00}, /* 'j' */
    {0x00,0x7F,0x10,0x28,0x44,0x00}, /* 'k' */
    {0x00,0x41,0x7F,0x40,0x00,0x00}, /* 'l' */
    {0x7C,0x04,0x18,0x04,0x78,0x00}, /* 'm' */
    {0x7C,0x08,0x04,0x04,0x78,0x00}, /* 'n' */
    {0x38,0x44,0x44,0x44,0x38,0x00}, /* 'o' */
    {0x7C,0x14,0x14,0x14,0x08,0x00}, /* 'p' */
    {0x08,0x14,0x14,0x18,0x7C,0x00}, /* 'q' */
    {0x7C,0x08,0x04,0x04,0x08,0x00}, /* 'r' */
    {0x48,0x54,0x54,0x54,0x20,0x00}, /* 's' */
    {0x04,0x3F,0x44,0x40,0x20,0x00}, /* 't' */
    {0x3C,0x40,0x40,0x20,0x7C,0x00}, /* 'u' */
    {0x1C,0x20,0x40,0x20,0x1C,0x00}, /* 'v' */
    {0x3C,0x40,0x30,0x40,0x3C,0x00}, /* 'w' */
    {0x44,0x28,0x10,0x28,0x44,0x00}, /* 'x' */
    {0x0C,0x50,0x50,0x50,0x3C,0x00}, /* 'y' */
    {0x44,0x64,0x54,0x4C,0x44,0x00}, /* 'z' 0x7A */
    {0x00,0x08,0x36,0x41,0x00,0x00}, /* '{' */
    {0x00,0x00,0x7F,0x00,0x00,0x00}, /* '|' */
    {0x00,0x41,0x36,0x08,0x00,0x00}, /* '}' */
    {0x08,0x04,0x0C,0x10,0x0C,0x00}, /* '~' 0x7E */
};

/* ==================== 字符串 / 数字显示 ==================== */

/**
  * @brief  在指定位置显示字符串
  * @param  page: 行号 0~7
  * @param  col:  列号 0~127 (6px 一个字符, 超出自动换行)
  * @param  str:  ASCII 字符串
  */
void OLED_ShowString(uint8_t page, uint8_t col, const char *str)
{
    if (page >= OLED_PAGES) return;

    OLED_SetCursor(page, col);

    while (*str)
    {
        uint8_t idx = (uint8_t)*str - 0x20;
        if (idx < 95)
        {
            OLED_WriteData(Font6x8[idx], 6);
            col += 6;
        }
        str++;
        if (col + 6 > OLED_WIDTH) break;
    }
}

/**
  * @brief  显示浮点数
  */
void OLED_ShowFloat(uint8_t page, uint8_t col, float val, uint8_t decimals)
{
    char buf[16];
    uint8_t pos = 0;

    if (val < 0) { buf[pos++] = '-'; val = -val; }

    /* 整数部分 */
    int32_t ipart = (int32_t)val;
    float    frac  = val - (float)ipart;

    if (ipart == 0)
    {
        buf[pos++] = '0';
    }
    else
    {
        uint8_t digits = 0;
        int32_t tmp = ipart;
        while (tmp) { digits++; tmp /= 10; }
        for (uint8_t i = 0; i < digits; i++)
        {
            buf[pos + digits - 1 - i] = '0' + (ipart % 10);
            ipart /= 10;
        }
        pos += digits;
    }

    /* 小数点 */
    buf[pos++] = '.';

    /* 小数部分 */
    for (uint8_t i = 0; i < decimals; i++)
    {
        frac *= 10.0f;
        uint8_t digit = (uint8_t)frac;
        buf[pos++] = '0' + digit;
        frac -= (float)digit;
    }

    buf[pos] = '\0';
    OLED_ShowString(page, col, buf);
}

/* ==================== 三态显示界面（无全屏 Clear，防闪烁） ==================== */

/**
  * @brief  显示固定宽度浮点数，多余位用空格覆盖旧像素
  * @param  width: 总字符宽度 (含符号/小数点)，空格填充
  */
static void OLED_ShowFloatPad(uint8_t page, uint8_t col,
                               float val, uint8_t decimals, uint8_t width)
{
    char buf[12];
    uint8_t w = 0;

    uint8_t negative = 0;
    if (val < 0) { negative = 1; val = -val; }

    int32_t ipart = (int32_t)val;
    float   frac  = val - (float)ipart;

    /* 整数部分位数 */
    uint8_t idigits = 0;
    {
        int32_t t = ipart;
        if (t == 0) { idigits = 1; }
        else { while (t) { idigits++; t /= 10; } }
    }

    /* 总字符数 = 符号 + 整数 + 小数点 + 小数 */
    uint8_t needed = negative + idigits + (decimals > 0 ? 1 + decimals : 0);

    /* 前导空格 */
    uint8_t leading = (width > needed) ? (width - needed) : 0;
    for (uint8_t i = 0; i < leading; i++) buf[w++] = ' ';

    /* 负号 */
    if (negative) buf[w++] = '-';

    /* 整数部分 */
    if (ipart == 0)
    {
        buf[w++] = '0';
    }
    else
    {
        int32_t t = ipart;
        for (uint8_t k = 0; k < idigits; k++)
        {
            buf[w + idigits - 1 - k] = '0' + (t % 10);
            t /= 10;
        }
        w += idigits;
    }

    /* 小数点 + 小数 */
    if (decimals > 0)
    {
        buf[w++] = '.';
        for (uint8_t i = 0; i < decimals; i++)
        {
            frac *= 10.0f;
            uint8_t d = (uint8_t)frac;
            buf[w++] = '0' + d;
            frac -= (float)d;
        }
    }

    buf[w] = '\0';
    OLED_ShowString(page, col, buf);
}

/**
  * @brief  正常巡检界面
  */
void OLED_ShowNormal(void)
{
    /* Line 0: 标题 */
    OLED_ShowString(0, 0, "=== BLACK  BOX ===");

    /* Line 2: 温度 + 湿度 (先清除该行，再写固定宽度数据) */
    OLED_ClearLine(2);
    OLED_ShowString(2, 0,  "T:");
    OLED_ShowFloatPad(2, 18, g_current_temp, 1, 4);
    OLED_ShowString(2, 54, "C  H:");
    OLED_ShowFloatPad(2, 84, g_current_humi, 1, 4);
    OLED_ShowString(2, 114, "%");

    /* Line 4: 烟雾 ADC */
    OLED_ClearLine(4);
    OLED_ShowString(4, 0,  "Smoke:");
    OLED_ShowFloatPad(4, 42, (float)g_current_smoke, 0, 4);

    /* Line 6: 状态 */
    OLED_ShowString(6, 0, ">> NORMAL MODE <<");
}

/**
  * @brief  报警界面
  */
void OLED_ShowAlarm(void)
{
    /* Line 0: 大字报警 */
    OLED_ClearLine(0);
    OLED_ShowString(0, 10, "!! DANGER !!");

    /* Line 2-3: 大号数字留空，刷新时重写 */
    OLED_ClearLine(2);
    OLED_ClearLine(3);
    OLED_ShowString(2, 10, "ALARM TRIGGERED");

    /* Line 4: 温度 */
    OLED_ClearLine(4);
    OLED_ShowString(4, 0,  "T:");
    OLED_ShowFloatPad(4, 18, g_current_temp, 1, 4);
    OLED_ShowString(4, 54, "C");

    /* Line 5: 湿度 + 烟雾 */
    OLED_ClearLine(5);
    OLED_ShowString(5, 0,  "H:");
    OLED_ShowFloatPad(5, 18, g_current_humi, 1, 4);
    OLED_ShowString(5, 54, "%  S:");
    OLED_ShowFloatPad(5, 84, (float)g_current_smoke, 0, 4);

    /* Line 7: 记录中 */
    OLED_ClearLine(7);
    OLED_ShowString(7, 0,  "** RECORDING **");
}

/**
  * @brief  回放界面
  */
void OLED_ShowReplay(void)
{
    BlackBoxEvent_t evt;

    /* 全屏清除一次（仅在翻页时发生，频率极低） */
    OLED_Clear();

    if (BlackBox_ReadEvent(g_replay_index, &evt) != 0)
    {
        OLED_ShowString(3, 10, "NO EVENTS");
        OLED_ShowString(6, 0,  "Press to exit");
        return;
    }

    OLED_ShowString(0, 0,  "-- REPLAY MODE --");

    /* 序号 + 时间戳 */
    OLED_ShowString(1, 0,  "#");
    OLED_ShowFloatPad(1, 6, (float)g_replay_index, 0, 2);
    OLED_ShowString(1, 24, "T=");
    OLED_ShowFloatPad(1, 42, (float)evt.timestamp, 0, 6);
    OLED_ShowString(1, 84, "s");

    /* 触发源 */
    OLED_ShowString(2, 0,  "Src:");
    OLED_ShowFloatPad(2, 30, (float)evt.trigger_src, 0, 1);

    /* 温度 */
    OLED_ShowString(3, 0,  "Temp:");
    OLED_ShowFloatPad(3, 36, evt.temp, 1, 4);
    OLED_ShowString(3, 66, "C");

    /* 湿度 */
    OLED_ShowString(4, 0,  "Humi:");
    OLED_ShowFloatPad(4, 36, evt.humi, 1, 4);
    OLED_ShowString(4, 66, "%");

    /* 烟雾 */
    OLED_ShowString(5, 0,  "Smoke:");
    OLED_ShowFloatPad(5, 42, (float)evt.smoke_val, 0, 4);

    /* 蜂鸣器状态 */
    OLED_ShowString(6, 0,  "Buz:");
    OLED_ShowString(6, 30, evt.buzzer_status ? "ON " : "OFF");

    OLED_ShowString(7, 0,  "Turn>next Press>quit");
}

void OLED_ShowEvent(uint32_t index)
{
    g_replay_index = index;
    OLED_ShowReplay();
}
