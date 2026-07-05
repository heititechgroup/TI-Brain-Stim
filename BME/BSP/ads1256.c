/**
 * @file    ads1256.c
 * @brief   ADS1256 驱动 - STM32H743 HAL库 + DRDY中断
 * @note    接线: SCLK=PB13, DOUT(MISO)=PB14, DIN(MOSI)=PB15,
 *              CS=PA6, DRDY=PD2(EXTI下降沿), PDWN=PC10
 *          SPI2由CubeMX初始化(hspi2), 此文件只操作ADS1256芯片
 */

#include "ads1256.h"

/* ==================== DRDY中断标志 ==================== */
volatile uint8_t ads1256_drdy_flag = 0;

/* ==================== 内部辅助函数 ==================== */

/**
 * @brief  等待DRDY下降沿中断 (超时500ms)
 * @retval 1=就绪, 0=超时
 */
static uint8_t ADS1256_WaitDRDY(void)
{
    uint32_t tick_start = HAL_GetTick();
    while (!ads1256_drdy_flag)
    {
        if ((HAL_GetTick() - tick_start) > 500)
            return 0;  /* 超时 */
    }
    ads1256_drdy_flag = 0;  /* 清标志 */
    return 1;
}

/**
 * @brief  SPI收发1字节
 */
static uint8_t ADS1256_SPI_RW(uint8_t tx)
{
    uint8_t rx = 0;
    HAL_SPI_TransmitReceive(ADS1256_SPI, &tx, &rx, 1, 10);
    return rx;
}

/**
 * @brief  写寄存器 (官方时序: CS拉低→等DRDY→WREG→数据→CS拉高)
 */
static uint8_t ADS1256_WREG(uint8_t reg, uint8_t value)
{
    uint32_t tick_start;
    ADS1256_CS_LOW();
    /* 等DRDY低: 官方要求写寄存器时DRDY必须为低 (加500ms超时) */
    tick_start = HAL_GetTick();
    while (ADS1256_DRDY_READ() == GPIO_PIN_SET)
    {
        if ((HAL_GetTick() - tick_start) > 500)
        {
            ADS1256_CS_HIGH();
            return 0;  /* 超时 */
        }
    }
    ADS1256_SPI_RW(ADS1256_CMD_WREG | (reg & 0x0F));
    ADS1256_SPI_RW(0x00);       /* 写1个寄存器 (n-1) */
    ADS1256_SPI_RW(value);
    ADS1256_CS_HIGH();
    return 1;  /* 成功 */
}

/* ==================== 公共接口 ==================== */

void ADS1256_Reset(void)
{
    /* PDWN拉低→复位+掉电 */
    ADS1256_PDWN_LOW();
    HAL_Delay(1);
    /* PDWN拉高→唤醒 */
    ADS1256_PDWN_HIGH();
    HAL_Delay(100);

    /* 发送RESET命令确保寄存器复位 */
    ADS1256_CS_LOW();
    ADS1256_SPI_RW(ADS1256_CMD_RESET);
    ADS1256_CS_HIGH();
    HAL_Delay(100);
}

void ADS1256_Init(void)
{
    /* CS默认拉高 */
    ADS1256_CS_HIGH();
    ADS1256_PDWN_HIGH();

    /* 硬件复位 */
    ADS1256_Reset();

    /* 等待DRDY就绪 */
    ADS1256_WaitDRDY();

    /* 第一次自校准 */
    ADS1256_CS_LOW();
    ADS1256_SPI_RW(ADS1256_CMD_SELFCAL);
    ADS1256_CS_HIGH();
    ADS1256_WaitDRDY();

    /* 配置寄存器 (官方序列) */
    ADS1256_WREG(ADS1256_STATUS, 0x06);    /* 高位在前、BUFEN=1 */
    ADS1256_WREG(ADS1256_ADCON, ADS1256_CFG_PGA);     /* PGA */
    ADS1256_WREG(ADS1256_DRATE, ADS1256_CFG_DRATE);   /* 采样率 */
    ADS1256_WREG(ADS1256_IO, 0x00);        /* IO全部输出低 */

    /* 第二次自校准 (配置完后校准保证精度) */
    ADS1256_CS_LOW();
    ADS1256_SPI_RW(ADS1256_CMD_SELFCAL);
    ADS1256_CS_HIGH();
    ADS1256_WaitDRDY();
}

