#include "stim_gui.h"
#include "img_data.h"
#include "AD9959Task.h"
#include "feedback_ctrl.h"
#include "24cxx.h"
#include <string.h>

/* EEPROM (AT24C02) 掉电存储地址分配 */
#define EE_ADDR_MAGIC 0     /* 1 字节, 魔数 0xA5 */
#define EE_ADDR_OPENMODE 1  /* 2 字节, g_ch_openmode[0..1] */
#define EE_ADDR_STIM_MA 3   /* 4 字节, g_stim_elec_mA (float) */
#define EE_ADDR_ENVELOPE 7  /* 2 字节, g_envelope_freq (uint16_t) */
#define EE_ADDR_SW1_BASE 9  /* 4 字节, g_sw1_base_freq (uint32_t) */
#define EE_ADDR_SW2_BASE 13 /* 4 字节, g_sw2_base_freq (uint32_t) */
#define EE_MAGIC_VALID 0xA5 /* 有效数据标记 */
#define IMG_W 200
#define IMG_H 200
#define LINE_GAP 60 /* vertical spacing between data rows */

/* Channel config (simulated) */
static uint8_t g_ch_openmode[2] = {1, 1};
float g_stim_elec_mA = 4.0f;     /* stimulating electrode current (mA) */
uint32_t g_sw1_base_freq = 1000; /* SW1 carrier: CH0=base, CH1=base+env */
uint32_t g_sw2_base_freq = 2000; /* SW2 carrier: CH2=base, CH3=base+env */
uint16_t g_envelope_freq = 10;   /* envelope / beat frequency (Hz) */
int8_t g_key_location = 1;       /* 1=SW1, 2=SW2, 3=StimElec, 4=Envelope */
int8_t g_key_state = 0;

/* 紧急停止状态 */
static uint8_t s_stopped = 0;     /* 0=正常, 1=已停止 */
static uint16_t s_saved_amp = 30; /* 停止前保存的幅度 */
extern uint8_t status_flag;

/* Update CH1/CH3 frequency based on base freq and envelope */
static void update_envelope_freq(void)
{
    char buf[24];
    uint16_t w = lcddev.width;
    uint16_t h = lcddev.height;

    AD9959Task_SetFreq(0, g_sw1_base_freq);
    AD9959Task_SetFreq(1, g_sw1_base_freq + g_envelope_freq);
    AD9959Task_SetFreq(2, g_sw2_base_freq);
    AD9959Task_SetFreq(3, g_sw2_base_freq + g_envelope_freq);

    /* Refresh frequency display */
    for (int i = 0; i < 4; i++)
    {
        const AD9959_ChannelInfo_t *ci = AD9959Task_GetChannelInfo(i);
        g_back_color = BLACK;
        sprintf(buf, "%luHz ", (unsigned long)(ci ? ci->freq : 0));
        lcd_show_string(100, 122 + LINE_GAP * i, w, h, 32, buf, GREEN);
    }
}

/*
 * Convert float to string without %f (newlib-nano safe).
 * buf:  output buffer (must be large enough)
 * val:  value to convert
 * dec:  number of decimal places (1 ~ 3)
 * Returns pointer to buf.
 */
// static char *float_to_str(char *buf, float val, int dec)
// {
//     int whole = (int)val;
//     int tmp   = (int)((val - whole) * 1000.0f + 0.5f);

//     switch (dec) {
//     case 1:
//         sprintf(buf, "%d.%d", whole, (tmp / 100) % 10);
//         break;
//     case 2:
//         sprintf(buf, "%d.%02d", whole, (tmp / 10) % 100);
//         break;
//     default: /* 3 */
//         sprintf(buf, "%d.%03d", whole, tmp % 1000);
//         break;
//     }
//     return buf;
// }

/* ========================  Image Drawing  ================================== */

#define IMG_SCALE 5
#define IMG_DW (IMG_W / IMG_SCALE) /* 40 */
#define IMG_DH (IMG_H / IMG_SCALE) /* 40 */

