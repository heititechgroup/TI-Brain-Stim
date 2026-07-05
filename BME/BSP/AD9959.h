/**
  * @file    AD9959.h
  * @brief   AD9959 DDS驱动头文件 - 适配STM32H743 HAL库
  * @note    引脚配置: SCLK=PB7, SDIO=PB8, CS=PB9, IOUP=PC12, RST=PA4
  */

#ifndef __AD9959_H
#define __AD9959_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ----------------------------------------------------------------*/
#include "stm32h7xx_hal.h"
#include <stdint.h>

/* AD9959寄存器地址定义 ----------------------------------------------------*/
#define AD9959_CSR_ADD    0x00   /* CSR 通道选择寄存器 */
#define AD9959_FR1_ADD    0x01   /* FR1 功能寄存器1 */
#define AD9959_FR2_ADD    0x02   /* FR2 功能寄存器2 */
#define AD9959_CFR_ADD    0x03   /* CFR 通道功能寄存器 */
#define AD9959_CFTW0_ADD  0x04   /* CTW0 通道频率转换字寄存器 */
#define AD9959_CPOW0_ADD  0x05   /* CPW0 通道相位转换字寄存器 */
#define AD9959_ACR_ADD    0x06   /* ACR 幅度控制寄存器 */
#define AD9959_LSRR_ADD   0x07   /* LSR 通道线性扫描寄存器 */
#define AD9959_RDW_ADD    0x08   /* RDW 通道递增步进扫描寄存器 */
#define AD9959_FDW_ADD    0x09   /* FDW 通道递减步进扫描寄存器 */

/* AD9959通道定义 ----------------------------------------------------------*/
#define AD9959_CH0        0
#define AD9959_CH1        1
#define AD9959_CH2        2
#define AD9959_CH3        3

/* AD9959系统时钟(Hz) ------------------------------------------------------*/
#define AD9959_SYS_CLK    500000000UL  /* 500MHz */

/* 频率转换因子: (2^32) / SYS_CLK */
#define AD9959_FREQ_FACTOR  8.589934592

/* AD9959 GPIO引脚配置 -----------------------------------------------------*/
/* SCLK - PB7 */
#define AD9959_SCLK_GPIO_PORT    GPIOB
#define AD9959_SCLK_GPIO_PIN     GPIO_PIN_7
#define AD9959_SCLK_GPIO_CLK_ENABLE()  __HAL_RCC_GPIOB_CLK_ENABLE()

/* SDIO - PB8 */
#define AD9959_SDIO_GPIO_PORT    GPIOB
#define AD9959_SDIO_GPIO_PIN     GPIO_PIN_8
#define AD9959_SDIO_GPIO_CLK_ENABLE()  __HAL_RCC_GPIOB_CLK_ENABLE()

/* CS - PB9 */
#define AD9959_CS_GPIO_PORT      GPIOB
#define AD9959_CS_GPIO_PIN       GPIO_PIN_9
#define AD9959_CS_GPIO_CLK_ENABLE()    __HAL_RCC_GPIOB_CLK_ENABLE()

/* IO_UPDATE - PC12 */
#define AD9959_IOUP_GPIO_PORT    GPIOC
#define AD9959_IOUP_GPIO_PIN     GPIO_PIN_12
#define AD9959_IOUP_GPIO_CLK_ENABLE()  __HAL_RCC_GPIOC_CLK_ENABLE()

/* RESET - PA4 */
#define AD9959_RST_GPIO_PORT     GPIOA
#define AD9959_RST_GPIO_PIN      GPIO_PIN_4
#define AD9959_RST_GPIO_CLK_ENABLE()   __HAL_RCC_GPIOA_CLK_ENABLE()

/* GPIO操作宏 --------------------------------------------------------------*/
#define AD9959_SCLK_HIGH()   HAL_GPIO_WritePin(AD9959_SCLK_GPIO_PORT, AD9959_SCLK_GPIO_PIN, GPIO_PIN_SET)
#define AD9959_SCLK_LOW()    HAL_GPIO_WritePin(AD9959_SCLK_GPIO_PORT, AD9959_SCLK_GPIO_PIN, GPIO_PIN_RESET)

#define AD9959_SDIO_HIGH()   HAL_GPIO_WritePin(AD9959_SDIO_GPIO_PORT, AD9959_SDIO_GPIO_PIN, GPIO_PIN_SET)
#define AD9959_SDIO_LOW()    HAL_GPIO_WritePin(AD9959_SDIO_GPIO_PORT, AD9959_SDIO_GPIO_PIN, GPIO_PIN_RESET)

