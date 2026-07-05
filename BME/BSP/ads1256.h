/**
 * @file    ads1256.h
 * @brief   ADS1256 驱动 - STM32H743 HAL库 + DRDY中断
 * @note    接线: SCLK=PB13, DOUT(MISO)=PB14, DIN(MOSI)=PB15,
 *              CS=PA6, DRDY=PD2(EXTI下降沿), PDWN=PC10
 */

#ifndef __ADS1256_H
#define __ADS1256_H

#include "main.h"

/* ==================== 引脚定义 ==================== */
#define ADS1256_CS_PORT      GPIOA
#define ADS1256_CS_PIN       GPIO_PIN_6
#define ADS1256_DRDY_PORT    GPIOD
#define ADS1256_DRDY_PIN     GPIO_PIN_2
#define ADS1256_PDWN_PORT    GPIOC
#define ADS1256_PDWN_PIN     GPIO_PIN_10

#define ADS1256_SPI          (&hspi2)

/* ==================== 引脚操作宏 ==================== */
#define ADS1256_CS_LOW()     HAL_GPIO_WritePin(ADS1256_CS_PORT, ADS1256_CS_PIN, GPIO_PIN_RESET)
#define ADS1256_CS_HIGH()    HAL_GPIO_WritePin(ADS1256_CS_PORT, ADS1256_CS_PIN, GPIO_PIN_SET)
#define ADS1256_PDWN_LOW()   HAL_GPIO_WritePin(ADS1256_PDWN_PORT, ADS1256_PDWN_PIN, GPIO_PIN_RESET)
#define ADS1256_PDWN_HIGH()  HAL_GPIO_WritePin(ADS1256_PDWN_PORT, ADS1256_PDWN_PIN, GPIO_PIN_SET)
#define ADS1256_DRDY_READ()  HAL_GPIO_ReadPin(ADS1256_DRDY_PORT, ADS1256_DRDY_PIN)

/* ==================== 命令定义 (官方) ==================== */
#define ADS1256_CMD_WAKEUP   0x00
#define ADS1256_CMD_RDATA    0x01
#define ADS1256_CMD_RDATAC   0x03
#define ADS1256_CMD_SDATAC   0x0F
#define ADS1256_CMD_RREG     0x10
#define ADS1256_CMD_WREG     0x50
#define ADS1256_CMD_SELFCAL  0xF0
#define ADS1256_CMD_SELFOCAL 0xF1
#define ADS1256_CMD_SELFGCAL 0xF2
#define ADS1256_CMD_SYSOCAL  0xF3
#define ADS1256_CMD_SYSGCAL  0xF4
#define ADS1256_CMD_SYNC     0xFC
#define ADS1256_CMD_STANDBY  0xFD
#define ADS1256_CMD_RESET    0xFE

/* ==================== 寄存器地址 (官方) ==================== */
#define ADS1256_STATUS       0x00
#define ADS1256_MUX          0x01
#define ADS1256_ADCON        0x02
#define ADS1256_DRATE        0x03
#define ADS1256_IO           0x04
#define ADS1256_OFC0         0x05
#define ADS1256_OFC1         0x06
#define ADS1256_OFC2         0x07
#define ADS1256_FSC0         0x08
#define ADS1256_FSC1         0x09
#define ADS1256_FSC2         0x0A

/* ==================== MUX 通道选择 (官方) ==================== */
#define ADS1256_MUXP_AIN0   0x00
#define ADS1256_MUXP_AIN1   0x10
#define ADS1256_MUXP_AIN2   0x20
#define ADS1256_MUXP_AIN3   0x30
#define ADS1256_MUXP_AIN4   0x40
#define ADS1256_MUXP_AIN5   0x50
#define ADS1256_MUXP_AIN6   0x60
#define ADS1256_MUXP_AIN7   0x70
#define ADS1256_MUXP_AINCOM 0x80

#define ADS1256_MUXN_AIN0   0x00
#define ADS1256_MUXN_AIN1   0x01
#define ADS1256_MUXN_AIN2   0x02
#define ADS1256_MUXN_AIN3   0x03
#define ADS1256_MUXN_AIN4   0x04
#define ADS1256_MUXN_AIN5   0x05
#define ADS1256_MUXN_AIN6   0x06
#define ADS1256_MUXN_AIN7   0x07
#define ADS1256_MUXN_AINCOM 0x08

/* 单端通道快捷宏 (AINn vs AINCOM) */
#define ADS1256_CH_AIN0     (ADS1256_MUXP_AIN0 | ADS1256_MUXN_AINCOM)  /* 0x08 */
#define ADS1256_CH_AIN1     (ADS1256_MUXP_AIN1 | ADS1256_MUXN_AINCOM)  /* 0x18 */
#define ADS1256_CH_AIN2     (ADS1256_MUXP_AIN2 | ADS1256_MUXN_AINCOM)  /* 0x28 */
#define ADS1256_CH_AIN3     (ADS1256_MUXP_AIN3 | ADS1256_MUXN_AINCOM)  /* 0x38 */

