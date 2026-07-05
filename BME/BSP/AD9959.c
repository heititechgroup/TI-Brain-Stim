/**
  * @file    AD9959.c
  * @brief   AD9959 DDS驱动实现 - 适配STM32H743 HAL库
  * @note    引脚配置: SCLK=PB7, SDIO=PB8, CS=PB9, IOUP=PC12, RST=PA4
  */

#include "AD9959.h"

/* 通道选择寄存器数据 ------------------------------------------------------*/
static const uint8_t CSR_CH_DATA[4] = {
    0x10,   /* CH0 */
    0x20,   /* CH1 */
    0x40,   /* CH2 */
    0x80    /* CH3 */
};

/* 默认寄存器配置数据 ------------------------------------------------------*/
static uint8_t FR1_DATA[3]  = {0xD0, 0x00, 0x00};  /* 20倍频 */
static uint8_t FR2_DATA[2]  = {0x00, 0x00};
static uint8_t CFR_DATA[3]  = {0x00, 0x03, 0x02};
static uint8_t CPOW0_DATA[2] = {0x00, 0x00};
static uint8_t ACR_DATA[3]  = {0x00, 0x10, 0x00};

/* 内部延时函数 */
static void AD9959_Delay(uint32_t count)
{
    count = count * 12;
    while (count--);
}

/**
  * @brief  初始化AD9959 GPIO引脚
  */
