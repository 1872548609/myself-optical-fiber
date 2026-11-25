/* STA开关、标定记录、单点映射及最终确认。 */

#include "main.h"
#include "iot_app_optical_mapping.h"
#include "iot_app_optical_sta.h"
#include "iot_app_optical_peak.h"
#include "iot_app_optical_att_adjust.h"

static void iot_app_optical_sta_function_nv_store(void);
static void iot_app_optical_sta_nv_store(void);
static void iot_app_optical_sta_function_restore_now(void);
static void iot_app_optical_sta_clear_all(void);
static uint8_t iot_app_optical_sta_get_reference_lux_range(uint8_t mode, uint16_t *min_lux, uint16_t *max_lux);
static void iot_app_optical_sta_finish_failed(void);
static void iot_app_optical_sta_commit(uint16_t finish_lux, uint16_t finish_adc);
static uint32_t optical_abs_diff_u32(uint32_t a, uint32_t b);
static void optical_sta_gain_build(uint16_t target_lux, uint16_t final_lux);

#define IOT_APP_OPTICAL_PEAK_GAIN_ENABLE              1U
#define IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_SCALE      10000UL
#define IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_MIN         1667UL
#define IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_MAX        60000UL
#define IOT_APP_OPTICAL_STA_NV_ID                     0x0002U
#define IOT_APP_OPTICAL_STA_NV_MAGIC                  0x53544131UL  /* "STA1" */
#define IOT_APP_OPTICAL_STA_NV_WORD_COUNT             (1U + IOT_APP_OPTICAL_MODE_MAX * 2U)
#define IOT_APP_OPTICAL_STA_NV_LEN                    (IOT_APP_OPTICAL_STA_NV_WORD_COUNT * 4U)
#define IOT_APP_OPTICAL_STA_ANCHOR_DEADBAND_MEGA      6U
#define IOT_APP_OPTICAL_STA_ANCHOR_DEADBAND_OTHER     5U
#define IOT_APP_OPTICAL_STA_REFERENCE_LUX_MIN_MEGA     1000U
#define IOT_APP_OPTICAL_STA_REFERENCE_LUX_MAX_MEGA     9000U
#define IOT_APP_OPTICAL_STA_REFERENCE_LUX_MIN_SUPER     800U
#define IOT_APP_OPTICAL_STA_REFERENCE_LUX_MAX_SUPER    7200U
#define IOT_APP_OPTICAL_STA_REFERENCE_LUX_MIN_FINE      400U
#define IOT_APP_OPTICAL_STA_REFERENCE_LUX_MAX_FINE     3600U
#define IOT_APP_OPTICAL_STA_REFERENCE_LUX_MIN_HSP       400U
#define IOT_APP_OPTICAL_STA_REFERENCE_LUX_MAX_HSP      3600U
#define IOT_APP_OPTICAL_STA_GAIN_PERCENT_MIN            1667UL
#define IOT_APP_OPTICAL_STA_GAIN_PERCENT_MAX           60000UL
#define IOT_APP_OPTICAL_STA_FUNCTION_NV_ID            0x0003U
#define IOT_APP_OPTICAL_STA_FUNCTION_NV_MAGIC         0x53544631UL  /* "STF1" */
#define IOT_APP_OPTICAL_STA_FUNCTION_NV_WORD_COUNT    (2U + IOT_APP_OPTICAL_MODE_MAX)
#define IOT_APP_OPTICAL_STA_FUNCTION_NV_LEN           (IOT_APP_OPTICAL_STA_FUNCTION_NV_WORD_COUNT * 4U)
#define IOT_APP_OPTICAL_STA_FUNCTION_DEFAULT_ENABLE   0U
#define IOT_APP_OPTICAL_STA_FINAL_SETTLE_TICK          8U
#define IOT_APP_OPTICAL_STA_FINAL_CONFIRM_COUNT        2U
#define IOT_APP_OPTICAL_STA_FINAL_OUTPUT_TOLERANCE     0U

typedef struct
{
    uint8_t enabled;
    uint8_t restore_pending;
    uint8_t baseline_valid[IOT_APP_OPTICAL_MODE_MAX];
    int8_t  baseline_att[IOT_APP_OPTICAL_MODE_MAX];
} optical_sta_switch_t;

/* STA 总开关及各模式“开启前 ATT”备份。 */
static optical_sta_switch_t g_sta_switch;

/* 各模式已确认的STA标定记录。 */
typedef struct
{
    uint8_t  valid;
    int8_t   reference_att;
    uint16_t reference_adc;
    uint16_t target_lux;
    uint16_t gain_percent_x100;
} optical_sta_record_t;

/* STA 各模式数据结构 */
static optical_sta_record_t g_sta_records[IOT_APP_OPTICAL_MODE_MAX];

/* 待显示验证的STA候选记录。 */
typedef struct
{
    uint8_t  valid;
    uint8_t  mode;
    int8_t   reference_att;
    uint16_t reference_adc;
    uint16_t target_lux;
    uint16_t gain_percent_x100;
    uint16_t finish_lux;
} optical_sta_candidate_t;

/* 尚未通过动画结束实际显示值检查的新STA候选记录。 */
static optical_sta_candidate_t g_sta_candidate;

static uint16_t g_sta_gain_x100 = 0U;

/* 清除待确认的STA候选记录。 */
void iot_app_optical_sta_pending_clear(void)
{
    memset((uint8_t *)&g_sta_candidate,
           0,
           sizeof(g_sta_candidate));
}

