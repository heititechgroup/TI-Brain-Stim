/**
 * @file    AD9959Task.h
 * @brief   AD9959任务模块 - 状态机驱动的DDS控制
 * @note    支持四通道(CH0-CH3), CH0+CH1干涉→输出1, CH2+CH3干涉→输出2
 */

#ifndef __AD9959_TASK_H
#define __AD9959_TASK_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "stm32h7xx_hal.h"
#include <stdint.h>

/* 通道定义 ----------------------------------------------------------------*/
#define AD9959_TASK_CH0 0
#define AD9959_TASK_CH1 1
#define AD9959_TASK_CH2 2
#define AD9959_TASK_CH3 3
#define AD9959_TASK_CH_MAX 4

/* 默认参数 ----------------------------------------------------------------*/
/* CH0+CH1 干涉→输出1, CH2+CH3 干涉→输出2, 拍频均为10Hz */
/* 载波1~2kHz, 示波器方便观察; 正式脑刺激时改回MHz级载波 */
#define AD9959_TASK_DEFAULT_FREQ_CH0 1000UL /* 1.000kHz */
#define AD9959_TASK_DEFAULT_FREQ_CH1 1010UL /* 1.010kHz → 拍频10Hz */
#define AD9959_TASK_DEFAULT_FREQ_CH2 2000UL /* 2.000kHz */
#define AD9959_TASK_DEFAULT_FREQ_CH3 2010UL /* 2.010kHz → 拍频10Hz */
#define AD9959_TASK_DEFAULT_AMP 512         /* 30/1023 ≈ 10% */
#define AD9959_TASK_DEFAULT_PHASE 0.0       /* 0度 */

  /* 状态枚举 ----------------------------------------------------------------*/
  typedef enum
  {
    AD9959_STATE_INIT = 0,     /* 初始化中 */
    AD9959_STATE_IDLE,         /* 空闲 */
    AD9959_STATE_UPDATE_FREQ,  /* 正在更新频率 */
    AD9959_STATE_UPDATE_AMP,   /* 正在更新幅度 */
    AD9959_STATE_UPDATE_PHASE, /* 正在更新相位 */
    AD9959_STATE_ERROR         /* 错误状态 */
  } AD9959_State_t;

  /* 通道信息结构体 ----------------------------------------------------------*/
  typedef struct
  {
    uint32_t freq;      /* 频率(Hz) */
    uint16_t amplitude; /* 幅度(0-1023) */
    double phase;       /* 相位(0-360度) */
    uint8_t enabled;    /* 1=输出使能, 0=关闭(幅度写0) */
  } AD9959_ChannelInfo_t;

  /* 错误码 ------------------------------------------------------------------*/
  typedef enum
  {
    AD9959_ERR_NONE = 0,
    AD9959_ERR_INVALID_CH, /* 无效通道 */
    AD9959_ERR_FREQ_RANGE, /* 频率超范围 */
    AD9959_ERR_AMP_RANGE,  /* 幅度超范围 */
    AD9959_ERR_PHASE_RANGE /* 相位超范围 */
  } AD9959_Error_t;

  /* 接口函数 ----------------------------------------------------------------*/

  /**
   * @brief  初始化AD9959任务并设置四通道默认输出
   * @param  freq0-freq3: 各通道默认频率(Hz)
   * @param  amp0-amp3:   各通道默认幅度(0-1023)
   * @param  phase0-phase3: 各通道默认相位(0-360度)
   * @retval None
   */
  void AD9959Task_Init(uint32_t freq0, uint32_t freq1, uint32_t freq2, uint32_t freq3,
                       uint16_t amp0, uint16_t amp1, uint16_t amp2, uint16_t amp3,
                       double phase0, double phase1, double phase2, double phase3);

  /**
   * @brief  AD9959任务状态机(主循环调用)
   * @retval None
   */
  void AD9959Task_Process(void);

  /**
   * @brief  设置指定通道频率(异步,下一tick生效)
   * @param  ch: 通道号(0-3)
   * @param  freq_hz: 频率值(Hz)
   * @retval 0=成功, 非0=错误码
   */
  uint8_t AD9959Task_SetFreq(uint8_t ch, uint32_t freq_hz);

  /**
   * @brief  设置指定通道幅度(异步)
   * @param  ch: 通道号(0-3)
   * @param  amp: 幅度值(0-1023)
   * @retval 0=成功, 非0=错误码
   */
  uint8_t AD9959Task_SetAmplitude(uint8_t ch, uint16_t amp);

  /**
   * @brief  设置指定通道相位(异步)
   * @param  ch: 通道号(0-3)
   * @param  phase: 相位值(0-360度)
   * @retval 0=成功, 非0=错误码
   */
  uint8_t AD9959Task_SetPhase(uint8_t ch, double phase);

  /**
   * @brief  立即应用所有待更新参数(同步阻塞)
   * @retval None
   */
  void AD9959Task_ApplyAll(void);

  /**
   * @brief  获取通道信息(只读指针)
   * @param  ch: 通道号(0-3)
   * @retval 通道信息指针,无效通道返回NULL
   */
  const AD9959_ChannelInfo_t *AD9959Task_GetChannelInfo(uint8_t ch);

  /**
   * @brief  获取当前状态
   * @retval AD9959_State_t 状态值
   */
  AD9959_State_t AD9959Task_GetState(void);

  /**
   * @brief  获取状态描述字符串(调试用)
   * @retval 状态名称字符串
   */
  const char *AD9959Task_GetStateString(void);

  /**
   * @brief  获取最近一次错误码
   * @retval AD9959_Error_t 错误码
   */
  AD9959_Error_t AD9959Task_GetError(void);

  /**
   * @brief  清除错误状态,回到IDLE
   * @retval None
   */
  void AD9959Task_ClearError(void);

  /**
   * @brief  硬件复位AD9959并重新初始化
   * @retval None
   */
  void AD9959Task_Reset(void);

  /**
   * @brief  获取参数更新计数(调试用)
   * @retval 累计更新次数
   */
  uint32_t AD9959Task_GetUpdateCount(void);

  /**
   * @brief  设置通道输出使能(异步,下一tick生效)
   * @param  ch: 通道号(0-3)
   * @param  enable: 1=使能输出, 0=关闭输出(幅度写0)
   * @retval 0=成功, 非0=错误码
   */
  uint8_t AD9959Task_SetOutputEnable(uint8_t ch, uint8_t enable);

  /**
   * @brief  获取通道输出使能状态
   * @param  ch: 通道号(0-3)
   * @retval 1=使能, 0=关闭, 0xFF=无效通道
   */
  uint8_t AD9959Task_GetOutputEnabled(uint8_t ch);

#ifdef __cplusplus
}
#endif

#endif /* __AD9959_TASK_H */