void AD9959_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* 使能GPIO时钟 */
    AD9959_SCLK_GPIO_CLK_ENABLE();
    AD9959_SDIO_GPIO_CLK_ENABLE();
    AD9959_CS_GPIO_CLK_ENABLE();
    AD9959_IOUP_GPIO_CLK_ENABLE();
    AD9959_RST_GPIO_CLK_ENABLE();

    /* 配置SCLK, SDIO, CS, RST为推挽输出 */
    GPIO_InitStruct.Pin   = AD9959_SCLK_GPIO_PIN;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(AD9959_SCLK_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = AD9959_SDIO_GPIO_PIN;
    HAL_GPIO_Init(AD9959_SDIO_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = AD9959_CS_GPIO_PIN;
    HAL_GPIO_Init(AD9959_CS_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = AD9959_IOUP_GPIO_PIN;
    HAL_GPIO_Init(AD9959_IOUP_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = AD9959_RST_GPIO_PIN;
    HAL_GPIO_Init(AD9959_RST_GPIO_PORT, &GPIO_InitStruct);

    /* 初始状态 */
    AD9959_CS_HIGH();
    AD9959_SCLK_LOW();
    AD9959_IOUP_LOW();
    AD9959_SDIO_LOW();
    AD9959_RST_LOW();
}

/**
  * @brief  AD9959复位
  */
void AD9959_Reset(void)
{
    AD9959_RST_LOW();
    AD9959_Delay(1);
    AD9959_RST_HIGH();
    AD9959_Delay(30);
    AD9959_RST_LOW();
}

/**
  * @brief  AD9959 IO更新
  */
void AD9959_IO_Update(void)
{
    AD9959_IOUP_LOW();
    AD9959_Delay(2);
    AD9959_IOUP_HIGH();
    AD9959_Delay(4);
    AD9959_IOUP_LOW();
}

/**
  * @brief  向AD9959写入数据
  */
void AD9959_WriteData(uint8_t RegisterAddress, uint8_t NumberofRegisters,
                      uint8_t *RegisterData, uint8_t needUpdate)
{
    uint8_t i, j;
    uint8_t byteToSend;

    /* 发送寄存器地址 (8位, MSB先发) */
    AD9959_SCLK_LOW();
    AD9959_CS_LOW();

    byteToSend = RegisterAddress;
    for (i = 0; i < 8; i++)
    {
        AD9959_SCLK_LOW();
        if (byteToSend & 0x80)
            AD9959_SDIO_HIGH();
        else
            AD9959_SDIO_LOW();
        AD9959_SCLK_HIGH();
        byteToSend <<= 1;
    }
    AD9959_SCLK_LOW();

    /* 发送寄存器数据 */
    for (j = 0; j < NumberofRegisters; j++)
    {
        byteToSend = RegisterData[j];
        for (i = 0; i < 8; i++)
        {
            AD9959_SCLK_LOW();
            if (byteToSend & 0x80)
                AD9959_SDIO_HIGH();
            else
                AD9959_SDIO_LOW();
            AD9959_SCLK_HIGH();
            byteToSend <<= 1;
        }
        AD9959_SCLK_LOW();
    }

    /* IO更新 */
    if (needUpdate)
        AD9959_IO_Update();

    AD9959_CS_HIGH();
}

/**
  * @brief  初始化AD9959
  */
void AD9959_Init(void)
{
    AD9959_GPIO_Init();
    AD9959_Reset();
    AD9959_WriteData(AD9959_FR1_ADD, 3, FR1_DATA, 1);
}

/**
  * @brief  设置指定通道的频率
  */
void AD9959_SetFrequency(uint8_t channel, uint32_t freq)
{
    uint8_t CFTW0_DATA[4];
    uint32_t freq_word;

    /* 频率转换字 = freq * (2^32) / SYS_CLK */
    freq_word = (uint32_t)(freq * AD9959_FREQ_FACTOR);

    CFTW0_DATA[3] = (uint8_t)(freq_word);
    CFTW0_DATA[2] = (uint8_t)(freq_word >> 8);
    CFTW0_DATA[1] = (uint8_t)(freq_word >> 16);
    CFTW0_DATA[0] = (uint8_t)(freq_word >> 24);

    if (channel <= AD9959_CH3)
    {
        AD9959_WriteData(AD9959_CSR_ADD, 1, (uint8_t *)&CSR_CH_DATA[channel], 0);
        AD9959_WriteData(AD9959_CFTW0_ADD, 4, CFTW0_DATA, 0);
    }
}

/**
  * @brief  设置指定通道的幅度
  */
void AD9959_SetAmplitude(uint8_t channel, uint16_t amplitude)
{
    uint8_t ACR_DATA_BUF[3] = {0x00, 0x00, 0x00};
    uint16_t amp_val;

    if (amplitude > 1023)
        amplitude = 1023;

    amp_val = amplitude | 0x1000;
    ACR_DATA_BUF[2] = (uint8_t)(amp_val);
    ACR_DATA_BUF[1] = (uint8_t)(amp_val >> 8);

    if (channel <= AD9959_CH3)
    {
        AD9959_WriteData(AD9959_CSR_ADD, 1, (uint8_t *)&CSR_CH_DATA[channel], 0);
        AD9959_WriteData(AD9959_ACR_ADD, 3, ACR_DATA_BUF, 0);
    }
}

/**
  * @brief  设置指定通道的相位
  */
void AD9959_SetPhase(uint8_t channel, double phase)
{
    uint16_t phase_word;
    double real_phase;

    if (phase < 0.0)
        phase = 0.0;
    if (phase > 360.0)
        phase = 360.0;

    /* 实际是超前相位，需要取反 */
    real_phase = 360.0 - phase;
    phase_word = (uint16_t)(real_phase / 360.0 * 16384.0 + 0.5);

    CPOW0_DATA[1] = (uint8_t)(phase_word);
    CPOW0_DATA[0] = (uint8_t)(phase_word >> 8);

    if (channel <= AD9959_CH3)
    {
        AD9959_WriteData(AD9959_CSR_ADD, 1, (uint8_t *)&CSR_CH_DATA[channel], 0);
        AD9959_WriteData(AD9959_CPOW0_ADD, 2, CPOW0_DATA, 0);
    }
}

/**
  * @brief  同时设置4个通道的频率
  */
void AD9959_SetFrequency4Ch(uint32_t freq0, uint32_t freq1,
                             uint32_t freq2, uint32_t freq3)
{
    AD9959_SetFrequency(AD9959_CH0, freq0);
    AD9959_SetFrequency(AD9959_CH1, freq1);
    AD9959_SetFrequency(AD9959_CH2, freq2);
    AD9959_SetFrequency(AD9959_CH3, freq3);
}

/**
  * @brief  同时设置4个通道的幅度
  */
void AD9959_SetAmplitude4Ch(uint16_t amp0, uint16_t amp1,
                             uint16_t amp2, uint16_t amp3)
{
    AD9959_SetAmplitude(AD9959_CH0, amp0);
    AD9959_SetAmplitude(AD9959_CH1, amp1);
    AD9959_SetAmplitude(AD9959_CH2, amp2);
    AD9959_SetAmplitude(AD9959_CH3, amp3);
}

/**
  * @brief  同时设置4个通道的相位
  */
void AD9959_SetPhase4Ch(double phase0, double phase1,
                         double phase2, double phase3)
{
    AD9959_SetPhase(AD9959_CH0, phase0);
    AD9959_SetPhase(AD9959_CH1, phase1);
    AD9959_SetPhase(AD9959_CH2, phase2);
    AD9959_SetPhase(AD9959_CH3, phase3);
}

/**
  * @brief  设置所有通道同频
  */
void AD9959_SetAllChannelFreq(uint32_t freq)
{
    uint8_t CFTW0_DATA[4];
    uint32_t freq_word;
    uint8_t ch;

    freq_word = (uint32_t)(freq * AD9959_FREQ_FACTOR);

    CFTW0_DATA[3] = (uint8_t)(freq_word);
    CFTW0_DATA[2] = (uint8_t)(freq_word >> 8);
    CFTW0_DATA[1] = (uint8_t)(freq_word >> 16);
    CFTW0_DATA[0] = (uint8_t)(freq_word >> 24);

    for (ch = 0; ch <= 3; ch++)
    {
        AD9959_WriteData(AD9959_CSR_ADD, 1, (uint8_t *)&CSR_CH_DATA[ch], 0);
        AD9959_WriteData(AD9959_CFTW0_ADD, 4, CFTW0_DATA, 0);
    }
}

/**
  * @brief  扫频模式
  */
void AD9959_SweepFreq(uint32_t start_freq, uint32_t stop_freq, uint32_t step_freq)
{
    uint32_t i;

    if (start_freq < stop_freq)
    {
        for (i = start_freq; i <= stop_freq; i += step_freq)
        {
            AD9959_SetAllChannelFreq(i);
        }
    }
    else
    {
        for (i = start_freq; i >= stop_freq; i -= step_freq)
        {
            AD9959_SetAllChannelFreq(i);
        }
    }
}
