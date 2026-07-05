/**
 * @file    ai_feedback.h
 * @brief   微型神经网络反馈控制器
 * @note    替代原死区±1步法, 根据偏差大小直接输出最优调整量
 *          模型: 4输入→8→4→1输出, 81参数, ~350字节Flash
 *          训练: Python TensorFlow → 权重导出为C数组
 *          STM32H743 上推理 < 5μs
 */

#ifndef __AI_FEEDBACK_H
#define __AI_FEEDBACK_H

#include <stdint.h>

/**
 * @brief  初始化AI反馈控制器 (目前为空, 权重已编译进代码)
 */
void AI_Feedback_Init(void);

/**
 * @brief  神经网络推理: 给定当前状态, 输出最优幅度调整量
 * @param  target_mA:   目标电流 (mA), 来自 g_stim_elec_mA
 * @param  measured_mA: 实测电流 (mA), 来自ADS1256峰值平均
 * @param  current_amp: 当前AD9959幅度值 (1~1023)
 * @retval 建议的幅度调整量 (整数步数, 可为负)
 *         返回0表示当前在死区内, 无需调整
 *         正值: 需要增加幅度  负值: 需要减小幅度
 *
 * @note   调用方负责限幅到 1~1023
 * @note   此函数纯数学计算, 无副作用, 可随时调用
 */
int8_t AI_Feedback_Predict(float target_mA, float measured_mA, uint16_t current_amp);

#endif /* __AI_FEEDBACK_H */