/* 保存STA开关及各模式基准ATT。 */
static void iot_app_optical_sta_function_nv_store(void)
{
    uint32_t data[IOT_APP_OPTICAL_STA_FUNCTION_NV_WORD_COUNT];
    uint8_t mode;

    memset((uint8_t *)data, 0, sizeof(data));
    data[0] = IOT_APP_OPTICAL_STA_FUNCTION_NV_MAGIC;
    data[1] =
        (g_sta_switch.enabled ? 0x01UL : 0UL) |
        (g_sta_switch.restore_pending ? 0x02UL : 0UL);

    for (mode = 0U; mode < IOT_APP_OPTICAL_MODE_MAX; mode++)
    {
        data[2U + mode] =
            ((uint32_t)(g_sta_switch.baseline_valid[mode] ? 1UL : 0UL) << 31U) |
            (uint32_t)(uint8_t)g_sta_switch.baseline_att[mode];
    }

    if (SUCCESS != osal_nv_write(IOT_APP_OPTICAL_STA_FUNCTION_NV_ID,
                                 0U,
                                 IOT_APP_OPTICAL_STA_FUNCTION_NV_LEN,
                                 (uint8_t *)data))
    {
        osal_nv_item_init(IOT_APP_OPTICAL_STA_FUNCTION_NV_ID,
                          IOT_APP_OPTICAL_STA_FUNCTION_NV_LEN,
                          (uint8_t *)data);
        osal_nv_write(IOT_APP_OPTICAL_STA_FUNCTION_NV_ID,
                      0U,
                      IOT_APP_OPTICAL_STA_FUNCTION_NV_LEN,
                      (uint8_t *)data);
    }
}

/* 恢复STA开关及基准ATT。 */
void iot_app_optical_sta_function_nv_restore(void)
{
    uint32_t data[IOT_APP_OPTICAL_STA_FUNCTION_NV_WORD_COUNT];
    uint8_t mode;
    int8_t att;

    memset((uint8_t *)&g_sta_switch,
           0,
           sizeof(g_sta_switch));
    memset((uint8_t *)data, 0, sizeof(data));

    if ((SUCCESS != osal_nv_read(IOT_APP_OPTICAL_STA_FUNCTION_NV_ID,
                                 0U,
                                 IOT_APP_OPTICAL_STA_FUNCTION_NV_LEN,
                                 (uint8_t *)data)) ||
        (data[0] != IOT_APP_OPTICAL_STA_FUNCTION_NV_MAGIC))
    {
        g_sta_switch.enabled =
            IOT_APP_OPTICAL_STA_FUNCTION_DEFAULT_ENABLE;
        g_sta_switch.restore_pending = 0U;
        iot_app_optical_sta_function_nv_store();
        iot_app_optical_peak_gain_restore(0U);
        return;
    }

    g_sta_switch.enabled =
        (uint8_t)((data[1] & 0x01UL) ? 1U : 0U);
    g_sta_switch.restore_pending =
        (uint8_t)((data[1] & 0x02UL) ? 1U : 0U);

    for (mode = 0U; mode < IOT_APP_OPTICAL_MODE_MAX; mode++)
    {
        att = (int8_t)(uint8_t)(data[2U + mode] & 0xffUL);

        if (((data[2U + mode] >> 31U) & 0x01UL) &&
            (att >= OPTICAL_ATT_MIN) &&
            (att <= OPTICAL_ATT_MAX))
        {
            g_sta_switch.baseline_valid[mode] = 1U;
            g_sta_switch.baseline_att[mode] = att;
        }
    }

    /* 总开关关闭时，任何旧版本全局 gain 都不能继续参与映射。 */
    if (!g_sta_switch.enabled)
    {
        iot_app_optical_peak_gain_restore(0U);
    }
}

/* 保存各模式STA标定记录。 */
static void iot_app_optical_sta_nv_store(void)
{
    uint32_t data[IOT_APP_OPTICAL_STA_NV_WORD_COUNT];
    uint8_t mode;
    uint8_t index;

    memset((uint8_t *)data, 0, sizeof(data));
    data[0] = IOT_APP_OPTICAL_STA_NV_MAGIC;

    for (mode = 0U; mode < IOT_APP_OPTICAL_MODE_MAX; mode++)
    {
        index = (uint8_t)(1U + mode * 2U);

        data[index] =
            ((uint32_t)(g_sta_records[mode].valid ? 1UL : 0UL) << 31U) |
            ((uint32_t)g_sta_records[mode].reference_adc << 8U) |
            (uint32_t)(uint8_t)g_sta_records[mode].reference_att;

        data[index + 1U] =
            ((uint32_t)g_sta_records[mode].gain_percent_x100 << 16U) |
            (uint32_t)g_sta_records[mode].target_lux;
    }

    if (SUCCESS != osal_nv_write(IOT_APP_OPTICAL_STA_NV_ID,
                                 0U,
                                 IOT_APP_OPTICAL_STA_NV_LEN,
                                 (uint8_t *)data))
    {
        /* 恢复出厂擦除全部 NV 后，先重新创建独立 STA 项。 */
        osal_nv_item_init(IOT_APP_OPTICAL_STA_NV_ID,
                          IOT_APP_OPTICAL_STA_NV_LEN,
                          (uint8_t *)data);
        osal_nv_write(IOT_APP_OPTICAL_STA_NV_ID,
                      0U,
                      IOT_APP_OPTICAL_STA_NV_LEN,
                      (uint8_t *)data);
    }
}

