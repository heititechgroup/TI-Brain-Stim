#ifndef __LCDTEST_H__
#define __LCDTEST_H__

#include "./SYSTEM/sys/sys.h"
#include "./SYSTEM/usart/usart.h"
#include "./SYSTEM/delay/delay.h"
#include "./BSP/LED/led.h"
#include "./BSP/KEY/key.h"
#include "./BSP/MPU/mpu.h"
#include "./BSP/LCD/lcd.h"
#include "./BSP/SDRAM/sdram.h"

extern uint16_t lcddevid;
extern char lcd_id[20];

extern float StimFreq;
extern float Output1;
extern float Output2;
extern char Status[];
extern char Safety[];

extern float CH0_Freq, CH1_Freq;
extern float CH2_Freq, CH3_Freq;
extern int CH0_Amp, CH1_Amp;
extern int CH2_Amp, CH3_Amp;
extern int CH0_Pha, CH1_Pha, CH2_Pha, CH3_Pha;
extern int Beat1, Beat2;
extern char AmpMode[];

extern int Carrier;
extern float CurrentLimit;
extern float ADCRef;
extern int Uptime_H, Uptime_M, Uptime_S;
extern int ErrCount;
extern char Version[];

extern char buf[40];

void lcdtest_init(void);
void lcdtest_mode(void);
void Show_Interface_Monitor(void);
void Show_Interface_Param(void);
void Show_Interface_System(void);

#endif
