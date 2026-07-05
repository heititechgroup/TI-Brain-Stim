/**
  * @file    AD9959Task.c
  * @brief   AD9959任务模块实现 - 状态机驱动的DDS控制(四通道)
  */

#include "AD9959Task.h"
#include "AD9959.h"

/* 内部变量 ----------------------------------------------------------------*/
static AD9959_State_t       s_state = AD9959_STATE_INIT;
static AD9959_Error_t       s_error = AD9959_ERR_NONE;
static AD9959_ChannelInfo_t s_ch_info[AD9959_TASK_CH_MAX];

/* 待更新标志(脏标志) */
static uint8_t  s_freq_dirty  = 0;   /* bit0=CH0, bit1=CH1, bit2=CH2, bit3=CH3 */
static uint8_t  s_amp_dirty   = 0;
static uint8_t  s_phase_dirty = 0;

/* 默认参数(保存用于初始化) */
static uint32_t s_init_freq[AD9959_TASK_CH_MAX];
static uint16_t s_init_amp[AD9959_TASK_CH_MAX];
static double   s_init_phase[AD9959_TASK_CH_MAX];

/* 调试计数器 */
static uint32_t s_update_count = 0;

/* 状态名称表 */
static const char *s_state_names[] = {
    "INIT",
    "IDLE",
    "UPDATE_FREQ",
    "UPDATE_AMP",
    "UPDATE_PHASE",
    "ERROR"
};

/* 内部辅助函数 ------------------------------------------------------------*/

static uint8_t IsValidChannel(uint8_t ch)
{
    return (ch < AD9959_TASK_CH_MAX) ? 1 : 0;
}

static uint8_t AD9959Task_SetFreqImmediate(uint8_t ch, uint32_t freq_hz)
{
    AD9959_SetFrequency(ch, freq_hz);
    s_ch_info[ch].freq = freq_hz;
    return 0;
}

static uint8_t AD9959Task_SetAmpImmediate(uint8_t ch, uint16_t amp)
{
    AD9959_SetAmplitude(ch, amp);
    s_ch_info[ch].amplitude = amp;
    return 0;
}

static uint8_t AD9959Task_SetPhaseImmediate(uint8_t ch, double phase)
{
    AD9959_SetPhase(ch, phase);
    s_ch_info[ch].phase = phase;
    return 0;
}

/* 接口实现 ----------------------------------------------------------------*/

void AD9959Task_Init(uint32_t freq0, uint32_t freq1, uint32_t freq2, uint32_t freq3,
                     uint16_t amp0, uint16_t amp1, uint16_t amp2, uint16_t amp3,
                     double phase0, double phase1, double phase2, double phase3)
{
    /* 保存默认参数 */
    s_init_freq[0]  = freq0;
    s_init_freq[1]  = freq1;
    s_init_freq[2]  = freq2;
    s_init_freq[3]  = freq3;
    s_init_amp[0]   = amp0;
    s_init_amp[1]   = amp1;
    s_init_amp[2]   = amp2;
    s_init_amp[3]   = amp3;
    s_init_phase[0] = phase0;
    s_init_phase[1] = phase1;
    s_init_phase[2] = phase2;
    s_init_phase[3] = phase3;

    /* 初始化通道信息 */
    for (uint8_t ch = 0; ch < AD9959_TASK_CH_MAX; ch++)
    {
        s_ch_info[ch].freq      = s_init_freq[ch];
        s_ch_info[ch].amplitude = s_init_amp[ch];
        s_ch_info[ch].phase     = s_init_phase[ch];
        s_ch_info[ch].enabled   = 1;
    }

    /* 清除脏标志 */
    s_freq_dirty = 0;
    s_amp_dirty = 0;
    s_phase_dirty = 0;
    s_update_count = 0;
    s_error = AD9959_ERR_NONE;

    /* 硬件初始化 */
    s_state = AD9959_STATE_INIT;
}

void AD9959Task_Process(void)
{
    uint8_t ch;

    switch (s_state)
    {
    case AD9959_STATE_INIT:
        /* 初始化AD9959硬件 */
        AD9959_Init();

        /* 设置四通道默认参数 */
        for (ch = 0; ch < AD9959_TASK_CH_MAX; ch++)
        {
            AD9959_SetFrequency(ch, s_ch_info[ch].freq);
            AD9959_SetAmplitude(ch, s_ch_info[ch].enabled ? s_ch_info[ch].amplitude : 0);
            AD9959_SetPhase(ch, s_ch_info[ch].phase);
        }
        AD9959_IO_Update();

        s_state = AD9959_STATE_IDLE;
        break;

    case AD9959_STATE_IDLE:
        /* 优先级: 频率 > 幅度 > 相位 */
        if (s_freq_dirty)
        {
            s_state = AD9959_STATE_UPDATE_FREQ;
        }
        else if (s_amp_dirty)
        {
            s_state = AD9959_STATE_UPDATE_AMP;
        }
        else if (s_phase_dirty)
        {
            s_state = AD9959_STATE_UPDATE_PHASE;
        }
        break;

    case AD9959_STATE_UPDATE_FREQ:
        for (ch = 0; ch < AD9959_TASK_CH_MAX; ch++)
        {
            if (s_freq_dirty & (1 << ch))
            {
                AD9959Task_SetFreqImmediate(ch, s_ch_info[ch].freq);
            }
        }
        AD9959_IO_Update();
        s_freq_dirty = 0;
        s_update_count++;
        s_state = AD9959_STATE_IDLE;
        break;

    case AD9959_STATE_UPDATE_AMP:
        for (ch = 0; ch < AD9959_TASK_CH_MAX; ch++)
        {
            if (s_amp_dirty & (1 << ch))
            {
                uint16_t hw_amp = s_ch_info[ch].enabled ? s_ch_info[ch].amplitude : 0;
                AD9959_SetAmplitude(ch, hw_amp);
            }
        }
        AD9959_IO_Update();
        s_amp_dirty = 0;
        s_update_count++;
        s_state = AD9959_STATE_IDLE;
        break;

    case AD9959_STATE_UPDATE_PHASE:
        for (ch = 0; ch < AD9959_TASK_CH_MAX; ch++)
        {
            if (s_phase_dirty & (1 << ch))
            {
                AD9959Task_SetPhaseImmediate(ch, s_ch_info[ch].phase);
            }
        }
        AD9959_IO_Update();
        s_phase_dirty = 0;
        s_update_count++;
        s_state = AD9959_STATE_IDLE;
        break;

    case AD9959_STATE_ERROR:
        /* 等待 ClearError() 或 Reset() */
        break;

    default:
        s_state = AD9959_STATE_IDLE;
        break;
    }
}