/* 恢复各模式STA标定记录。 */
void iot_app_optical_sta_nv_restore(void)
{
    uint32_t data[IOT_APP_OPTICAL_STA_NV_WORD_COUNT];
    uint32_t packed0;
    uint32_t packed1;
    uint8_t mode;
    uint8_t index;
    uint8_t valid;
    int8_t reference_att;
    uint16_t reference_adc;
    uint16_t target_lux;
    uint16_t gain_percent_x100;

    /* data[18] 的旧全局增益不再直接参与映射。 */
    iot_app_optical_peak_gain_restore(0U);

    memset((uint8_t *)data, 0, sizeof(data));

    if ((SUCCESS != osal_nv_read(IOT_APP_OPTICAL_STA_NV_ID,
                                 0U,
                                 IOT_APP_OPTICAL_STA_NV_LEN,
                                 (uint8_t *)data)) ||
        (data[0] != IOT_APP_OPTICAL_STA_NV_MAGIC))
    {
        memset((uint8_t *)g_sta_records,
               0,
               sizeof(g_sta_records));

        memset((uint8_t *)data, 0, sizeof(data));
        data[0] = IOT_APP_OPTICAL_STA_NV_MAGIC;

        osal_nv_item_init(IOT_APP_OPTICAL_STA_NV_ID,
                          IOT_APP_OPTICAL_STA_NV_LEN,
                          (uint8_t *)data);
        osal_nv_write(IOT_APP_OPTICAL_STA_NV_ID,
                      0U,
                      IOT_APP_OPTICAL_STA_NV_LEN,
                      (uint8_t *)data);

        /* 清除旧版本 data[18] 可能恢复出来的饱和消除 gain。 */
        iot_app_optical_peak_gain_restore(0U);
        return;
    }

    for (mode = 0U; mode < IOT_APP_OPTICAL_MODE_MAX; mode++)
    {
        index = (uint8_t)(1U + mode * 2U);
        packed0 = data[index];
        packed1 = data[index + 1U];

        valid = (uint8_t)((packed0 >> 31U) & 0x01UL);
        reference_att = (int8_t)(uint8_t)(packed0 & 0xffUL);
        reference_adc = (uint16_t)((packed0 >> 8U) & 0xffffUL);
        target_lux = (uint16_t)(packed1 & 0xffffUL);
        gain_percent_x100 = (uint16_t)(packed1 >> 16U);

        if ((!valid) ||
            (reference_att < OPTICAL_ATT_MIN) ||
            (reference_att > OPTICAL_ATT_MAX) ||
            (reference_adc > 4095U) ||
            (target_lux > iot_app_optical_get_mode_lux_max(mode)) ||
            ((gain_percent_x100 != 0U) &&
             ((gain_percent_x100 < IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_MIN) ||
              (gain_percent_x100 > IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_MAX))))
        {
            memset((uint8_t *)&g_sta_records[mode],
                   0,
                   sizeof(g_sta_records[mode]));
        }
        else
        {
            g_sta_records[mode].valid = 1U;
            g_sta_records[mode].reference_att = reference_att;
            g_sta_records[mode].reference_adc = reference_adc;
            g_sta_records[mode].target_lux = target_lux;
            g_sta_records[mode].gain_percent_x100 =
                gain_percent_x100;
        }
    }
}

/* 切换STA总开关。 */
void iot_app_optical_sta_function_enable(bool enable)
{
    uint8_t mode;
    int8_t att;

    /* 使能，初始化数据结构，记录进入前状态，若饱和消除占用就退出，保存一次flash*/
    if (enable)
    {
        if (g_sta_switch.enabled)
        {
            return;
        }

        /* 上一次延迟恢复尚未执行时，优先完成旧恢复。 */
        iot_app_optical_sta_function_restore_pending_process();

        /* 初始化STAfunction数据结构 */
        g_sta_switch.enabled = 1U;
        g_sta_switch.restore_pending = 0U;
        memset((uint8_t *)g_sta_switch.baseline_valid,
               0,
               sizeof(g_sta_switch.baseline_valid));
        memset((uint8_t *)g_sta_switch.baseline_att,
               0,
               sizeof(g_sta_switch.baseline_att));
        mode = iot_app_data_optical_current_mode;

        /*= 记录进入att前的状态 */
        iot_app_optical_sta_function_capture_mode(mode);

        /* 饱和消除期间只打开权限，等饱和消除退出后再恢复 STA 映射。 */
        if ((!iot_app_data_peak_reduction_flag) &&
            (mode < IOT_APP_OPTICAL_MODE_MAX))
        {
            /* 应用STA结果 */
            iot_app_optical_sta_apply_mode(mode);

            if (g_sta_records[mode].valid)
            {
                att = g_sta_records[mode].reference_att;
                iot_app_optical_set_att(mode, att);
            }
        }

        iot_app_optical_sta_function_nv_store();
        iot_app_data_flash_store();
        return;
    }

    /* 没使能的情况下清除增益关闭算法,中断算法进程*/
    if (!g_sta_switch.enabled)
    {
        iot_app_optical_peak_gain_restore(0U);
        iot_app_optical_sta_function_restore_pending_process();
        return;
    }

    /* 关闭总开关后，新的映射和 PRESET 入口立即失效。 */
    g_sta_switch.enabled = 0U;
    iot_app_optical_peak_gain_restore(0U);

    /* 关闭STA时显示层可能立即恢复主页。 */
    mode = iot_app_data_optical_current_mode;
    if (mode < IOT_APP_OPTICAL_MODE_MAX)
    {
        uint16_t mode_lux_max;

        mode_lux_max = iot_app_optical_get_mode_lux_max(mode);

        if (iot_app_data_optical_current_lux > mode_lux_max)
        {
            iot_app_data_optical_current_lux = mode_lux_max;
        }
    }

    /* 只取消 STA，不破坏正在执行的饱和消除。 */
    if (((g_att_search.running) &&
         (g_att_search.source ==
          IOT_APP_OPTICAL_ADJUST_SOURCE_STA)) ||
        g_sta_candidate.valid)
    {
        optical_att_cancel();
    }

    /* 只取消 STA，不破坏正在执行的饱和消除，若饱和消除正在执行就不做什么保存退出。 */
    if (iot_app_data_peak_reduction_flag ||
        ((g_att_search.running) &&
         (g_att_search.source ==
          IOT_APP_OPTICAL_ADJUST_SOURCE_PEAK)))
    {
        /* ATT 正由饱和消除控制，延后恢复，避免互相覆盖。 */
        g_sta_switch.restore_pending = 1U;
        iot_app_optical_sta_function_nv_store();
        iot_app_data_flash_store();
        return;
    }

    /* 关闭sta后的恢复动作，在这里进行sta前状态的恢复*/
    iot_app_optical_sta_function_restore_now();
}

/* 查询STA总开关。 */
bool iot_app_optical_sta_function_is_enabled(void)
{
    return g_sta_switch.enabled ? true : false;
}

