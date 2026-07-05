/**
  * @file    USARTTask.h
  * @brief   USART任务模块 - 状态机驱动的串口收发与命令处理
  * @note    提供中断接收、命令解析、格式化发送接口
  */

#ifndef __USART_TASK_H
#define __USART_TASK_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32h7xx_hal.h"
#include <stdint.h>

/* 配置宏 ------------------------------------------------------------------*/
#define USART_TASK_RX_BUF_SIZE     128
#define USART_TASK_TX_BUF_SIZE     256
#define USART_TASK_CMD_BUF_SIZE    128

/* 状态枚举 ----------------------------------------------------------------*/
typedef enum {
    USART_STATE_IDLE = 0,       /* 空闲,等待接收 */
    USART_STATE_RECEIVING,      /* 正在接收字节 */
    USART_STATE_CMD_READY,      /* 命令就绪,待处理 */
    USART_STATE_SENDING,        /* 正在发送 */
    USART_STATE_ERROR           /* 错误状态 */
} USART_State_t;

/* 接口函数 ----------------------------------------------------------------*/

/**
  * @brief  初始化USART任务
  * @param  huart: UART句柄指针
  * @retval None
  */
void USARTTask_Init(UART_HandleTypeDef *huart);

/**
  * @brief  USART任务状态机(主循环调用)
  * @retval None
  */
void USARTTask_Process(void);

/**
  * @brief  发送字符串(阻塞)
  * @param  str: 以'\0'结尾的字符串
  * @retval None
  */
void USARTTask_SendString(const char *str);

/**
  * @brief  格式化发送(阻塞)
  * @param  fmt: printf格式字符串
  * @retval None
  */
void USARTTask_Printf(const char *fmt, ...);

/**
  * @brief  获取当前状态
  * @retval USART_State_t 状态值
  */
USART_State_t USARTTask_GetState(void);

/**
  * @brief  获取状态描述字符串(调试用)
  * @retval 状态名称字符串
  */
const char* USARTTask_GetStateString(void);

/**
  * @brief  获取已接收字节计数(调试用)
  * @retval 累计接收字节数
  */
uint32_t USARTTask_GetRxCount(void);

/**
  * @brief  获取已处理命令计数(调试用)
  * @retval 累计处理命令数
  */
uint32_t USARTTask_GetCmdCount(void);

/**
  * @brief  打印启动信息
  * @retval None
  */
void USARTTask_PrintStartupInfo(void);

/**
  * @brief  打印当前AD9959四通道状态
  * @retval None
  */
void USARTTask_PrintStatus(void);

/**
  * @brief  打印帮助信息
  * @retval None
  */
void USARTTask_PrintHelp(void);

#ifdef __cplusplus
}
#endif

#endif /* __USART_TASK_H */