uint8_t AD9959Task_SetFreq(uint8_t ch, uint32_t freq_hz)
{
    if (!IsValidChannel(ch))
    {
        s_error = AD9959_ERR_INVALID_CH;
        return AD9959_ERR_INVALID_CH;
    }
    if (freq_hz == 0 || freq_hz > AD9959_SYS_CLK / 2)
    {
        s_error = AD9959_ERR_FREQ_RANGE;
        return AD9959_ERR_FREQ_RANGE;
    }

    s_ch_info[ch].freq = freq_hz;
    s_freq_dirty |= (1 << ch);
    return AD9959_ERR_NONE;
}

uint8_t AD9959Task_SetAmplitude(uint8_t ch, uint16_t amp)
{
    if (!IsValidChannel(ch))
    {
        s_error = AD9959_ERR_INVALID_CH;
        return AD9959_ERR_INVALID_CH;
    }
    if (amp > 1023)
    {
        s_error = AD9959_ERR_AMP_RANGE;
        return AD9959_ERR_AMP_RANGE;
    }

    s_ch_info[ch].amplitude = amp;
    s_amp_dirty |= (1 << ch);
    return AD9959_ERR_NONE;
}

uint8_t AD9959Task_SetPhase(uint8_t ch, double phase)
{
    if (!IsValidChannel(ch))
    {
        s_error = AD9959_ERR_INVALID_CH;
        return AD9959_ERR_INVALID_CH;
    }
    if (phase < 0.0 || phase > 360.0)
    {
        s_error = AD9959_ERR_PHASE_RANGE;
        return AD9959_ERR_PHASE_RANGE;
    }

    s_ch_info[ch].phase = phase;
    s_phase_dirty |= (1 << ch);
    return AD9959_ERR_NONE;
}

uint8_t AD9959Task_SetOutputEnable(uint8_t ch, uint8_t enable)
{
    if (!IsValidChannel(ch))
    {
        s_error = AD9959_ERR_INVALID_CH;
        return AD9959_ERR_INVALID_CH;
    }

    if (s_ch_info[ch].enabled == enable)
        return AD9959_ERR_NONE;  /* 状态未变化,无需更新 */

    s_ch_info[ch].enabled = enable ? 1 : 0;
    s_amp_dirty |= (1 << ch);    /* 通过幅度更新通道生效 */
    return AD9959_ERR_NONE;
}

uint8_t AD9959Task_GetOutputEnabled(uint8_t ch)
{
    if (!IsValidChannel(ch))
        return 0xFF;
    return s_ch_info[ch].enabled;
}

void AD9959Task_ApplyAll(void)
{
    uint8_t ch;

    for (ch = 0; ch < AD9959_TASK_CH_MAX; ch++)
    {
        AD9959_SetFrequency(ch, s_ch_info[ch].freq);
        AD9959_SetAmplitude(ch, s_ch_info[ch].enabled ? s_ch_info[ch].amplitude : 0);
        AD9959_SetPhase(ch, s_ch_info[ch].phase);
    }
    AD9959_IO_Update();

    s_freq_dirty = 0;
    s_amp_dirty = 0;
    s_phase_dirty = 0;
    s_update_count++;
}

const AD9959_ChannelInfo_t* AD9959Task_GetChannelInfo(uint8_t ch)
{
    if (!IsValidChannel(ch))
        return NULL;
    return &s_ch_info[ch];
}

AD9959_State_t AD9959Task_GetState(void)
{
    return s_state;
}

const char* AD9959Task_GetStateString(void)
{
    if (s_state <= AD9959_STATE_ERROR)
        return s_state_names[s_state];
    return "UNKNOWN";
}

AD9959_Error_t AD9959Task_GetError(void)
{
    return s_error;
}

void AD9959Task_ClearError(void)
{
    s_error = AD9959_ERR_NONE;
    s_state = AD9959_STATE_IDLE;
}

void AD9959Task_Reset(void)
{
    s_state = AD9959_STATE_INIT;
    s_error = AD9959_ERR_NONE;
    s_freq_dirty = 0;
    s_amp_dirty = 0;
    s_phase_dirty = 0;
}

uint32_t AD9959Task_GetUpdateCount(void)
{
    return s_update_count;
}
