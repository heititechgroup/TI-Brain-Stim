#include "lcdtest.h"
#include "stdio.h"
#include "string.h"

/* ---- 变量定义 (header 中为 extern) ---- */
uint16_t lcddevid;
char lcd_id[20];

float StimFreq = 10.0f;
float Output1 = 2.35f;
float Output2 = 2.28f;
char Status[] = "RUNNING";
char Safety[] = "OK";

float CH0_Freq = 1000, CH1_Freq = 1010;
float CH2_Freq = 2000, CH3_Freq = 2010;
int CH0_Amp = 512, CH1_Amp = 512;
int CH2_Amp = 512, CH3_Amp = 512;
int CH0_Pha = 0, CH1_Pha = 0, CH2_Pha = 0, CH3_Pha = 0;
int Beat1 = 10, Beat2 = 10;
char AmpMode[] = "ConstCurrent";

int Carrier = 1;
float CurrentLimit = 5.0f;
float ADCRef = 2.500f;
int Uptime_H = 0, Uptime_M = 12, Uptime_S = 35;
int ErrCount = 0;
char Version[] = "v1.0";

char buf[40];

/* ---- MicroLIB 安全的 float 转字符串 ---- */
static void float_to_str(char *dst, float val, int dec)
{
    int whole = (int)val;
    int tmp = (int)((val - whole) * 1000.0f + 0.5f);

    switch (dec) {
    case 1:
        sprintf(dst, "%d.%d", whole, (tmp / 100) % 10);
        break;
    case 2:
        sprintf(dst, "%d.%02d", whole, (tmp / 10) % 100);
        break;
    default:
        sprintf(dst, "%d.%03d", whole, tmp % 1000);
        break;
    }
}

void lcdtest_init(void)
{
    sys_stm32_clock_init(160, 5, 2, 4);
    delay_init(400);
    usart_init(100, 115200);
    led_init();
    mpu_memory_protection();
    sdram_init();
    lcd_init();
}

void lcdtest_mode(void)
{
    uint8_t lcd_id_buf[12];

    sprintf((char *)lcd_id_buf, "LCD ID:%04X", lcddev.id);

    lcd_clear(BLACK);
    lcd_show_string(10, 40, 240, 32, 32, "STM32", WHITE);
    lcd_show_string(10, 80, 240, 24, 24, "LTDC TEST", WHITE);
    lcd_show_string(10, 110, 240, 16, 16, "ATOM@ALIENTEK", WHITE);
    lcd_show_string(10, 130, 240, 16, 16, (char *)lcd_id_buf, WHITE);
}

void Show_Interface_Monitor(void)
{
    lcd_clear(BLACK);

    lcd_show_string(10, 10, 240, 32, 32, "TI Brain Stimulator", WHITE);
    lcd_show_string(10, 45, 240, 24, 24, "Medical Info Eng.", WHITE);
    lcd_show_string(10, 75, 240, 16, 16, "------------------------", WHITE);

    float_to_str(buf, StimFreq, 1);
    strcat(buf, " Hz");
    lcd_show_string(10, 95, 240, 16, 16, buf, WHITE);

    float_to_str(buf, Output1, 2);
    strcat(buf, " mA");
    lcd_show_string(10, 115, 240, 16, 16, buf, WHITE);

    float_to_str(buf, Output2, 2);
    strcat(buf, " mA");
    lcd_show_string(10, 135, 240, 16, 16, buf, WHITE);

    sprintf(buf, "Status:    %s", Status);
    lcd_show_string(10, 155, 240, 16, 16, buf, WHITE);

    sprintf(buf, "Safety:    %s", Safety);
    lcd_show_string(10, 175, 240, 16, 16, buf, WHITE);
}

void Show_Interface_Param(void)
{
    lcd_clear(BLACK);

    lcd_show_string(10, 10, 240, 24, 24, "Channel Parameters", WHITE);
    lcd_show_string(10, 40, 240, 16, 16, "------------------------", WHITE);

    sprintf(buf, "CH0: %dHz %d  %d", (int)CH0_Freq, CH0_Amp, CH0_Pha);
    lcd_show_string(10, 60, 240, 16, 16, buf, WHITE);

    sprintf(buf, "CH1: %dHz %d  %d", (int)CH1_Freq, CH1_Amp, CH1_Pha);
    lcd_show_string(10, 80, 240, 16, 16, buf, WHITE);

    sprintf(buf, "CH2: %dHz %d  %d", (int)CH2_Freq, CH2_Amp, CH2_Pha);
    lcd_show_string(10, 100, 240, 16, 16, buf, WHITE);

    sprintf(buf, "CH3: %dHz %d  %d", (int)CH3_Freq, CH3_Amp, CH3_Pha);
    lcd_show_string(10, 120, 240, 16, 16, buf, WHITE);

    sprintf(buf, "Beat1: %dHz  Beat2:%d", Beat1, Beat2);
    lcd_show_string(10, 140, 240, 16, 16, buf, WHITE);

    sprintf(buf, "AmpMode: %s", AmpMode);
    lcd_show_string(10, 160, 240, 16, 16, buf, WHITE);
}

void Show_Interface_System(void)
{
    lcd_clear(BLACK);

    lcd_show_string(10, 10, 240, 24, 24, "System Info", WHITE);
    lcd_show_string(10, 40, 240, 16, 16, "------------------------", WHITE);

    if (Carrier == 0)
        sprintf(buf, "Carrier: 1kHz");
    else
        sprintf(buf, "Carrier: 2kHz");
    lcd_show_string(10, 60, 240, 16, 16, buf, WHITE);

    float_to_str(buf, CurrentLimit, 1);
    strcat(buf, "mA");
    lcd_show_string(10, 80, 240, 16, 16, buf, WHITE);

    float_to_str(buf, ADCRef, 3);
    strcat(buf, "V");
    lcd_show_string(10, 100, 240, 16, 16, buf, WHITE);

    sprintf(buf, "Uptime: %02d:%02d:%02d", Uptime_H, Uptime_M, Uptime_S);
    lcd_show_string(10, 120, 240, 16, 16, buf, WHITE);

    sprintf(buf, "ErrCount: %d", ErrCount);
    lcd_show_string(10, 140, 240, 16, 16, buf, WHITE);

    sprintf(buf, "Ver: %s", Version);
    lcd_show_string(10, 160, 240, 16, 16, buf, WHITE);
}