/* 恢复开启STA前的ATT。 */
static void iot_app_optical_sta_function_restore_now(void)
{
    uint8_t mode;
    int8_t restore_att;

    mode = iot_app_data_optical_current_mode;

    /* 关闭立刻动画结束 */
#ifdef _IOT_APP_DISPLAY_H
    if (((g_att_search.running) &&
         (g_att_search.source ==
          IOT_APP_OPTICAL_ADJUST_SOURCE_STA)) ||
        g_sta_candidate.valid)
    {
        iot_app_display_sta_running_finish();
    }
#endif

    iot_app_optical_sta_pending_clear();
    IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_STOP();
    memset((uint8_t *)&g_att_search,
           0,
           sizeof(g_att_search));
    g_att_search.state = OPTICAL_ATT_STATE_IDLE;
    g_att_search.source = IOT_APP_OPTICAL_ADJUST_SOURCE_NONE;

    /* 关闭所有 STA 映射和参考点锚定的实际作用。 */
    iot_app_optical_peak_gain_restore(0U);

    if ((mode < IOT_APP_OPTICAL_MODE_MAX) &&
        g_sta_switch.baseline_valid[mode])
    {
        restore_att = g_sta_switch.baseline_att[mode];

        iot_app_data_optical_auto_adjust_att = restore_att;
        iot_app_data_optical_current_att =
            (restore_att < 0) ? 0 : restore_att;
        iot_app_data_optical_current_att_backup = restore_att;

        /* 总开关已经关闭，set_att() 不会把保留的 STA 标定记录误删。 */
        iot_app_optical_set_att(mode, restore_att);
    }

    memset((uint8_t *)g_sta_switch.baseline_valid,
           0,
           sizeof(g_sta_switch.baseline_valid));
    memset((uint8_t *)g_sta_switch.baseline_att,
           0,
           sizeof(g_sta_switch.baseline_att));

    g_sta_switch.restore_pending = 0U;
    iot_app_optical_sta_function_nv_store();
    iot_app_data_flash_store();
}

/* 处理延迟恢复请求。 */
void iot_app_optical_sta_function_restore_pending_process(void)
{
    if ((!g_sta_switch.enabled) &&
        g_sta_switch.restore_pending &&
        (!iot_app_data_peak_reduction_flag) &&
        ((!g_att_search.running) ||
         (g_att_search.source !=
          IOT_APP_OPTICAL_ADJUST_SOURCE_PEAK)))
    {
        iot_app_optical_sta_function_restore_now();
    }
}

/* 记录指定模式的基准ATT。 */
void iot_app_optical_sta_function_capture_mode(uint8_t mode)
{
    /* = 模式参数有效性 */
    if ((!g_sta_switch.enabled) ||
        (mode >= IOT_APP_OPTICAL_MODE_MAX) ||
        (g_sta_switch.baseline_valid[mode]))
    {
        return;
    }

    g_sta_switch.baseline_att[mode] = optical_att_limit_att(iot_app_data_optical_auto_adjust_att);
    g_sta_switch.baseline_valid[mode] = 1U;
    iot_app_optical_sta_function_nv_store();
}

/* 清除全部STA标定记录。 */
static void iot_app_optical_sta_clear_all(void)
{
    memset((uint8_t *)g_sta_records,
           0,
           sizeof(g_sta_records));

    iot_app_optical_sta_pending_clear();
    iot_app_optical_peak_gain_restore(0U);
    iot_app_optical_sta_nv_store();
}

/* 清除当前模式STA记录。 */
void iot_app_optical_sta_clear_current_mode(void)
{
    uint8_t mode;

    mode = iot_app_data_optical_current_mode;

    if (mode >= IOT_APP_OPTICAL_MODE_MAX)
    {
        return;
    }

    if ((!g_sta_records[mode].valid) &&
        (iot_app_optical_peak_gain_get() == 0U))
    {
        return;
    }

    memset((uint8_t *)&g_sta_records[mode],
           0,
           sizeof(g_sta_records[mode]));

    /* 饱和消除开启期间，当前 gain 本来就应保持关闭。 */
    if (!iot_app_data_peak_reduction_flag)
    {
        iot_app_optical_peak_gain_restore(0U);
    }

    iot_app_optical_sta_nv_store();
}

/* 应用指定模式STA记录。 */
void iot_app_optical_sta_apply_mode(uint8_t mode)
{
    int8_t att;

    if (mode >= IOT_APP_OPTICAL_MODE_MAX)
    {
        iot_app_optical_peak_gain_restore(0U);
        return;
    }

    /* 总开关关闭：保留记录，但当前模式完全不使用 STA。 */
    if (!g_sta_switch.enabled)
    {
        iot_app_optical_peak_gain_restore(0U);
        return;
    }

    /* 饱和消除生效期间暂停 STA 映射，但不删除保存的数据。 */
    if (iot_app_data_peak_reduction_flag)
    {
        iot_app_optical_peak_gain_restore(0U);
        return;
    }

    if (!g_sta_records[mode].valid)
    {
        iot_app_optical_peak_gain_restore(0U);
        return;
    }

    att = g_sta_records[mode].reference_att;

    iot_app_data_optical_auto_adjust_att = att;
    iot_app_data_optical_current_att = (att < 0) ? 0 : att;
    iot_app_data_optical_current_att_backup = att;

    iot_app_optical_peak_gain_restore(
        g_sta_records[mode].gain_percent_x100);
}

/* 在参考ADC附近执行STA锚定。 */
uint16_t iot_app_optical_sta_anchor_apply(uint8_t mode, uint16_t adc, uint16_t mapped_lux)
{
    uint16_t deadband;
    uint16_t reference_adc;
    uint16_t target_lux;
    uint16_t diff;

    if ((mode >= IOT_APP_OPTICAL_MODE_MAX) ||
        (!g_sta_switch.enabled) ||
        (iot_app_data_peak_reduction_flag) ||
        (g_att_search.running))
    {
        return mapped_lux;
    }

    deadband = (mode == IOT_APP_OPTICAL_MODE_MEGA) ?
        IOT_APP_OPTICAL_STA_ANCHOR_DEADBAND_MEGA :
        IOT_APP_OPTICAL_STA_ANCHOR_DEADBAND_OTHER;

    /* 新STA候选已经完成算法、但动画尚未结束时， */
    if (g_sta_candidate.valid &&
        (g_sta_candidate.mode == mode))
    {
        reference_adc = g_sta_candidate.reference_adc;
        target_lux = g_sta_candidate.target_lux;
    }
    else
    {
        if (!g_sta_records[mode].valid)
        {
            return mapped_lux;
        }

        reference_adc = g_sta_records[mode].reference_adc;
        target_lux = g_sta_records[mode].target_lux;
    }

    diff = (adc >= reference_adc) ?
        (uint16_t)(adc - reference_adc) :
        (uint16_t)(reference_adc - adc);

    /* 只在参考点附近钉住目标值。 */
    if (target_lux > iot_app_optical_get_mode_lux_max(mode))
    {
        target_lux = iot_app_optical_get_mode_lux_max(mode);
    }

    if (mapped_lux > iot_app_optical_get_mode_lux_max(mode))
    {
        mapped_lux = iot_app_optical_get_mode_lux_max(mode);
    }

    if (diff <= deadband)
    {
        return target_lux;
    }

    return mapped_lux;
}

