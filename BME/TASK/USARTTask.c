/**
  * @file    USARTTask.c
  * @brief   USART任务模块实现 - 状态机驱动的串口收发与命令处理
  * @note    支持四通道AD9959参数控制
  */

#include "USARTTask.h"
#include "AD9959Task.h"
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>

/* 内部变量 ----------------------------------------------------------------*/
static UART_HandleTypeDef *s_huart = NULL;          /* UART句柄 */
static USART_State_t       s_state = USART_STATE_IDLE;

static uint8_t  s_rx_byte;                          /* 单字节接收缓冲 */
static uint8_t  s_cmd_buf[USART_TASK_CMD_BUF_SIZE]; /* 命令行缓冲 */
static uint16_t s_cmd_len = 0;                      /* 当前命令长度 */

static char     s_tx_buf[USART_TASK_TX_BUF_SIZE];   /* 格式化发送缓冲 */

/* 调试计数器 */
static uint32_t s_rx_count  = 0;
static uint32_t s_cmd_count = 0;

/* 状态名称表 */
static const char *s_state_names[] = {
    "IDLE",
    "RECEIVING",
    "CMD_READY",
    "SENDING",
    "ERROR"
};

/* 内部命令处理函数 --------------------------------------------------------*/
static void USARTTask_ProcessCommand(const uint8_t *cmd, uint16_t len);
static void PrintStatus(void);
static void PrintHelp(void);

/* 接口实现 ----------------------------------------------------------------*/

void USARTTask_Init(UART_HandleTypeDef *huart)
{
    s_huart = huart;
    s_state = USART_STATE_IDLE;
    s_cmd_len = 0;
    s_rx_count = 0;
    s_cmd_count = 0;

    /* 启动中断接收 */
    HAL_UART_Receive_IT(s_huart, &s_rx_byte, 1);
}

void USARTTask_Process(void)
{
    if (s_huart == NULL)
        return;

    switch (s_state)
    {
    case USART_STATE_IDLE:
    case USART_STATE_RECEIVING:
        /* 接收在中断中进行 */
        break;

    case USART_STATE_CMD_READY:
        /* 处理命令 */
        USARTTask_ProcessCommand(s_cmd_buf, s_cmd_len);
        s_cmd_count++;
        s_cmd_len = 0;
        s_state = USART_STATE_IDLE;
        break;

    case USART_STATE_SENDING:
        s_state = USART_STATE_IDLE;
        break;

    case USART_STATE_ERROR:
        s_cmd_len = 0;
        s_state = USART_STATE_IDLE;
        break;

    default:
        s_state = USART_STATE_IDLE;
        break;
    }
}

void USARTTask_SendString(const char *str)
{
    if (s_huart == NULL || str == NULL)
        return;

    HAL_UART_Transmit(s_huart, (uint8_t *)str, strlen(str), HAL_MAX_DELAY);
}

void USARTTask_Printf(const char *fmt, ...)
{
    if (s_huart == NULL || fmt == NULL)
        return;

    va_list args;
    va_start(args, fmt);
    vsnprintf(s_tx_buf, sizeof(s_tx_buf), fmt, args);
    va_end(args);

    HAL_UART_Transmit(s_huart, (uint8_t *)s_tx_buf, strlen(s_tx_buf), HAL_MAX_DELAY);
}

USART_State_t USARTTask_GetState(void)
{
    return s_state;
}

const char* USARTTask_GetStateString(void)
{
    if (s_state <= USART_STATE_ERROR)
        return s_state_names[s_state];
    return "UNKNOWN";
}

uint32_t USARTTask_GetRxCount(void)
{
    return s_rx_count;
}

uint32_t USARTTask_GetCmdCount(void)
{
    return s_cmd_count;
}

/* 启动信息 ----------------------------------------------------------------*/

