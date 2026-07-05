/**
 * @file    feedback_ctrl.h
 * @brief   电流闭环反馈控制
 * @note    ADS1256测量峰值电流 vs 屏幕预设值, 自动调AD9959幅度
 *          信号链: AD9959→恒流源→10Ω采样电阻→ADS1256
 */

#ifndef __FEEDBACK_CTRL_H
#define __FEEDBACK_CTRL_H

#include "stm32h7xx_hal.h"
#include <stdint.h>

/* ==================== 反馈标志 ==================== */
#define FB_FLAG_NORMAL   0   /* 电流正常 (误差 ≤ 0.5mA) */
#define FB_FLAG_TOO_LOW  1   /* 电流偏小, 需增大 */
#define FB_FLAG_TOO_HIGH 2   /* 电流偏大, 需减小 */

/* ==================== 接口函数 ==================== */

/**
 * @brief  初始化反馈控制器
 * @param  preset_mA: 预设电流(mA), 来自屏幕 g_stim_elec_mA
 */
void FeedbackCtrl_Init(float preset_mA);

/**
 * @brief  反馈控制处理 (每次ADS1256采样后调用)
 * @param  voltage_v: ADS1256已算好的电压值(V), 来自main.c的ADS1256_RawToVoltage
 * @note   内部自动: 转mV→找峰值→5次平均→算电流→比较→调AD9959→发串口
 * @retval 当前标志位 (0=正常, 1=偏小, 2=偏大)
 */
uint8_t FeedbackCtrl_Process(double voltage_v);

/**
 * @brief  更新预设电流 (屏幕值变化时调用)
 */
void FeedbackCtrl_SetPreset(float preset_mA);

/**
 * @brief  获取最近一次测量电流(mA)
 */
float FeedbackCtrl_GetMeasured(void);

/**
 * @brief  获取最近一次峰峰值电压(mV)
 */
float FeedbackCtrl_GetVpp(void);

/**
 * @brief  获取当前标志位
 */
uint8_t FeedbackCtrl_GetFlag(void);

/* ==================== 紧急停止 ==================== */

/**
 * @brief  紧急停止：停止反馈调节
 */
void FeedbackCtrl_EmergencyStop(void);

/**
 * @brief  紧急恢复：重新启动反馈调节，清空历史
 */
void FeedbackCtrl_EmergencyResume(void);

/**
 * @brief  查询是否处于紧急停止状态
 * @retval 1=已停止, 0=正常运行
 */
uint8_t FeedbackCtrl_IsStopped(void);

#endif /* __FEEDBACK_CTRL_H */