/* ==================== PGA 增益 (官方) ==================== */
#define ADS1256_GAIN_1      0x00
#define ADS1256_GAIN_2      0x01
#define ADS1256_GAIN_4      0x02
#define ADS1256_GAIN_8      0x03
#define ADS1256_GAIN_16     0x04
#define ADS1256_GAIN_32     0x05
#define ADS1256_GAIN_64     0x06

/* ==================== 数据率 (官方) ==================== */
#define ADS1256_DRATE_30000SPS  0xF0
#define ADS1256_DRATE_15000SPS  0xE0
#define ADS1256_DRATE_7500SPS   0xD0
#define ADS1256_DRATE_3750SPS   0xC0
#define ADS1256_DRATE_2000SPS   0xB0
#define ADS1256_DRATE_1000SPS   0xA1
#define ADS1256_DRATE_500SPS    0x92
#define ADS1256_DRATE_100SPS    0x82
#define ADS1256_DRATE_60SPS     0x72
#define ADS1256_DRATE_50SPS     0x63
#define ADS1256_DRATE_30SPS     0x53
#define ADS1256_DRATE_25SPS     0x43
#define ADS1256_DRATE_15SPS     0x33
#define ADS1256_DRATE_10SPS     0x23
#define ADS1256_DRATE_5SPS      0x13
#define ADS1256_DRATE_2_5SPS    0x03

/* ==================== 用户配置 (改这里就行) ==================== */
#define ADS1256_CFG_PGA      ADS1256_GAIN_64     /* PGA增益 */
#define ADS1256_CFG_DRATE    ADS1256_DRATE_30000SPS  /* 采样率 */
#define ADS1256_CFG_VREF     2.5                   /* 参考电压(V) */
#define ADS1256_CFG_PGA_GAIN 64.0                  /* PGA增益倍数(数值, 给RawToVoltage用) */

/* 通道配置 */
/* 单端: AIN0~AIN7 vs AINCOM, 如 ADS1256_CH_AIN0 */
/* 差分: AIN0-AIN1, AIN2-AIN3 等, 需手动写MUX值, 如 0x01=AIN0+,AIN1- */
#define ADS1256_CFG_CHANNEL  ADS1256_CH_AIN0       /* 当前使用的通道 */

/* ==================== 全局变量 ==================== */
extern SPI_HandleTypeDef hspi2;
extern volatile uint8_t ads1256_drdy_flag;  /* DRDY下降沿中断置1, 读数据后清0 */

/* ==================== 函数接口 ==================== */

/**
 * @brief  ADS1256硬件初始化 (PDWN复位 + 寄存器配置 + 自校准)
 * @note   默认: BUFEN=1, PGA=1, 10SPS, AIN0单端
 *         CubeMX已配好SPI2和GPIO, 此函数只操作ADS1256芯片
 */
void ADS1256_Init(void);

/**
 * @brief  读取当前通道的ADC原始值 (24位有符号)
 * @note   阻塞等待DRDY中断(超时500ms), 发送RDATA命令, 读3字节
 * @retval 24位有符号ADC原始值, 超时返回0
 */
int32_t ADS1256_ReadData(void);

/**
 * @brief  切换采样通道 (写MUX + SYNC + 等DRDY)
 * @param  ch: 通道MUX值, 如 ADS1256_CH_AIN0(0x08), ADS1256_CH_AIN1(0x18)
 * @note   切换后自动启动一次新转换, 等DRDY后数据就绪
 */
void ADS1256_SetChannel(uint8_t ch);

/**
 * @brief  原始值转电压
 * @param  raw: 24位有符号原始值
 * @param  vref: 参考电压(V), 典型2.5V
 * @param  pga_gain: PGA增益倍数(1/2/4/8/16/32/64)
 * @retval 电压值(V)
 */
double ADS1256_RawToVoltage(int32_t raw, double vref, double pga_gain);

/**
 * @brief  设置数据率
 * @param  drate: 数据率宏, 如 ADS1256_DRATE_1000SPS
 */
void ADS1256_SetDataRate(uint8_t drate);

/**
 * @brief  设置PGA增益
 * @param  gain: 增益宏, 如 ADS1256_GAIN_1
 */
void ADS1256_SetPGA(uint8_t gain);

/**
 * @brief  ADS1256硬件复位 (PDWN引脚 + RESET命令)
 */
void ADS1256_Reset(void);

/**
 * @brief  切换通道并读取数据 (单CS周期, 与F103参考代码一致)
 * @param  ch: 通道MUX值, 如 ADS1256_CH_AIN0(0x08)
 * @retval 24位有符号ADC原始值
 */
int32_t ADS1256_ReadChannel(uint8_t ch);

#endif /* __ADS1256_H */
