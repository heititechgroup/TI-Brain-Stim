"""
训练微型神经网络替代反馈控制器的死区逻辑

网络结构: 4输入 → 8 → 4 → 1输出 (回归)
输入: [target_mA, measured_mA, error_mA, current_amp_normalized]
输出: [amplitude_adjustment]  (连续的步进值, STM32上取整即可)

模型大小: ~400 参数, ~1.5KB Flash, <100B RAM
在 STM32H743 @ 400MHz 上推理时间: <5μs
"""

import numpy as np
import pandas as pd
from sklearn.model_selection import train_test_split
from sklearn.preprocessing import StandardScaler
import tensorflow as tf

# ========== 加载数据 ==========
df = pd.read_csv('training_data_real.csv')  # 用真实数据训练
print(f"加载 {len(df)} 条样本")

# ========== 准备特征和标签 ==========
# 输入特征 (4个)
features = df[['target_mA', 'measured_mA', 'error_mA', 'current_amp']].values
# 标签: 调整量
labels = df['adjustment'].values.reshape(-1, 1)

# 归一化
scaler_x = StandardScaler()
scaler_y = StandardScaler()

features_scaled = scaler_x.fit_transform(features)
labels_scaled = scaler_y.fit_transform(labels)

# 记下缩放参数, 后面要写入 STM32
print(f"\n归一化参数 (需写入 STM32):")
print(f"  X mean: {scaler_x.mean_}")
print(f"  X scale: {scaler_x.scale_}")
print(f"  Y mean: {scaler_y.mean_[0]:.4f}")
print(f"  Y scale: {scaler_y.scale_[0]:.4f}")

# ========== 划分训练/测试集 ==========
X_train, X_test, y_train, y_test = train_test_split(
    features_scaled, labels_scaled, test_size=0.2, random_state=42
)

# ========== 构建微型网络 ==========
model = tf.keras.Sequential([
    tf.keras.layers.Input(shape=(4,)),
    tf.keras.layers.Dense(8, activation='relu'),
    tf.keras.layers.Dense(4, activation='relu'),
    tf.keras.layers.Dense(1, activation='linear'),  # 回归输出
])

model.compile(
    optimizer=tf.keras.optimizers.Adam(learning_rate=0.001),
    loss='mse',
    metrics=['mae'],
)

model.summary()

# ========== 训练 ==========
history = model.fit(
    X_train, y_train,
    validation_data=(X_test, y_test),
    epochs=50,
    batch_size=32,
    verbose=1,
)

# ========== 评估 ==========
loss, mae = model.evaluate(X_test, y_test, verbose=0)
print(f"\n测试集 MAE (归一化): {mae:.4f}")

# 还原到实际物理值看误差
y_pred_scaled = model.predict(X_test)
y_pred = scaler_y.inverse_transform(y_pred_scaled)
y_true = scaler_y.inverse_transform(y_test)

# 只看调整量的平均绝对误差
adjustment_mae = np.mean(np.abs(y_pred - y_true))
print(f"调整量 MAE (实际步数): {adjustment_mae:.2f} steps")
print(f"调整量 RMSE (实际步数): {np.sqrt(np.mean((y_pred - y_true)**2)):.2f} steps")

# 对比：如果用传统 ±1 死区法
# 在所有需要调整的样本上算误差
need_adjust = np.abs(y_true) > 1.0
if need_adjust.sum() > 0:
    bangbang_error = np.mean(np.abs(y_true[need_adjust] - np.sign(y_true[need_adjust])))
    ai_error = np.mean(np.abs(y_true[need_adjust] - y_pred[need_adjust]))
    print(f"\n===== 对比 (仅在需要调整的样本上) =====")
    print(f"传统 ±1 法 平均误差: {bangbang_error:.2f} steps")
    print(f"神经网络  平均误差: {ai_error:.2f} steps")
    print(f"改进: {(1 - ai_error/bangbang_error)*100:.1f}%")

# ========== 保存模型 (多种格式) ==========

# 格式1: SavedModel (Cube.AI 可直接导入)
model.save('feedback_controller_model')
print("\n模型已保存到 feedback_controller_model/")

# 格式2: H5 (备用)
model.save('feedback_controller.h5')
print("模型已保存到 feedback_controller.h5")

# ========== 导出归一化参数 ==========
np.savez('scaler_params.npz',
         x_mean=scaler_x.mean_,
         x_scale=scaler_x.scale_,
         y_mean=scaler_y.mean_,
         y_scale=scaler_y.scale_)
print("归一化参数已保存到 scaler_params.npz")

# ========== 导出为纯C数组 (备用, 不用Cube.AI时可手写推理) ==========
def export_weights_to_c(model, filename='model_weights.h'):
    """将 Keras 权重导出为 C 数组"""
    weights = model.get_weights()
    with open(filename, 'w') as f:
        f.write('// 自动生成的神经网络权重\n')
        f.write('// 层1: Dense(4→8) weights + bias\n')
        f.write(f'static const float layer1_weights[8][4] = {{\n')
        for row in weights[0].T:  # Keras: (4,8), C: (8,4)
            vals = ', '.join([f'{v:.8f}f' for v in row])
            f.write(f'    {{{vals}}},\n')
        f.write('};\n\n')
        f.write(f'static const float layer1_bias[8] = {{{", ".join([f"{v:.8f}f" for v in weights[1]])}}};\n\n')

        f.write('// 层2: Dense(8→4) weights + bias\n')
        f.write(f'static const float layer2_weights[4][8] = {{\n')
        for row in weights[2].T:
            vals = ', '.join([f'{v:.8f}f' for v in row])
            f.write(f'    {{{vals}}},\n')
        f.write('};\n\n')
        f.write(f'static const float layer2_bias[4] = {{{", ".join([f"{v:.8f}f" for v in weights[3]])}}};\n\n')

        f.write('// 层3: Dense(4→1) weights + bias\n')
        f.write(f'static const float layer3_weights[1][4] = {{\n')
        for row in weights[4].T:
            vals = ', '.join([f'{v:.8f}f' for v in row])
            f.write(f'    {{{vals}}},\n')
        f.write('};\n\n')
        f.write(f'static const float layer3_bias = {weights[5][0]:.8f}f;\n')

    print(f"C 权重已导出到 {filename}")


export_weights_to_c(model)