/* 获取模式允许的STA参考光强范围。 */
static uint8_t iot_app_optical_sta_get_reference_lux_range(uint8_t mode, uint16_t *min_lux, uint16_t *max_lux)
{
    if ((min_lux == NULL) || (max_lux == NULL))
    {
        return 0U;
    }

    switch (mode)
    {
    case IOT_APP_OPTICAL_MODE_MEGA:
        *min_lux = IOT_APP_OPTICAL_STA_REFERENCE_LUX_MIN_MEGA;
        *max_lux = IOT_APP_OPTICAL_STA_REFERENCE_LUX_MAX_MEGA;
        return 1U;

    case IOT_APP_OPTICAL_MODE_SUPER:
        *min_lux = IOT_APP_OPTICAL_STA_REFERENCE_LUX_MIN_SUPER;
        *max_lux = IOT_APP_OPTICAL_STA_REFERENCE_LUX_MAX_SUPER;
        return 1U;

    case IOT_APP_OPTICAL_MODE_FINE:
        *min_lux = IOT_APP_OPTICAL_STA_REFERENCE_LUX_MIN_FINE;
        *max_lux = IOT_APP_OPTICAL_STA_REFERENCE_LUX_MAX_FINE;
        return 1U;

    case IOT_APP_OPTICAL_MODE_HIGH_SPEED:
        *min_lux = IOT_APP_OPTICAL_STA_REFERENCE_LUX_MIN_HSP;
        *max_lux = IOT_APP_OPTICAL_STA_REFERENCE_LUX_MAX_HSP;
        return 1U;

    default:
        *min_lux = 0U;
        *max_lux = 0U;
        return 0U;
    }
}

/* 处理STA失败并恢复状态。 */
static void iot_app_optical_sta_finish_failed(void)
{
    /* 候选STA尚未正式保存，失败时直接丢弃。 */
    iot_app_optical_sta_pending_clear();
    optical_att_restore_history();

    g_att_search.running = 0U;
    g_att_search.state = OPTICAL_ATT_STATE_IDLE;
    g_att_search.source = IOT_APP_OPTICAL_ADJUST_SOURCE_NONE;

    iot_app_data_peak_reduction_finish_flag = 0U;
    IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_STOP();

#ifdef _IOT_APP_DISPLAY_H
    iot_app_display_sta_failed_show();
#endif
}

/* 生成待最终验证的STA结果。 */
static void iot_app_optical_sta_commit(uint16_t finish_lux, uint16_t finish_adc)
{
    uint8_t mode;
    int8_t final_att;
    uint16_t requested_lux;
    uint16_t sta_reference_lux_min = 0U;
    uint16_t sta_reference_lux_max = 0U;
    uint8_t sta_reference_range_valid;
    uint32_t gain_percent_x100;
    uint32_t corrected_lux;

    mode = g_att_search.mode;
    final_att = optical_att_limit_att(
        g_att_search.current_att);

    if (mode >= IOT_APP_OPTICAL_MODE_MAX)
    {
        mode = iot_app_data_optical_current_mode;
    }

    sta_reference_range_valid =
        iot_app_optical_sta_get_reference_lux_range(
            mode,
            &sta_reference_lux_min,
            &sta_reference_lux_max);

    if ((!g_sta_switch.enabled) ||
        (!g_att_search.best_valid) ||
        (!sta_reference_range_valid) ||
        (finish_adc == 0U) ||
        (finish_lux <= sta_reference_lux_min) ||
        (finish_lux >= sta_reference_lux_max) ||
        (finish_lux >= g_att_search.saturation_lux))
    {
        iot_app_optical_sta_finish_failed();
        return;
    }

    requested_lux = g_att_search.sta_requested_lux;
    if (requested_lux > iot_app_optical_get_mode_lux_max(mode))
    {
        requested_lux = iot_app_optical_get_mode_lux_max(mode);
    }

    gain_percent_x100 =
        (((uint32_t)requested_lux *
          IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_SCALE) +
         ((uint32_t)finish_lux / 2UL)) /
        (uint32_t)finish_lux;

    if ((gain_percent_x100 < IOT_APP_OPTICAL_STA_GAIN_PERCENT_MIN) ||
        (gain_percent_x100 > IOT_APP_OPTICAL_STA_GAIN_PERCENT_MAX))
    {
        iot_app_optical_sta_finish_failed();
        return;
    }

    /* 在真正保存前反算一次补偿结果。 */
    corrected_lux =
        (((uint32_t)finish_lux * gain_percent_x100) +
         (IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_SCALE / 2UL)) /
        IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_SCALE;

    if (corrected_lux >
        (uint32_t)iot_app_optical_get_mode_lux_max(mode))
    {
        corrected_lux =
            (uint32_t)iot_app_optical_get_mode_lux_max(mode);
    }

    if (optical_abs_diff_u32(corrected_lux, requested_lux) >
        IOT_APP_OPTICAL_STA_FINAL_OUTPUT_TOLERANCE)
    {
        iot_app_optical_sta_finish_failed();
        return;
    }

    optical_sta_gain_build(requested_lux, finish_lux);

    /* 这里只建立候选记录并让候选比例/锚点先实际运行， */
    iot_app_optical_sta_pending_clear();
    g_sta_candidate.mode = mode;
    g_sta_candidate.reference_att = final_att;
    g_sta_candidate.reference_adc = finish_adc;
    g_sta_candidate.target_lux = requested_lux;
    g_sta_candidate.gain_percent_x100 =
        iot_app_optical_peak_gain_get();
    g_sta_candidate.finish_lux = finish_lux;
    g_sta_candidate.valid = 1U;

    /* 当前帧先同步目标；后续ADC刷新会验证候选映射的真实结果。 */
    iot_app_optical_trigger_lux = requested_lux;
    iot_app_data_optical_current_lux = requested_lux;
    iot_app_data_peak_reduction_finish_flag = 0U;
    iot_app_optical_peak_reduction_lux = finish_lux;

    g_att_search.running = 0U;
    g_att_search.state = OPTICAL_ATT_STATE_IDLE;

    /* source继续保留STA，直到动画结束正式成功或失败， */
    g_att_search.source = IOT_APP_OPTICAL_ADJUST_SOURCE_STA;

    IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_STOP();

    /* STA算法已经完成，立即执行最终显示值校验。 */
    #ifdef _IOT_APP_DISPLAY_H
    if (iot_app_optical_sta_animation_finish_validate())
    {
        /* V9中的 running_finish() 带动画结束许可锁， */
        iot_app_display_sta_running_finish();
    }
    #else
    (void)iot_app_optical_sta_animation_finish_validate();
    #endif
}

