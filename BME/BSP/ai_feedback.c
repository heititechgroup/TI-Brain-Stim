/**
 * @file    ai_feedback.c
 * @brief   微型神经网络推理实现
 * @note    4输入→8→4→1, 纯C矩阵运算, 无依赖
 *          权重来自 ai_training/train_model.py 训练导出
 *
 *  归一化参数 (来自训练集的 StandardScaler):
 *    X mean:  [ 7.6125,  10.2591,  -2.6466,  508.53 ]
 *    X scale: [ 4.1947,   6.2275,   7.4962,  296.28 ]
 *    Y mean:  -23.3766
 *    Y scale:  85.6474
 */

#include "ai_feedback.h"
#include <math.h>   /* fmaxf */
#include <string.h> /* memset */

/* ==================== 网络权重 (训练导出) ==================== */

/* 层1: Dense(4→8) weights[8][4] + bias[8] */
static const float s_w1[8][4] = {
    {0.01851022f, 0.10243161f, 0.33230159f, -0.48076454f},
    {-0.42802015f, 0.03153785f, 0.28296322f, 0.79982698f},
    {0.37066528f, 0.55002612f, 0.54635829f, 0.62958872f},
    {0.68411714f, -0.14931138f, 0.62422842f, -0.03710538f},
    {0.42899033f, 0.04854569f, -0.26467800f, 0.43269998f},
    {-0.26702675f, 0.58688468f, 0.15275927f, 0.64523876f},
    {0.54202676f, 0.84685230f, -0.11446919f, 0.61728537f},
    {-0.44680715f, -0.64228100f, -0.30201012f, -0.72244316f},
};
static const float s_b1[8] = {-0.18063092f, 0.56176192f, 0.42158324f, 0.60016114f, 1.01018608f, 0.27827457f, 0.58470827f, -1.03652620f};

/* 层2: Dense(8→4) weights[4][8] + bias[4] */
static const float s_w2[4][8] = {
    {-0.58671987f, 0.55088121f, -0.39745834f, 0.02317400f, 0.66599643f, -0.44931588f, -0.09391014f, -0.79785371f},
    {-0.76858044f, -0.41575548f, -0.04058225f, -0.13163117f, 1.22514391f, -0.50207138f, -0.14038704f, -0.66249323f},
    {-0.35207093f, 0.70461804f, 0.65764207f, 0.17830050f, -0.23093230f, 0.16807319f, 0.39286533f, -0.40545353f},
    {0.44866225f, -0.42109984f, 0.17453682f, -0.26082286f, 0.87307143f, 0.29823494f, 0.03256273f, -0.57253128f},
};
static const float s_b2[4] = {0.17736535f, 0.74931610f, 0.31301674f, 0.66597486f};

/* 层3: Dense(4→1) weights[1][4] + bias */
static const float s_w3[1][4] = {
    {1.71186173f, -1.89756238f, 0.65652287f, -0.76665348f},
};
static const float s_b3 = 0.76145798f;

/* ==================== 归一化参数 ==================== */
/* 输入归一化: x_norm = (x_raw - mean) / scale */
#define NORM_TARGET_MEAN 2.36480331f
#define NORM_TARGET_SCALE 1.22490686f
#define NORM_MEAS_MEAN 3.01850447f
#define NORM_MEAS_SCALE 0.77463557f
#define NORM_ERROR_MEAN (-0.65370115f)
#define NORM_ERROR_SCALE 0.48911757f
#define NORM_AMP_MEAN 274.58333333f
#define NORM_AMP_SCALE 222.65703926f

/* 输出反归一化: y_raw = y_norm * scale + mean */
#define DENORM_Y_SCALE 27.5629f
#define DENORM_Y_MEAN (-24.0776f)

/* ==================== 推理实现 ==================== */

/* ReLU激活 */
static inline float relu(float x)
{
    return (x > 0.0f) ? x : 0.0f;
}

/* 全连接层: out = relu(W * in + b) */
static void dense(const float *w, const float *b, const float *in,
                  float *out, int in_dim, int out_dim, int use_relu)
{
    int o, i;
    for (o = 0; o < out_dim; o++)
    {
        float sum = b[o];
        for (i = 0; i < in_dim; i++)
        {
            sum += w[o * in_dim + i] * in[i];
        }
        out[o] = use_relu ? relu(sum) : sum;
    }
}

void AI_Feedback_Init(void)
{
    /* 权重已编译在 Flash 中, 无需初始化 */
}

int8_t AI_Feedback_Predict(float target_mA, float measured_mA, uint16_t current_amp)
{
    float h1[8], h2[4];
    float output_norm, output_raw;

    /* 第1步: 输入归一化 */
    float x[4] = {
        (target_mA - NORM_TARGET_MEAN) / NORM_TARGET_SCALE,
        (measured_mA - NORM_MEAS_MEAN) / NORM_MEAS_SCALE,
        ((target_mA - measured_mA) - NORM_ERROR_MEAN) / NORM_ERROR_SCALE,
        ((float)current_amp - NORM_AMP_MEAN) / NORM_AMP_SCALE,
    };

    /* 第2步: 前向传播 */
    dense((const float *)s_w1, s_b1, x, h1, 4, 8, 1);  /* 层1: 4→8 ReLU */
    dense((const float *)s_w2, s_b2, h1, h2, 8, 4, 1); /* 层2: 8→4 ReLU */
    dense((const float *)s_w3, &s_b3, h2, &output_norm, 4, 1, 0);
    /* 层3: 4→1 Linear */

    /* 第3步: 反归一化 → 实际调整步数 */
    output_raw = output_norm * DENORM_Y_SCALE + DENORM_Y_MEAN;

    /* 第4步: 转成整数, 钳位 */
    int adj = (int)(output_raw + (output_raw > 0 ? 0.5f : -0.5f));

    /* 钳位到 int8_t 范围, 实际上不会超过 ±100 */
    if (adj > 100)
        adj = 100;
    if (adj < -100)
        adj = -100;

    return (int8_t)adj;
}