// /*
//  * alpha: 0 = 全黑, 128 = 半亮, 255 = 原图亮度
//  */
// static uint16_t rgb565_alpha(uint16_t color, uint8_t alpha)
// {
//     uint16_t r = (color >> 11) & 0x1F;
//     uint16_t g = (color >> 5)  & 0x3F;
//     uint16_t b =  color        & 0x1F;

//     r = (r * alpha) / 255;
//     g = (g * alpha) / 255;
//     b = (b * alpha) / 255;

//     return (r << 11) | (g << 5) | b;
// }

// static void draw_img_ok(uint16_t x, uint16_t y, uint8_t alpha)
// {
//     uint16_t i, j, px;
//     for (j = 0; j < IMG_DH; j++) {
//         for (i = 0; i < IMG_DW; i++) {
//             px = img_ok[(j * IMG_SCALE) * IMG_W + (i * IMG_SCALE)];
//             ltdc_draw_point(x + i, y + j, rgb565_alpha(px, alpha));
//         }
//     }
// }

// static void draw_img_err(uint16_t x, uint16_t y, uint8_t alpha)
// {
//     uint16_t i, j, px;
//     for (j = 0; j < IMG_DH; j++) {
//         for (i = 0; i < IMG_DW; i++) {
//             px = img_err[(j * IMG_SCALE) * IMG_W + (i * IMG_SCALE)];
//             ltdc_draw_point(x + i, y + j, rgb565_alpha(px, alpha));
//         }
//     }
// }

/*
 * Draw a float value at (x,y) and return the x position after it.
 */
// static uint16_t show_float(uint16_t x, uint16_t y, float val,
//                            int dec, uint8_t size, uint16_t color)
// {
//     char buf[12];
//     float_to_str(buf, val, dec);
//     lcd_show_string(x, y, lcddev.width, lcddev.height, size, buf, color);
//     return x + strlen(buf) * (size / 2);
// }

/* ====================  Page 1: Channel Parameters  ========================== */

static void draw_page(void)
{
    uint16_t x = 10, y;
    char buf[24];
    uint16_t w = lcddev.width;
    uint16_t h = lcddev.height;
    int i;

    lcd_clear(BLACK);

    /* Title bar */
    lcd_fill(0, 0, w, 70, DARKBLUE);
    g_back_color = DARKBLUE; /* Set background color for this page */
    lcd_show_string(10, 16, w, 70, 32, "Channel Parameters", WHITE);
    g_back_color = BLACK; /* Set background color for this page */

    lcd_show_string(20, 84, w, h, 32, "CH", LGRAY);
    lcd_show_string(100, 84, w, h, 32, "Freq", LGRAY);
    lcd_show_string(300, 84, w, h, 32, "Switch", LGRAY);

    /* 4 channels (freq from AD9959 real-time) */
    y = 122;
    for (i = 0; i < 4; i++)
    {
        const AD9959_ChannelInfo_t *ci = AD9959Task_GetChannelInfo(i);
        sprintf(buf, "CH%d:", i);
        lcd_show_string(20, y, w, h, 32, buf, YELLOW);

        sprintf(buf, "%luHz", (unsigned long)(ci ? ci->freq : 0));
        lcd_show_string(100, y, w, h, 32, buf, GREEN);

        y += LINE_GAP;
    }

    /* Switch1 (CH0+CH1) at middle of original CH0/CH1 switch positions */
    lcd_show_string(280, 122 + LINE_GAP / 2, w, h, 32, "SW1", LGRAY);
    sprintf(buf, "%s", g_ch_openmode[0] ? "ON " : "OFF");
    lcd_show_string(330, 122 + LINE_GAP / 2, w, h, 32, buf, LIGHTGREEN);

    /* Switch2 (CH2+CH3) at middle of original CH2/CH3 switch positions */
    lcd_show_string(280, 122 + LINE_GAP * 2 + LINE_GAP / 2, w, h, 32, "SW2", LGRAY);
    sprintf(buf, "%s", g_ch_openmode[1] ? "ON " : "OFF");
    lcd_show_string(330, 122 + LINE_GAP * 2 + LINE_GAP / 2, w, h, 32, buf, LIGHTGREEN);

    /* stimulating electrode */
    lcd_show_string(20, y, w, h, 32, "Stimulating Electrode:", YELLOW);
    sprintf(buf, "%.1fmA", g_stim_elec_mA);
    lcd_show_string(370, y, w, h, 32, buf, CYAN);

    /* envelope (adjustable beat frequency) */
    y += LINE_GAP;
    lcd_show_string(20, y, w, h, 32, "Envelope:", YELLOW);
    sprintf(buf, "%dHz  ", g_envelope_freq);
    lcd_show_string(170, y, w, h, 32, buf, GREEN);

    /* 绘制白色外边框 */
    lcd_draw_rectangle(10, 78, w - 20, 122 + 5 * LINE_GAP + 48 - 10, WHITE);
    lcd_draw_rectangle(10, 78, w - 20, 122 + 4 * LINE_GAP - 20, WHITE);
    lcd_draw_rectangle(10, 78, w - 20, 118, WHITE);
    lcd_draw_rectangle(10, 78, w - 240, 122 + 1 * LINE_GAP - 20, WHITE); /* CH0 */
    lcd_draw_rectangle(10, 78, w - 240, 122 + 2 * LINE_GAP - 20, WHITE); /* CH1 */
    lcd_draw_rectangle(10, 78, w - 20, 122 + 2 * LINE_GAP - 20, WHITE);
    lcd_draw_rectangle(10, 78, w - 240, 122 + 3 * LINE_GAP - 20, WHITE); /* CH2 */
    lcd_draw_rectangle(10, 78, w - 240, 122 + 4 * LINE_GAP - 20, WHITE); /* CH3 */
    lcd_draw_rectangle(10, 78, w - 20, 122 + 4 * LINE_GAP - 20, WHITE);
    lcd_draw_rectangle(10, 78, w - 20, 122 + 5 * LINE_GAP - 20, WHITE);
}