/* 查询STA运行状态。 */
bool iot_app_optical_sta_is_running(void)
{
    return ((g_att_search.running) &&
            (g_att_search.source ==
             IOT_APP_OPTICAL_ADJUST_SOURCE_STA)) ? true : false;
}

/* 处理STA超时。 */
void iot_app_optical_sta_timeout(void)
{
    if (!iot_app_optical_sta_is_running())
    {
        return;
    }

    iot_app_optical_sta_finish_failed();
}

/* 动画结束时验证实际显示结果。 */
bool iot_app_optical_sta_animation_finish_validate(void)
{
    uint8_t mode;

    /* 动画结束时算法仍未完成，直接按超时失败处理。 */
    if (iot_app_optical_sta_is_running())
    {
        iot_app_optical_sta_finish_failed();
        return false;
    }

    /* 没有候选记录，说明已被取消；显示层只需恢复主页。 */
    if (!g_sta_candidate.valid)
    {
        return true;
    }

    mode = g_sta_candidate.mode;

    /* 小改动的核心：动画结束这一刻，真正用于数码管显示的光强 */
    if ((!g_sta_switch.enabled) ||
        (mode >= IOT_APP_OPTICAL_MODE_MAX) ||
        (g_sta_candidate.target_lux >
         iot_app_optical_get_mode_lux_max(mode)) ||
        (iot_app_data_optical_current_mode != mode) ||
        (iot_app_data_optical_current_lux !=
         g_sta_candidate.target_lux))
    {
        iot_app_optical_sta_finish_failed();
        return false;
    }

    /* 实际显示值通过后，才覆盖当前模式旧STA并写入NV。 */
    g_sta_records[mode].valid = 1U;
    g_sta_records[mode].reference_att =
        g_sta_candidate.reference_att;
    g_sta_records[mode].reference_adc =
        g_sta_candidate.reference_adc;
    g_sta_records[mode].target_lux =
        g_sta_candidate.target_lux;
    g_sta_records[mode].gain_percent_x100 =
        g_sta_candidate.gain_percent_x100;

    iot_app_optical_sta_nv_store();

    /* 正式成功后，失败/取消路径不能再恢复旧ATT和旧比例。 */
    g_att_search.history_valid = 0U;
    g_att_search.history_persist_enable = 0U;
    g_att_search.source = IOT_APP_OPTICAL_ADJUST_SOURCE_NONE;

    iot_app_optical_sta_pending_clear();
    iot_app_data_flash_store();

    return true;
}

/* 启动或取消STA目标标定。 */
void iot_app_optical_sta_target_set_enable(bool enable)
{
    int8_t history_att;
    uint16_t history_gain_percent_x100;
    uint16_t requested_lux;

    /* 总开关关闭时，任何路径都不能启动 STA 搜索。 */
    if (enable && (!g_sta_switch.enabled))
    {
        return;
    }

    if (!enable)
    {
        if (((g_att_search.running) &&
             (g_att_search.source ==
              IOT_APP_OPTICAL_ADJUST_SOURCE_STA)) ||
            g_sta_candidate.valid)
        {
            iot_app_optical_sta_pending_clear();
            optical_att_restore_history();
        }

        g_att_search.running = 0U;
        g_att_search.state = OPTICAL_ATT_STATE_IDLE;
        g_att_search.source = IOT_APP_OPTICAL_ADJUST_SOURCE_NONE;

#ifdef _IOT_APP_DISPLAY_H
        iot_app_display_sta_running_finish();
#endif

        IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_STOP();
        iot_app_data_flash_store();
        return;
    }

    if (g_att_search.running ||
        g_sta_candidate.valid)
    {
        optical_att_cancel();
    }

    /* STA 与饱和消除不能同时工作；先正常关闭饱和消除。 */
    if (iot_app_data_peak_reduction_flag)
    {
        iot_app_optical_peak_reduction_enable(false);
    }

    /* 若总开关是在饱和消除期间打开，这里补记恢复后的原始 ATT。 */
    iot_app_optical_sta_function_capture_mode(
        iot_app_data_optical_current_mode);

    history_att = optical_att_limit_att(
        iot_app_data_optical_auto_adjust_att);
    history_gain_percent_x100 = iot_app_optical_peak_gain_get();

    /* 新 STA 搜索期间临时停用旧 STA 比例，取消时再恢复。 */
    optical_sta_gain_clear();

    memset((uint8_t *)&g_att_search,
           0,
           sizeof(g_att_search));

    g_att_search.running = 1U;
    g_att_search.source = IOT_APP_OPTICAL_ADJUST_SOURCE_STA;
    g_att_search.mode = iot_app_data_optical_current_mode;

    g_att_search.saved_att = history_att;
    g_att_search.saved_gain_x100 =
        history_gain_percent_x100;
    g_att_search.history_valid = 1U;
    g_att_search.history_persist_enable = 0U;

    g_att_search.current_att = history_att;
    g_att_search.best_att = history_att;
    g_att_search.best_error = 0xffffU;

    g_att_search.lux_tolerance =
        optical_att_get_lux_tolerance();
    g_att_search.saturation_lux =
        optical_att_get_saturation_lux();

    /* 硬件搜索目标继续使用安全饱和边界。 */
    g_att_search.search_target_lux =
        optical_att_get_target_lux();

    requested_lux = (uint16_t)iot_app_data_optical_current_sta;
    if (requested_lux >
        iot_app_optical_get_mode_lux_max(
            iot_app_data_optical_current_mode))
    {
        requested_lux =
            iot_app_optical_get_mode_lux_max(
                iot_app_data_optical_current_mode);
    }
    g_att_search.sta_requested_lux = requested_lux;

    iot_app_data_peak_reduction_finish_flag = 0U;

    optical_att_apply_att(history_att);
    IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_START();

#ifdef _IOT_APP_DISPLAY_H
    /* STA 与公共 ATT 状态机同时启动动画。 */
    iot_app_display_sta_running_show();
#endif
}