void USARTTask_PrintStartupInfo(void)
{
    USARTTask_SendString("\r\n");
    USARTTask_SendString("========================================\r\n");
    USARTTask_SendString("  AD9959 DDS 4-Channel Signal Generator\r\n");
    USARTTask_SendString("  STM32H743 - TI Brain Stimulation\r\n");
    USARTTask_SendString("  CH0(1kHz)+CH1(1.01kHz) -> Output1 (10Hz beat)\r\n");
    USARTTask_SendString("  CH2(2kHz)+CH3(2.01kHz) -> Output2 (10Hz beat)\r\n");
    USARTTask_SendString("========================================\r\n");
    USARTTask_Printf("  AD9959 State: %s\r\n", AD9959Task_GetStateString());
    USARTTask_SendString("Type HELP? for available commands.\r\n\r\n");
    PrintStatus();
}

/* 状态打印 ----------------------------------------------------------------*/

static void PrintStatus(void)
{
    const AD9959_ChannelInfo_t *ch0 = AD9959Task_GetChannelInfo(AD9959_TASK_CH0);
    const AD9959_ChannelInfo_t *ch1 = AD9959Task_GetChannelInfo(AD9959_TASK_CH1);
    const AD9959_ChannelInfo_t *ch2 = AD9959Task_GetChannelInfo(AD9959_TASK_CH2);
    const AD9959_ChannelInfo_t *ch3 = AD9959Task_GetChannelInfo(AD9959_TASK_CH3);

    USARTTask_SendString("--- AD9959 Status (4CH) ---\r\n");

    if (ch0)
        USARTTask_Printf("CH0: Freq=%lu Hz (%.3f MHz), Amp=%u/1023, Phase=%.1f deg\r\n",
                         (unsigned long)ch0->freq, ch0->freq / 1000000.0,
                         ch0->amplitude, ch0->phase);
    if (ch1)
        USARTTask_Printf("CH1: Freq=%lu Hz (%.3f MHz), Amp=%u/1023, Phase=%.1f deg\r\n",
                         (unsigned long)ch1->freq, ch1->freq / 1000000.0,
                         ch1->amplitude, ch1->phase);
    if (ch2)
        USARTTask_Printf("CH2: Freq=%lu Hz (%.3f MHz), Amp=%u/1023, Phase=%.1f deg\r\n",
                         (unsigned long)ch2->freq, ch2->freq / 1000000.0,
                         ch2->amplitude, ch2->phase);
    if (ch3)
        USARTTask_Printf("CH3: Freq=%lu Hz (%.3f MHz), Amp=%u/1023, Phase=%.1f deg\r\n",
                         (unsigned long)ch3->freq, ch3->freq / 1000000.0,
                         ch3->amplitude, ch3->phase);

    if (ch0 && ch1)
        USARTTask_Printf("Output1 beat: %lu Hz (%.3f kHz)\r\n",
                         (unsigned long)((ch0->freq > ch1->freq) ? (ch0->freq - ch1->freq) : (ch1->freq - ch0->freq)),
                         ((ch0->freq > ch1->freq) ? (ch0->freq - ch1->freq) : (ch1->freq - ch0->freq)) / 1000.0);
    if (ch2 && ch3)
        USARTTask_Printf("Output2 beat: %lu Hz (%.3f kHz)\r\n",
                         (unsigned long)((ch2->freq > ch3->freq) ? (ch2->freq - ch3->freq) : (ch3->freq - ch2->freq)),
                         ((ch2->freq > ch3->freq) ? (ch2->freq - ch3->freq) : (ch3->freq - ch2->freq)) / 1000.0);

    USARTTask_Printf("AD9959 State: %s, Updates: %lu\r\n",
                     AD9959Task_GetStateString(),
                     (unsigned long)AD9959Task_GetUpdateCount());
    USARTTask_Printf("USART State: %s, Rx: %lu, Cmds: %lu\r\n",
                     USARTTask_GetStateString(),
                     (unsigned long)USARTTask_GetRxCount(),
                     (unsigned long)USARTTask_GetCmdCount());
    USARTTask_SendString("---------------------------\r\n");
}

/* 帮助信息 ----------------------------------------------------------------*/