static void draw_cursor(void)
{
    static uint32_t cursor_tick = 0;
    uint16_t x, y;
    char buf[24];
    uint16_t w = lcddev.width;
    uint16_t h = lcddev.height;

    switch (g_key_location)
    {
    case 1: /* SW1 Short/Open */
        x = 330;
        y = 122 + LINE_GAP / 2;
        sprintf(buf, "%s", g_ch_openmode[0] ? "ON " : "OFF");
        lcd_show_string(x, y, w, h, 32, buf, LIGHTGREEN);
        break;
    case 2: /* SW2 Short/Open */
        x = 330;
        y = 122 + LINE_GAP * 2 + LINE_GAP / 2;
        sprintf(buf, "%s", g_ch_openmode[1] ? "ON " : "OFF");
        lcd_show_string(x, y, w, h, 32, buf, LIGHTGREEN);
        break;
    case 3: /* Stimulating Electrode */
        x = 370;
        y = 122 + LINE_GAP * 4;
        sprintf(buf, "%.1fmA", g_stim_elec_mA);
        lcd_show_string(x, y, w, h, 32, buf, CYAN);
        break;
    case 4: /* Envelope */
        x = 170;
        y = 122 + LINE_GAP * 5;
        sprintf(buf, "%dHz  ", g_envelope_freq);
        lcd_show_string(x, y, w, h, 32, buf, GREEN);
        break;
    }

    // if(status_flag)
    // {
    //     draw_img_err(360, 450, 64);
    //     draw_img_ok(80, 450, 255);
    // }
    // else
    // {
    //     draw_img_err(360, 450, 255);
    //     draw_img_ok(80, 450, 64);
    // }

    if (uwTick - cursor_tick >= 500) /* Toggle cursor every 500ms */
    {
        g_back_color = (g_back_color == WHITE_1) ? BLACK : WHITE_1; /* Toggle background color for cursor */
        cursor_tick = uwTick;
    }
}