/* 计算32位无符号绝对差。 */
static uint32_t optical_abs_diff_u32(uint32_t a, uint32_t b)
{
    return (a >= b) ? (a - b) : (b - a);
}

/* 清除STA软件增益。 */
void optical_sta_gain_clear(void)
{
    g_sta_gain_x100 = 0U;
}

/* 读取增益，保留旧NV接口名称。 */
uint16_t iot_app_optical_peak_gain_get(void)
{
    return g_sta_gain_x100;
}

/* 恢复增益，保留旧NV接口名称。 */
void iot_app_optical_peak_gain_restore(uint16_t gain_percent_x100)
{
    if (gain_percent_x100 == 0U)
    {
        optical_sta_gain_clear();
    }
    else if (gain_percent_x100 <=
             (uint16_t)IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_MAX)
    {
        g_sta_gain_x100 = gain_percent_x100;
    }
    else
    {
        /* 旧NV或异常数据超过6倍时，按关闭补偿处理。 */
        optical_sta_gain_clear();
    }
}

/* 按目标与实际光强计算增益。 */
static void optical_sta_gain_build(uint16_t target_lux, uint16_t final_lux)
{
    uint32_t gain_percent_x100;

    optical_sta_gain_clear();

    if ((target_lux == 0U) || (final_lux == 0U))
    {
        return;
    }

    gain_percent_x100 =
        (((uint32_t)target_lux *
          IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_SCALE) +
         ((uint32_t)final_lux / 2U)) /
        (uint32_t)final_lux;

    if (gain_percent_x100 < IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_MIN)
    {
        gain_percent_x100 = IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_MIN;
    }
    else if (gain_percent_x100 > IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_MAX)
    {
        gain_percent_x100 = IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_MAX;
    }

    /* 100.00% 不需要保存，0 表示原样映射。 */
    if (gain_percent_x100 == IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_SCALE)
    {
        return;
    }

    g_sta_gain_x100 =
        (uint16_t)gain_percent_x100;
}

/* 应用STA软件增益。 */
uint16_t optical_sta_apply_gain(uint16_t lux)
{
    uint8_t mode;
    uint16_t target_lux;
    uint16_t gain_percent_x100;
    uint16_t mode_lux_max;
    uint32_t corrected_lux;

    mode = iot_app_data_optical_current_mode;

    if ((mode >= IOT_APP_OPTICAL_MODE_MAX) ||
        (!g_sta_switch.enabled) ||
        (iot_app_data_peak_reduction_flag) ||
        (g_att_search.running))
    {
        return lux;
    }

    mode_lux_max = iot_app_optical_get_mode_lux_max(mode);

    if (g_sta_candidate.valid &&
        (g_sta_candidate.mode == mode))
    {
        target_lux = g_sta_candidate.target_lux;
        gain_percent_x100 =
            g_sta_candidate.gain_percent_x100;
    }
    else
    {
        if (!g_sta_records[mode].valid)
        {
            return lux;
        }

        target_lux = g_sta_records[mode].target_lux;
        gain_percent_x100 =
            g_sta_records[mode].gain_percent_x100;
    }

    if (target_lux == 0U)
    {
        return 0U;
    }

    if (gain_percent_x100 == 0U)
    {
        return lux;
    }

    corrected_lux =
        (((uint32_t)lux *
          (uint32_t)gain_percent_x100) +
         (IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_SCALE / 2U)) /
        IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_SCALE;

    /* 必须按当前功率模式量程截断。 */
    if (corrected_lux > mode_lux_max)
    {
        corrected_lux = mode_lux_max;
    }

    return (uint16_t)corrected_lux;
}

/* 查询候选记录有效性。 */
uint8_t optical_sta_pending_valid(void) { return g_sta_candidate.valid; }

/* 检查候选记录是否属于其他模式。 */
uint8_t optical_sta_pending_other_mode(uint8_t mode) { return g_sta_candidate.valid && (g_sta_candidate.mode != mode); }

/* 读取指定模式有效参考ATT。 */
uint8_t optical_sta_reference_att(uint8_t mode, int8_t *att)
{
    if (g_sta_switch.enabled && g_sta_records[mode].valid && !iot_app_data_peak_reduction_flag)
    {
        *att = g_sta_records[mode].reference_att;
        return 1U;
    }
    return 0U;
}

/* 处理手动ATT变化对STA记录的影响。 */
void optical_sta_on_att_set(uint8_t mode, int8_t value)
{
    if ((mode < IOT_APP_OPTICAL_MODE_MAX) &&
        (g_sta_switch.enabled) &&
        (!g_att_search.running) &&
        (!iot_app_data_peak_reduction_flag) &&
        (g_sta_records[mode].valid) &&
        (value != g_sta_records[mode].reference_att))
    {
        memset((uint8_t *)&g_sta_records[mode],
               0,
               sizeof(g_sta_records[mode]));
        iot_app_optical_peak_gain_restore(0U);
        iot_app_optical_sta_nv_store();
    }

}

/* 清除STA相关状态。 */
void optical_sta_factory_reset(void)
{
    memset((uint8_t *)&g_sta_switch,
           0,
           sizeof(g_sta_switch));
    g_sta_switch.enabled =
        IOT_APP_OPTICAL_STA_FUNCTION_DEFAULT_ENABLE;
    iot_app_optical_sta_function_nv_store();

    iot_app_optical_sta_clear_all();

}