static void PrintHelp(void)
{
    USARTTask_SendString("--- Available Commands ---\r\n");
    USARTTask_SendString("FREQ:<ch>,<freq_hz>       Set frequency (ch=0/1/2/3, unit: Hz)\r\n");
    USARTTask_SendString("AMP:<ch>,<amplitude>      Set amplitude (ch=0/1/2/3, 0-1023)\r\n");
    USARTTask_SendString("PHASE:<ch>,<degree>       Set phase (ch=0/1/2/3, 0-360)\r\n");
    USARTTask_SendString("STATUS?                   Query current status\r\n");
    USARTTask_SendString("RESET                     Reset AD9959 hardware\r\n");
    USARTTask_SendString("DEBUG                     Print detailed debug info\r\n");
    USARTTask_SendString("HELP?                     Show this help\r\n");
    USARTTask_SendString("\r\n");
    USARTTask_SendString("Channel mapping:\r\n");
    USARTTask_SendString("  CH0 + CH1 -> Output1 (interference)\r\n");
    USARTTask_SendString("  CH2 + CH3 -> Output2 (interference)\r\n");
    USARTTask_SendString("\r\n");
    USARTTask_SendString("Examples:\r\n");
    USARTTask_SendString("  FREQ:0,1000        Set CH0 to 1kHz\r\n");
    USARTTask_SendString("  FREQ:1,1010        Set CH1 to 1.01kHz (10Hz beat)\r\n");
    USARTTask_SendString("  AMP:0,1023         Set CH0 amplitude to max\r\n");
    USARTTask_SendString("  PHASE:2,90.0       Set CH2 phase to 90 deg\r\n");
    USARTTask_SendString("--------------------------\r\n");
}

/* 命令处理 ----------------------------------------------------------------*/