#define AD9959_CS_HIGH()     HAL_GPIO_WritePin(AD9959_CS_GPIO_PORT, AD9959_CS_GPIO_PIN, GPIO_PIN_SET)
#define AD9959_CS_LOW()      HAL_GPIO_WritePin(AD9959_CS_GPIO_PORT, AD9959_CS_GPIO_PIN, GPIO_PIN_RESET)

#define AD9959_IOUP_HIGH()   HAL_GPIO_WritePin(AD9959_IOUP_GPIO_PORT, AD9959_IOUP_GPIO_PIN, GPIO_PIN_SET)
#define AD9959_IOUP_LOW()    HAL_GPIO_WritePin(AD9959_IOUP_GPIO_PORT, AD9959_IOUP_GPIO_PIN, GPIO_PIN_RESET)

#define AD9959_RST_HIGH()    HAL_GPIO_WritePin(AD9959_RST_GPIO_PORT, AD9959_RST_GPIO_PIN, GPIO_PIN_SET)
#define AD9959_RST_LOW()     HAL_GPIO_WritePin(AD9959_RST_GPIO_PORT, AD9959_RST_GPIO_PIN, GPIO_PIN_RESET)

/* 函数声明 ----------------------------------------------------------------*/

/**
  * @brief  初始化AD9959 GPIO引脚
  * @retval None
  */
void AD9959_GPIO_Init(void);

/**
  * @brief  初始化AD9959
  * @retval None
  */
void AD9959_Init(void);

/**
  * @brief  AD9959 IO更新
  * @retval None
  */
void AD9959_IO_Update(void);

/**
  * @brief  AD9959复位
  * @retval None
  */
void AD9959_Reset(void);

/**
  * @brief  向AD9959写入数据
  * @param  RegisterAddress: 寄存器地址
  * @param  NumberofRegisters: 寄存器数量
  * @param  RegisterData: 数据指针
  * @param  needUpdate: 是否需要IO更新 (1=需要, 0=不需要)
  * @retval None
  */
void AD9959_WriteData(uint8_t RegisterAddress, uint8_t NumberofRegisters,
                      uint8_t *RegisterData, uint8_t needUpdate);

/**
  * @brief  设置指定通道的频率
  * @param  channel: 通道号 (0-3)
  * @param  freq: 频率值 (Hz)
  * @retval None
  */
void AD9959_SetFrequency(uint8_t channel, uint32_t freq);

/**
  * @brief  设置指定通道的幅度
  * @param  channel: 通道号 (0-3)
  * @param  amplitude: 幅度值 (0-1023)
  * @retval None
  */
void AD9959_SetAmplitude(uint8_t channel, uint16_t amplitude);

/**
  * @brief  设置指定通道的相位
  * @param  channel: 通道号 (0-3)
  * @param  phase: 相位值 (0-360度)
  * @retval None
  */
void AD9959_SetPhase(uint8_t channel, double phase);

/**
  * @brief  同时设置4个通道的频率
  * @param  freq0-freq3: 各通道频率值 (Hz)
  * @retval None
  */
void AD9959_SetFrequency4Ch(uint32_t freq0, uint32_t freq1,
                             uint32_t freq2, uint32_t freq3);

/**
  * @brief  同时设置4个通道的幅度
  * @param  amp0-amp3: 各通道幅度值 (0-1023)
  * @retval None
  */
void AD9959_SetAmplitude4Ch(uint16_t amp0, uint16_t amp1,
                             uint16_t amp2, uint16_t amp3);

/**
  * @brief  同时设置4个通道的相位
  * @param  phase0-phase3: 各通道相位值 (0-360度)
  * @retval None
  */
void AD9959_SetPhase4Ch(double phase0, double phase1,
                         double phase2, double phase3);

/**
  * @brief  设置所有通道同频
  * @param  freq: 频率值 (Hz)
  * @retval None
  */
void AD9959_SetAllChannelFreq(uint32_t freq);

/**
  * @brief  扫频模式
  * @param  start_freq: 起始频率 (Hz)
  * @param  stop_freq: 结束频率 (Hz)
  * @param  step_freq: 步进频率 (Hz)
  * @retval None
  */
void AD9959_SweepFreq(uint32_t start_freq, uint32_t stop_freq, uint32_t step_freq);

#ifdef __cplusplus
}
#endif

#endif /* __AD9959_H */