static void key_test(void)
{
    static uint8_t key_held = 0;
    static uint32_t key_down_tick = 0;
    static uint8_t long_fired = 0;
    char buf[24];

    uint8_t key_value = key_scan(0);

    if (key_value)
    {
        if (key_held == 0)
        {
            key_held = key_value;
            key_down_tick = uwTick;
            long_fired = 0;
        }

        /* Long-press detection: held for >= 1000 ms */
        if (!long_fired && (uwTick - key_down_tick >= 1000))
        {
            long_fired = 1;
            switch (key_held)
            {
            case KEY0_PRES:
                /* 紧急停止 toggle */
                if (!s_stopped)
                {
                    /* 进入紧急停止 */
                    const AD9959_ChannelInfo_t *ci = AD9959Task_GetChannelInfo(0);
                    s_saved_amp = ci ? ci->amplitude : 30;
                    AD9959Task_SetAmplitude(0, 0);
                    AD9959Task_SetAmplitude(1, 0);
                    AD9959Task_SetAmplitude(2, 0);
                    AD9959Task_SetAmplitude(3, 0);
                    FeedbackCtrl_EmergencyStop();
                    s_stopped = 1;
                    /* 显示STOP (框框外面下方, 更大更往下) */
                    lcd_show_string(300, 480, lcddev.width, lcddev.height, 32, "STOP", RED);
                }
                else
                {
                    /* 恢复 */
                    AD9959Task_SetAmplitude(0, s_saved_amp);
                    AD9959Task_SetAmplitude(1, s_saved_amp);
                    AD9959Task_SetAmplitude(2, s_saved_amp);
                    AD9959Task_SetAmplitude(3, s_saved_amp);
                    FeedbackCtrl_EmergencyResume();
                    s_stopped = 0;
                    /* 清除STOP (与显示位置匹配) */
                    lcd_fill(290, 478, 430, 515, BLACK);
                }
                break;
            case KEY1_PRES:
                g_back_color = BLACK;
                break;
            case KEY2_PRES:
                g_back_color = BLACK;
                break;
            case WKUP_PRES:
                g_back_color = BLACK;
                break;
            }
        }
    }
    else
    {
        if (key_held && !long_fired)
        {
            switch (key_held)
            {
            case WKUP_PRES:
                /* Up */
                if (g_key_location > 0)
                    g_key_location--;
                // draw_page();
                switch (g_key_location)
                {
                case 0: /* SW1 Short/Open */
                    g_back_color = BLACK;
                    sprintf(buf, "%s", g_ch_openmode[0] ? "ON " : "OFF");
                    lcd_show_string(330, 122 + LINE_GAP / 2, lcddev.width, lcddev.height, 32, buf, LIGHTGREEN);
                    break;
                case 1: /* SW2 Short/Open */
                    g_back_color = BLACK;
                    sprintf(buf, "%s", g_ch_openmode[1] ? "ON " : "OFF");
                    lcd_show_string(330, 122 + LINE_GAP * 2 + LINE_GAP / 2, lcddev.width, lcddev.height, 32, buf, LIGHTGREEN);
                    break;
                case 2: /* Stimulating Electrode */
                    g_back_color = BLACK;
                    sprintf(buf, "%.1fmA", g_stim_elec_mA);
                    lcd_show_string(370, 122 + LINE_GAP * 4, lcddev.width, lcddev.height, 32, buf, CYAN);
                    break;
                case 3: /* Envelope */
                    g_back_color = BLACK;
                    sprintf(buf, "%dHz  ", g_envelope_freq);
                    lcd_show_string(170, 122 + LINE_GAP * 5, lcddev.width, lcddev.height, 32, buf, GREEN);
                    break;
                }
                break;
            case KEY1_PRES:
                /* Down */
                if (g_key_location < 4)
                    g_key_location++;
                switch (g_key_location)
                {
                case 2: /* SW1 Short/Open */
                    g_back_color = BLACK;
                    sprintf(buf, "%s", g_ch_openmode[0] ? "ON " : "OFF");
                    lcd_show_string(330, 122 + LINE_GAP / 2, lcddev.width, lcddev.height, 32, buf, LIGHTGREEN);
                    break;
                case 3: /* SW2 Short/Open */
                    g_back_color = BLACK;
                    sprintf(buf, "%s", g_ch_openmode[1] ? "ON " : "OFF");
                    lcd_show_string(330, 122 + LINE_GAP * 2 + LINE_GAP / 2, lcddev.width, lcddev.height, 32, buf, LIGHTGREEN);
                    break;
                case 4: /* Stimulating Electrode */
                    g_back_color = BLACK;
                    sprintf(buf, "%.1fmA", g_stim_elec_mA);
                    lcd_show_string(370, 122 + LINE_GAP * 4, lcddev.width, lcddev.height, 32, buf, CYAN);
                    break;
                case 1: /* Envelope */
                    g_back_color = BLACK;
                    sprintf(buf, "%dHz  ", g_envelope_freq);
                    lcd_show_string(170, 122 + LINE_GAP * 5, lcddev.width, lcddev.height, 32, buf, GREEN);
                    break;
                }
                // draw_page();
                break;
            case KEY2_PRES:
                /* Increment (+) */
                switch (g_key_location)
                {
                case 1: /* SW1: Open */
                    g_ch_openmode[0] = 1;
                    AD9959Task_SetOutputEnable(0, 1);
                    AD9959Task_SetOutputEnable(1, 1);
                    break;
                case 2: /* SW2: Open */
                    g_ch_openmode[1] = 1;
                    AD9959Task_SetOutputEnable(2, 1);
                    AD9959Task_SetOutputEnable(3, 1);
                    break;
                case 3: /* Stimulating Electrode */
                    if (g_stim_elec_mA < 50.0f)
                        g_stim_elec_mA += 0.1;
                    break;
                case 4: /* Envelope */
                    if (g_envelope_freq < 200)
                    {
                        g_envelope_freq++;
                        update_envelope_freq();
                    }
                    break;
                }
                stim_gui_save_params(); /* 修改后保存到 EEPROM */
                break;
            case KEY0_PRES:
                /* Decrement (-) */
                switch (g_key_location)
                {
                case 1: /* SW1: Short */
                    g_ch_openmode[0] = 0;
                    AD9959Task_SetOutputEnable(0, 0);
                    AD9959Task_SetOutputEnable(1, 0);
                    break;
                case 2: /* SW2: Short */
                    g_ch_openmode[1] = 0;
                    AD9959Task_SetOutputEnable(2, 0);
                    AD9959Task_SetOutputEnable(3, 0);
                    break;
                case 3: /* Stimulating Electrode */
                    if (g_stim_elec_mA > 0.0f)
                        g_stim_elec_mA -= 0.1;
                    break;
                case 4: /* Envelope */
                    if (g_envelope_freq > 1)
                    {
                        g_envelope_freq--;
                        update_envelope_freq();
                    }
                    break;
                }
                stim_gui_save_params(); /* 修改后保存到 EEPROM */
                break;
            }
        }
        key_held = 0;
        long_fired = 0;
    }
}