static void USARTTask_ProcessCommand(const uint8_t *cmd, uint16_t len)
{
    uint8_t ch;
    uint32_t freq;
    uint16_t amp;
    double phase;
    char *p1, *p2;
    uint8_t result;

    /* 跳过前导空白 */
    while (*cmd == ' ' || *cmd == '\t') { cmd++; len--; }
    if (len == 0) return;

    /* === STATUS? === */
    if (strncmp((char *)cmd, "STATUS?", 7) == 0)
    {
        PrintStatus();
        return;
    }

    /* === HELP? === */
    if (strncmp((char *)cmd, "HELP?", 5) == 0)
    {
        PrintHelp();
        return;
    }

    /* === RESET === */
    if (strncmp((char *)cmd, "RESET", 5) == 0)
    {
        USARTTask_SendString("OK:Resetting AD9959...\r\n");
        AD9959Task_Reset();
        while (AD9959Task_GetState() != AD9959_STATE_IDLE)
        {
            AD9959Task_Process();
        }
        USARTTask_SendString("OK:AD9959 reset complete.\r\n");
        PrintStatus();
        return;
    }

    /* === FREQ:ch,freq === */
    if (strncmp((char *)cmd, "FREQ:", 5) == 0)
    {
        p1 = (char *)cmd + 5;
        ch = (uint8_t)atoi(p1);
        p2 = strchr(p1, ',');
        if (p2 == NULL)
        {
            USARTTask_SendString("ERR:Invalid format. Use FREQ:<0/1/2/3>,<freq_hz>\r\n");
            return;
        }
        freq = (uint32_t)strtoul(p2 + 1, NULL, 10);
        result = AD9959Task_SetFreq(ch, freq);
        if (result != AD9959_ERR_NONE)
        {
            USARTTask_Printf("ERR:%s (code %u)\r\n",
                             (result == AD9959_ERR_INVALID_CH) ? "Invalid channel (0-3)" :
                             (result == AD9959_ERR_FREQ_RANGE) ? "Freq out of range (1~250MHz)" :
                             "Unknown error", result);
            return;
        }
        USARTTask_Printf("OK:CH%u Freq=%lu Hz (%.3f MHz)\r\n",
                         ch, (unsigned long)freq, freq / 1000000.0);
        return;
    }

    /* === AMP:ch,amp === */
    if (strncmp((char *)cmd, "AMP:", 4) == 0)
    {
        p1 = (char *)cmd + 4;
        ch = (uint8_t)atoi(p1);
        p2 = strchr(p1, ',');
        if (p2 == NULL)
        {
            USARTTask_SendString("ERR:Invalid format. Use AMP:<0/1/2/3>,<0-1023>\r\n");
            return;
        }
        amp = (uint16_t)atoi(p2 + 1);
        result = AD9959Task_SetAmplitude(ch, amp);
        if (result != AD9959_ERR_NONE)
        {
            USARTTask_Printf("ERR:%s (code %u)\r\n",
                             (result == AD9959_ERR_INVALID_CH) ? "Invalid channel (0-3)" :
                             (result == AD9959_ERR_AMP_RANGE) ? "Amplitude out of range (0-1023)" :
                             "Unknown error", result);
            return;
        }
        USARTTask_Printf("OK:CH%u Amplitude=%u/1023\r\n", ch, amp);
        return;
    }

    /* === PHASE:ch,phase === */
    if (strncmp((char *)cmd, "PHASE:", 6) == 0)
    {
        p1 = (char *)cmd + 6;
        ch = (uint8_t)atoi(p1);
        p2 = strchr(p1, ',');
        if (p2 == NULL)
        {
            USARTTask_SendString("ERR:Invalid format. Use PHASE:<0/1/2/3>,<0-360>\r\n");
            return;
        }
        phase = atof(p2 + 1);
        result = AD9959Task_SetPhase(ch, phase);
        if (result != AD9959_ERR_NONE)
        {
            USARTTask_Printf("ERR:%s (code %u)\r\n",
                             (result == AD9959_ERR_INVALID_CH) ? "Invalid channel (0-3)" :
                             (result == AD9959_ERR_PHASE_RANGE) ? "Phase out of range (0-360)" :
                             "Unknown error", result);
            return;
        }
        USARTTask_Printf("OK:CH%u Phase=%.1f deg\r\n", ch, phase);
        return;
    }

    /* === DEBUG - 打印详细调试信息 === */
    if (strncmp((char *)cmd, "DEBUG", 5) == 0)
    {
        GPIO_PinState sclk, sdio, cs, ioup, rst;

        sclk = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_7);
        sdio = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_8);
        cs   = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_9);
        ioup = HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_12);
        rst  = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_4);

        USARTTask_SendString("--- Debug Info ---\r\n");
        USARTTask_Printf("GPIO: SCLK=%d SDIO=%d CS=%d IOUP=%d RST=%d\r\n",
                         sclk, sdio, cs, ioup, rst);
        USARTTask_Printf("AD9959 State: %s, Error: %d\r\n",
                         AD9959Task_GetStateString(), AD9959Task_GetError());
        USARTTask_Printf("Updates: %lu\r\n",
                         (unsigned long)AD9959Task_GetUpdateCount());
        PrintStatus();
        return;
    }

    /* 未知命令 */
    USARTTask_SendString("ERR:Unknown command. Type HELP? for available commands.\r\n");
}

/* UART接收完成回调(由HAL中断调用) -----------------------------------------*/
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance != USART1)
        return;

    s_rx_count++;
    uint8_t ch = s_rx_byte;

    /* 如果上一条命令还没处理,丢弃 */
    if (s_state == USART_STATE_CMD_READY)
    {
        HAL_UART_Receive_IT(s_huart, &s_rx_byte, 1);
        return;
    }

    if (ch == '\n')
    {
        /* 去除可能的 '\r' */
        if (s_cmd_len > 0 && s_cmd_buf[s_cmd_len - 1] == '\r')
            s_cmd_len--;

        if (s_cmd_len > 0)
        {
            s_cmd_buf[s_cmd_len] = '\0';
            s_state = USART_STATE_CMD_READY;
        }
    }
    else
    {
        if (s_cmd_len < USART_TASK_CMD_BUF_SIZE - 1)
        {
            s_cmd_buf[s_cmd_len++] = ch;
            s_state = USART_STATE_RECEIVING;
        }
        else
        {
            /* 缓冲溢出,重置 */
            s_cmd_len = 0;
            s_state = USART_STATE_ERROR;
        }
    }

    /* 继续接收 */
    HAL_UART_Receive_IT(s_huart, &s_rx_byte, 1);
}