int32_t ADS1256_ReadData(void)
{
    uint32_t sum = 0;

    /* 等DRDY下降沿: 数据就绪 */
    if (!ADS1256_WaitDRDY())
        return 0;  /* 超时 */

    ADS1256_CS_LOW();
    ADS1256_SPI_RW(ADS1256_CMD_RDATA);
    sum  = (uint32_t)ADS1256_SPI_RW(0xFF) << 16;
    sum |= (uint32_t)ADS1256_SPI_RW(0xFF) << 8;
    sum |= (uint32_t)ADS1256_SPI_RW(0xFF);
    ADS1256_CS_HIGH();

    /* 24位有符号扩展 */
    if (sum > 0x7FFFFF)
    {
        sum -= 0x1000000;
    }
    return (int32_t)sum;
}

/**
 * @brief  切换通道并读取数据 (单CS周期, 与F103参考代码一致)
 * @note   时序: WREG(MUX) → CS_LOW → SYNC → WAKEUP → RDATA → 读3字节 → CS_HIGH
 *         与F103参考代码相同的单CS周期模式
 */
int32_t ADS1256_ReadChannel(uint8_t ch)
{
    uint32_t sum = 0;

    /* 等DRDY: 上一次转换完成 */
    while (ADS1256_DRDY_READ() == GPIO_PIN_SET);

    /* 写MUX寄存器切换通道 */
    ADS1256_CS_LOW();
    while (ADS1256_DRDY_READ() == GPIO_PIN_SET);
    ADS1256_SPI_RW(ADS1256_CMD_WREG | (ADS1256_MUX & 0x0F));
    ADS1256_SPI_RW(0x00);
    ADS1256_SPI_RW(ch);
    ADS1256_CS_HIGH();

    /* 单CS周期: SYNC → WAKEUP → RDATA → 读数据 */
    ADS1256_CS_LOW();
    ADS1256_SPI_RW(ADS1256_CMD_SYNC);
    ADS1256_SPI_RW(ADS1256_CMD_WAKEUP);
    ADS1256_SPI_RW(ADS1256_CMD_RDATA);
    sum  = (uint32_t)ADS1256_SPI_RW(0xFF) << 16;
    sum |= (uint32_t)ADS1256_SPI_RW(0xFF) << 8;
    sum |= (uint32_t)ADS1256_SPI_RW(0xFF);
    ADS1256_CS_HIGH();

    /* 24位有符号扩展 */
    if (sum > 0x7FFFFF)
    {
        sum -= 0x1000000;
    }
    return (int32_t)sum;
}

void ADS1256_SetChannel(uint8_t ch)
{
    /* 写MUX寄存器切换通道 */
    ADS1256_WREG(ADS1256_MUX, ch);

    /* SYNC→WAKEUP 启动一次新转换 */
    ADS1256_CS_LOW();
    ADS1256_SPI_RW(ADS1256_CMD_SYNC);
    ADS1256_SPI_RW(ADS1256_CMD_WAKEUP);
    ADS1256_CS_HIGH();

    /* 清DRDY标志, 等待新转换完成 */
    ads1256_drdy_flag = 0;
}

void ADS1256_SetDataRate(uint8_t drate)
{
    ADS1256_WREG(ADS1256_DRATE, drate);
}

void ADS1256_SetPGA(uint8_t gain)
{
    ADS1256_WREG(ADS1256_ADCON, gain);
}

double ADS1256_RawToVoltage(int32_t raw, double vref, double pga_gain)
{
    /* V = raw * (2 * Vref) / (PGA * 2^23) */
    return (double)raw * (2.0 * vref) / (pga_gain * 8388608.0);
}

/* ==================== DRDY中断回调 ==================== */
/**
 * @brief  HAL GPIO EXTI回调 - 在stm32h7xx_it.c的HAL_GPIO_EXTI_IRQHandler中调用
 * @note   PD2下降沿触发: ADS1256 DRDY低电平=数据就绪
 *         此函数放在ads1256.c中, 和驱动逻辑在一起
 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == ADS1256_DRDY_PIN)
    {
        ads1256_drdy_flag = 1;
    }
}
