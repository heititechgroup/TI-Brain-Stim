/**
 * @file    feedback_ctrl.c
 * @brief   电流闭环反馈控制实现
 * @note    每100ms找Vmax, 5次平均算电流, 与预设比较, 调AD9959幅度
 */

#include "feedback_ctrl.h"
#include "ads1256.h"
#include "AD9959Task.h"
#include "USARTTask.h"
#include "stim_gui.h" /* 读取 g_stim_elec_mA */

/* AI反馈控制器 (替换死区±1法) */
#define FB_USE_AI_CONTROLLER 0 /* 设为0回退到传统死区法 */
#if FB_USE_AI_CONTROLLER
#include "ai_feedback.h"
#endif

/* ==================== 控制参数 ==================== */
#define FB_R_SAMPLE 10.0f     /* 采样电阻 (Ω) */
#define FB_DEADBAND 0.2f      /* 死区 (mA) */
#define FB_AMP_STEP 1         /* AD9959幅度步进 (每步≈0.05mA) */
#define FB_AMP_MIN 1          /* 最小幅度 */
#define FB_AMP_MAX 1023       /* 最大幅度 */
#define FB_WINDOW_DEFAULT 100 /* 默认窗口 (ms), 实际从 g_envelope_freq 动态算 */
#define FB_AVG_COUNT 2        /* 平均周期数 (3窗=300ms一个控制周期) */

/* ==================== 内部状态 ==================== */
static float s_v_max;                /* 当前窗口最大电压 (mV) */
static uint32_t s_window_start;      /* 当前窗口起始时刻 */
static float s_peak_sum;             /* 5次峰值累加 (mV) */
static uint8_t s_peak_count;         /* 已收集峰值数 */
static float s_measured_mA;          /* 最近测量电流 (mA) */
static uint8_t s_flag;               /* 标志位 */
static uint8_t s_emergency_stop = 0; /* 紧急停止标志: 1=停止, 0=正常 */

/* ==================== 接口实现 ==================== */

void FeedbackCtrl_Init(float preset_mA)
{
    (void)preset_mA; /* 不存储, 每次从 g_stim_elec_mA 直接读 */
    s_v_max = 0.0f;
    s_window_start = HAL_GetTick();
    s_peak_sum = 0.0f;
    s_peak_count = 0;
    s_measured_mA = 0.0f;
    s_flag = FB_FLAG_NORMAL;
}

uint8_t FeedbackCtrl_Process(double voltage_v)
{
    /* 紧急停止：不调幅度，但发FB(测量值=0)让Qt看到变化 */
    if (s_emergency_stop)
    {
        static uint32_t s_stop_fb_tick = 0;
        if (HAL_GetTick() - s_stop_fb_tick >= 500)
        {
            USARTTask_Printf("FB,%.2f,%.2f,%u,0\r\n", 0.0f, g_stim_elec_mA, s_flag);
            s_stop_fb_tick = HAL_GetTick();
        }
        return s_flag;
    }

    /* 电压转mV */
    float v_mV = (float)(voltage_v * 1000.0);

    /* 更新当前窗口峰值 */
    if (v_mV > s_v_max)
        s_v_max = v_mV;

    /* 检查窗口是否结束 (窗口 = 1000 / 包络频率) */
    uint32_t window_ms = (g_envelope_freq > 0) ? (1000 / g_envelope_freq) : FB_WINDOW_DEFAULT;
    if ((HAL_GetTick() - s_window_start) < window_ms)
        return s_flag;

    /* ===== 100ms窗口结束 ===== */

    /* 记录本次峰值 */
    s_peak_sum += s_v_max;
    s_peak_count++;
    s_window_start = HAL_GetTick();
    s_v_max = 0.0f;

    /* 收集满5次: 算平均电流, 比较, 调AD9959 */
    if (s_peak_count >= FB_AVG_COUNT)
    {
        /* 计算5次平均电流 */
        float v_avg = s_peak_sum / FB_AVG_COUNT;
        s_measured_mA = v_avg / FB_R_SAMPLE;

        /* 比较设标志位 (直接读屏幕预设值) */
        float diff = s_measured_mA - g_stim_elec_mA;
        if (diff > FB_DEADBAND)
            s_flag = FB_FLAG_TOO_HIGH;
        else if (diff < -FB_DEADBAND)
            s_flag = FB_FLAG_TOO_LOW;
        else
            s_flag = FB_FLAG_NORMAL;

        /* 调AD9959幅度 (四路同步) */
        const AD9959_ChannelInfo_t *ci = AD9959Task_GetChannelInfo(0);
        uint16_t amp = ci ? ci->amplitude : 30;

#if FB_USE_AI_CONTROLLER
        /* AI控制器: 网络直接输出最优调整步数 */
        int8_t adj = AI_Feedback_Predict(g_stim_elec_mA, s_measured_mA, amp);
        if (adj > 0)
        {
            amp += (uint16_t)adj;
            if (amp > FB_AMP_MAX)
                amp = FB_AMP_MAX;
        }
        else if (adj < 0)
        {
            int16_t new_amp = (int16_t)amp + adj;
            if (new_amp < FB_AMP_MIN)
                amp = FB_AMP_MIN;
            else
                amp = (uint16_t)new_amp;
        }
        /* adj == 0: 在死区内, 不动 */
#else
        /* 传统死区±1步法 (保留备用) */
        if (s_flag == FB_FLAG_TOO_LOW)
        {
            amp += FB_AMP_STEP;
            if (amp > FB_AMP_MAX)
                amp = FB_AMP_MAX;
        }
        else if (s_flag == FB_FLAG_TOO_HIGH)
        {
            if (amp > FB_AMP_STEP + FB_AMP_MIN)
                amp -= FB_AMP_STEP;
            else
                amp = FB_AMP_MIN;
        }
#endif

        AD9959Task_SetAmplitude(0, amp);
        AD9959Task_SetAmplitude(1, amp);
        AD9959Task_SetAmplitude(2, amp);
        AD9959Task_SetAmplitude(3, amp);

        /* 发送反馈电流 (5次平均后), 附加当前幅度值用于AI训练数据采集 */
        USARTTask_Printf("FB,%.2f,%.2f,%u,%u\r\n", s_measured_mA, g_stim_elec_mA, s_flag, amp);

        /* 重置 */
        s_peak_sum = 0.0f;
        s_peak_count = 0;
    }

    return s_flag;
}

void FeedbackCtrl_SetPreset(float preset_mA)
{
    (void)preset_mA; /* 不需要, 直接读 g_stim_elec_mA */
}

float FeedbackCtrl_GetMeasured(void)
{
    return s_measured_mA;
}

float FeedbackCtrl_GetVpp(void)
{
    return s_measured_mA * FB_R_SAMPLE;
}

uint8_t FeedbackCtrl_GetFlag(void)
{
    return s_flag;
}

void FeedbackCtrl_EmergencyStop(void)
{
    s_emergency_stop = 1;
}

void FeedbackCtrl_EmergencyResume(void)
{
    s_emergency_stop = 0;
    s_v_max = 0.0f;
    s_peak_sum = 0.0f;
    s_peak_count = 0;
    s_flag = FB_FLAG_NORMAL;
}

uint8_t FeedbackCtrl_IsStopped(void)
{
    return s_emergency_stop;
}
