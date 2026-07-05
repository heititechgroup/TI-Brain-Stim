#ifndef __STIM_GUI_H
#define __STIM_GUI_H

#include "./SYSTEM/sys/sys.h"
#include "./SYSTEM/usart/usart.h"
#include "./SYSTEM/delay/delay.h"
#include "./BSP/LED/led.h"
#include "./BSP/KEY/key.h"
#include "./BSP/MPU/mpu.h"
#include "./BSP/LCD/lcd.h"
#include "./BSP/LCD/ltdc.h"
#include "./BSP/SDRAM/sdram.h"
#include "stdio.h"
#include "string.h"

/* 预设电流 (mA), 反馈控制读取此值作为目标 */
extern float g_stim_elec_mA;

/* 包络频率 (Hz), 反馈控制读取此值计算窗口 */
extern uint16_t g_envelope_freq;

/* 基频 (Hz), SW1=CH0+CH1 载波, SW2=CH2+CH3 载波 */
extern uint32_t g_sw1_base_freq;
extern uint32_t g_sw2_base_freq;

void stim_gui_init(void);
void stim_gui_run(void);
void stim_gui_save_params(void);
uint8_t stim_gui_load_params(void);

#endif