/* ========================  EEPROM Save / Load  ============================== */

/*
 * 将当前参数写入 AT24C02 实现掉电保存。
 * 每次用户通过按键修改参数后调用。
 */
void stim_gui_save_params(void)
{
    uint8_t buf[4];

    /* 先擦除魔数，防止写入中途断电/复位导致下次读到半截数据 */
    buf[0] = 0x00;
    at24cxx_write(EE_ADDR_MAGIC, buf, 1);

    /* g_ch_openmode[2] */
    at24cxx_write(EE_ADDR_OPENMODE, g_ch_openmode, 2);

    /* g_stim_elec_mA (float -> 4 bytes) */
    memcpy(buf, &g_stim_elec_mA, 4);
    at24cxx_write(EE_ADDR_STIM_MA, buf, 4);

    /* g_envelope_freq (uint16_t -> 2 bytes) */
    memcpy(buf, &g_envelope_freq, 2);
    at24cxx_write(EE_ADDR_ENVELOPE, buf, 2);

    /* g_sw1_base_freq (uint32_t -> 4 bytes) */
    memcpy(buf, &g_sw1_base_freq, 4);
    at24cxx_write(EE_ADDR_SW1_BASE, buf, 4);

    /* g_sw2_base_freq (uint32_t -> 4 bytes) */
    memcpy(buf, &g_sw2_base_freq, 4);
    at24cxx_write(EE_ADDR_SW2_BASE, buf, 4);

    /* 最后写魔数 — 只有全部数据成功写入才标记为有效 */
    buf[0] = EE_MAGIC_VALID;
    at24cxx_write(EE_ADDR_MAGIC, buf, 1);
}