/* 公共搜索结束后进入STA确认流程。 */
void optical_sta_search_finish(void)
{
    uint8_t mode = g_att_search.mode;
    int8_t final_att;

        /* 没有有效best点时不能进入软件补偿，直接失败。 */
        if (!g_att_search.best_valid)
        {
            iot_app_optical_sta_finish_failed();
            return;
        }

        final_att = optical_att_limit_att(
            g_att_search.best_att);

        if (mode >= IOT_APP_OPTICAL_MODE_MAX)
        {
            mode = iot_app_data_optical_current_mode;
        }

        /* 关键修复：重新写入最终ATT并重新等待滤波链稳定。 */
        iot_app_data_optical_auto_adjust_att = final_att;
        iot_app_data_optical_current_att = (final_att < 0) ? 0 : final_att;
        iot_app_data_optical_current_att_backup = final_att;
        g_att_search.current_att = final_att;
        iot_app_optical_set_att(mode, final_att);

        g_att_search.settle_tick = 0U;
        g_att_search.sample_count = 0U;
        g_att_search.sta_final_confirm_count = 0U;
        g_att_search.sta_final_lux = 0U;
        g_att_search.sta_final_adc = 0U;
        g_att_search.state =
            OPTICAL_ATT_STATE_STA_FINAL_WAIT_SETTLE;
        return;
    }

/* 推进STA最终采样确认。 */
void optical_sta_final_process(void)
{
    uint16_t fast_lux, fast_adc, sample_span, final_diff_max, final_adc_diff_max;
    uint8_t median_index, index;
    switch (g_att_search.state)
    {
    case OPTICAL_ATT_STATE_STA_FINAL_WAIT_SETTLE:

        /* 最终ATT重新锁定后等待更长时间，给ADC及组合滤波历史充分刷新。 */
        if (g_att_search.settle_tick <
            IOT_APP_OPTICAL_STA_FINAL_SETTLE_TICK)
        {
            g_att_search.settle_tick++;
            return;
        }

        g_att_search.sample_count = 0U;
        g_att_search.state =
            OPTICAL_ATT_STATE_STA_FINAL_SAMPLE;
        return;

    case OPTICAL_ATT_STATE_STA_FINAL_SAMPLE:

        if (g_att_search.sample_count <
            OPTICAL_ATT_LUX_SAMPLE_COUNT)
        {
            index = g_att_search.sample_count;
            g_att_search.lux_samples[index] =
                iot_app_optical_raw_trigger_lux;
            g_att_search.adc_samples[index] =
                iot_app_data_optical_delta_adc_value;
            g_att_search.sample_count++;
        }

        if (g_att_search.sample_count <
            OPTICAL_ATT_LUX_SAMPLE_COUNT)
        {
            return;
        }

        median_index = optical_att_median3_index(
            g_att_search.lux_samples[0],
            g_att_search.lux_samples[1],
            g_att_search.lux_samples[2]);

        fast_lux = g_att_search.lux_samples[median_index];
        fast_adc = g_att_search.adc_samples[median_index];

        sample_span = optical_att_span3(
            g_att_search.lux_samples[0],
            g_att_search.lux_samples[1],
            g_att_search.lux_samples[2]);

        if (sample_span > OPTICAL_ATT_SAMPLE_STABLE_SPAN_MAX)
        {
            g_att_search.sample_count = 0U;
            g_att_search.settle_tick = 0U;
            g_att_search.state =
                OPTICAL_ATT_STATE_STA_FINAL_WAIT_SETTLE;
            return;
        }

        /* 第一轮只记录，第二轮必须与第一轮足够接近。 */
        if (g_att_search.sta_final_confirm_count == 0U)
        {
            g_att_search.sta_final_lux = fast_lux;
            g_att_search.sta_final_adc = fast_adc;
            g_att_search.sta_final_confirm_count = 1U;

            g_att_search.sample_count = 0U;
            g_att_search.settle_tick = 0U;
            g_att_search.state =
                OPTICAL_ATT_STATE_STA_FINAL_WAIT_SETTLE;
            return;
        }

        final_diff_max =
            (uint16_t)(g_att_search.lux_tolerance / 2U);
        if (final_diff_max < 5U)
        {
            final_diff_max = 5U;
        }

        final_adc_diff_max =
            (g_att_search.mode == IOT_APP_OPTICAL_MODE_MEGA) ?
            IOT_APP_OPTICAL_STA_ANCHOR_DEADBAND_MEGA :
            IOT_APP_OPTICAL_STA_ANCHOR_DEADBAND_OTHER;

        if ((optical_att_abs_diff_u16(
                 fast_lux,
                 g_att_search.sta_final_lux) >
             final_diff_max) ||
            (optical_att_abs_diff_u16(
                 fast_adc,
                 g_att_search.sta_final_adc) >
             final_adc_diff_max))
        {
            /* 两轮最终值不一致：不能成功。 */
            g_att_search.sta_final_lux = fast_lux;
            g_att_search.sta_final_adc = fast_adc;
            g_att_search.sta_final_confirm_count = 1U;

            g_att_search.sample_count = 0U;
            g_att_search.settle_tick = 0U;
            g_att_search.state =
                OPTICAL_ATT_STATE_STA_FINAL_WAIT_SETTLE;
            return;
        }

        /* 第二轮稳定确认通过，使用最新一组配对Lux/ADC提交。 */
        g_att_search.sta_final_confirm_count =
            IOT_APP_OPTICAL_STA_FINAL_CONFIRM_COUNT;
        iot_app_optical_sta_commit(fast_lux, fast_adc);
        return;

    default: return;
    }
}

/* 轮询STA业务。 */
void optical_sta_poll(void)
{

    static uint8_t sta_target_initialized = 0U;
    static uint8_t sta_target_mode = 0xffU;
    static uint16_t sta_target_backup = 0U;

    /* 饱和消除释放 ATT 后，完成之前延迟的 STA 关闭恢复。 */
    iot_app_optical_sta_function_restore_pending_process();

    /* 用户修改当前 STA 目标值时，旧单点关系立即失效。 */
    if ((!sta_target_initialized) ||
        (sta_target_mode != iot_app_data_optical_current_mode))
    {
        sta_target_initialized = 1U;
        sta_target_mode = iot_app_data_optical_current_mode;
        sta_target_backup = (uint16_t)iot_app_data_optical_current_sta;
    }
    else if ((!g_att_search.running) &&
             (!g_sta_candidate.valid) &&
             (sta_target_backup !=
              (uint16_t)iot_app_data_optical_current_sta))
    {
        sta_target_backup = (uint16_t)iot_app_data_optical_current_sta;
        iot_app_optical_sta_clear_current_mode();
    }

}
