"""
生成反馈控制器训练数据
模拟 AD9959 幅度 → 恒流源输出电流 的物理关系，加上噪声和非线性
"""

import numpy as np
import pandas as pd

# ========== 系统物理参数 ==========
R_SAMPLE = 10.0          # 采样电阻 (Ω)
AMP_MIN, AMP_MAX = 1, 1023
DAC_FULLSCALE_mA = 20.0  # AD9959 幅度=1023 时对应的满量程电流 (mA)
# 实际关系不是完全线性的，加入二次项模拟非线性
NONLINEARITY = 0.15       # 非线性系数 (0=纯线性)

np.random.seed(42)


def amp_to_current(amp, load_impedance_factor=1.0):
    """将 AD9959 幅度字转换为输出电流 (mA)

    amp: 0-1023
    load_impedance_factor: 模拟不同负载, 1.0=标称负载, >1=轻载, <1=重载
    """
    # 基础线性关系
    amp_norm = amp / AMP_MAX
    # 加入轻微非线性 (实际 DAC + 恒流源的非理想特性)
    linear_part = amp_norm * DAC_FULLSCALE_mA
    nonlinear_part = NONLINEARITY * (amp_norm ** 2) * DAC_FULLSCALE_mA * 0.3
    current = (linear_part + nonlinear_part) * load_impedance_factor
    return current


def compute_ideal_adjustment(error_mA, current_amp):
    """
    计算理想幅度调整量

    核心思想：偏差大时多调，偏差小时少调或不调
    同时考虑当前幅度位置（幅度很大时调同样步数产生的电流变化更大）
    """
    # 基于当前幅度估算每步对应的电流变化量 (mA/step)
    # 满量程 20mA / 1023步 ≈ 0.02mA/步
    step_sensitivity = DAC_FULLSCALE_mA / AMP_MAX  # ~0.02 mA/step

    # 死区: 偏差在 0.15mA 以内不调
    if abs(error_mA) < 0.15:
        return 0.0

    # PID 风格的理想调整:
    # P 项: 比例响应
    p_gain = 1.0 / step_sensitivity  # 约 50 step/mA
    ideal_steps = error_mA * p_gain

    # 加入阻尼 (避免超调): 保守系数 0.6
    ideal_steps *= 0.6

    # 限幅
    return np.clip(ideal_steps, -100, 100)


def generate_samples(n_samples=5000):
    """生成训练样本"""
    data = []

    for _ in range(n_samples):
        # 随机目标电流 (覆盖你设备支持的范围)
        target_mA = np.random.uniform(0.5, 15.0)

        # 随机当前幅度
        current_amp = np.random.randint(AMP_MIN, AMP_MAX + 1)

        # 随机负载变化因子 (±20%)
        load_factor = np.random.uniform(0.8, 1.2)

        # 计算当前实际电流
        measured_mA = amp_to_current(current_amp, load_factor)

        # 加入测量噪声 (±0.5% of ADC range)
        measured_mA += np.random.normal(0, 0.02)
        measured_mA = max(0, measured_mA)

        # 计算误差
        error_mA = target_mA - measured_mA

        # 最近一次误差 (模拟历史，这里用当前误差加小扰动)
        prev_error_mA = error_mA + np.random.normal(0, 0.05)

        # 计算理想调整量
        ideal_adjustment = compute_ideal_adjustment(error_mA, current_amp)

        # 确保调整后不越界
        new_amp = current_amp + ideal_adjustment
        if new_amp < AMP_MIN:
            ideal_adjustment = AMP_MIN - current_amp
        elif new_amp > AMP_MAX:
            ideal_adjustment = AMP_MAX - current_amp

        # 量化到整数步 (模拟实际离散控制)
        ideal_adjustment = np.round(ideal_adjustment)

        data.append({
            'target_mA': target_mA,
            'measured_mA': measured_mA,
            'error_mA': error_mA,
            'prev_error_mA': prev_error_mA,
            'current_amp': current_amp,
            'adjustment': ideal_adjustment,
        })

    return pd.DataFrame(data)


if __name__ == '__main__':
    df = generate_samples(5000)

    # 看看数据分布
    print(f"生成了 {len(df)} 条样本")
    print(f"\n调整量分布:")
    print(df['adjustment'].describe())
    print(f"\n非零调整样本: {(df['adjustment'] != 0).sum()} ({(df['adjustment'] != 0).sum()/len(df)*100:.1f}%)")
    print(f"零调整样本 (死区内): {(df['adjustment'] == 0).sum()}")

    # 保存
    df.to_csv('training_data.csv', index=False)
    print("\n已保存到 training_data.csv")