/*
 * 从 AT24C02 读取参数恢复到内存并应用至硬件。
 * 开机时调用一次。如果 EEPROM 中无有效数据（魔数不对），则保留默认值。
 * 返回 0=成功恢复, 1=无有效数据(首次上电)
 */
uint8_t stim_gui_load_params(void)
{
    uint8_t u8[4];
    uint32_t u32;
    float tmp_ma;

    /* 检查魔数 */
    at24cxx_read(EE_ADDR_MAGIC, u8, 1);
    if (u8[0] != EE_MAGIC_VALID)
        return 1; /* 首次上电或无有效数据，保留默认值 */

    /* g_ch_openmode[2] */
    at24cxx_read(EE_ADDR_OPENMODE, g_ch_openmode, 2);

    /* g_stim_elec_mA — 合理性校验: 必须在 0.0 ~ 50.0 mA 范围内
     * 注意: NaN != NaN 为 true, 用于检测 0xFFFFFFFF 等非法浮点数 */
    at24cxx_read(EE_ADDR_STIM_MA, u8, 4);
    memcpy(&tmp_ma, u8, 4);
    if (tmp_ma != tmp_ma || tmp_ma < 0.0f || tmp_ma > 50.0f)
        return 1; /* 数据异常，回退到默认值 */
    g_stim_elec_mA = tmp_ma;

    /* g_envelope_freq — 合理性校验: 必须在 1 ~ 200 Hz 范围内 */
    at24cxx_read(EE_ADDR_ENVELOPE, u8, 2);
    memcpy(&g_envelope_freq, u8, 2);
    if (g_envelope_freq < 1 || g_envelope_freq > 200)
        return 1; /* 数据异常，回退到默认值 */

    /* g_sw1_base_freq */
    at24cxx_read(EE_ADDR_SW1_BASE, u8, 4);
    memcpy(&u32, u8, 4);
    g_sw1_base_freq = u32;

    /* g_sw2_base_freq */
    at24cxx_read(EE_ADDR_SW2_BASE, u8, 4);
    memcpy(&u32, u8, 4);
    g_sw2_base_freq = u32;

    /* 应用到 AD9959 硬件 */
    AD9959Task_SetOutputEnable(0, g_ch_openmode[0]);
    AD9959Task_SetOutputEnable(1, g_ch_openmode[0]);
    AD9959Task_SetOutputEnable(2, g_ch_openmode[1]);
    AD9959Task_SetOutputEnable(3, g_ch_openmode[1]);
    update_envelope_freq();

    return 0;
}

/* ========================  Public API  ====================================== */

void stim_gui_init(void)
{
    // sys_stm32_clock_init(160, 5, 2, 4);     /* 400 MHz */
    delay_init(400);
    HAL_SYSTICK_CLKSourceConfig(SYSTICK_CLKSOURCE_HCLK);
    HAL_InitTick(TICK_INT_PRIORITY); /* 恢复 HAL 1ms SysTick */
    // usart_init(100, 115200);
    led_init();
    mpu_memory_protection();
    sdram_init();
    lcd_init();
    key_init();
    draw_page();

    /* 从 EEPROM 恢复上次参数，成功则刷新屏幕 */
    if (stim_gui_load_params() == 0)
        draw_page();

    // draw_img_ok(80, 450, 64);
    // draw_img_err(360, 450, 64);
}

void stim_gui_run(void)
{
    draw_cursor();
    key_test();
}
