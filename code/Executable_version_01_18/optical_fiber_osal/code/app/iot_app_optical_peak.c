/* 饱和消除入口、完成处理及历史记录。 */

#include "main.h"
#include "iot_app_optical_mapping.h"
#include "iot_app_optical_sta.h"
#include "iot_app_optical_peak.h"
#include "iot_app_optical_att_adjust.h"

static uint16_t iot_app_optical_get_peak_reduction_target(void);

#define IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_MIN         1667UL
#define IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_MAX        60000UL
#define IOT_APP_OPTICAL_PEAK_HISTORY_NV_MAGIC        0xA5UL
#define IOT_APP_OPTICAL_PEAK_HISTORY_NV_MAGIC_SHIFT  24U
#define IOT_APP_OPTICAL_PEAK_HISTORY_NV_GAIN_SHIFT    8U
#define IOT_APP_OPTICAL_STA_GAIN_PERCENT_MIN            1667UL
#define IOT_APP_OPTICAL_STA_GAIN_PERCENT_MAX           60000UL

uint32_t iot_app_optical_peak_reduction_lux = 0U;

/* 恢复出厂时清除调节状态并恢复默认ATT。 */
void iot_app_optical_peak_factory_reset(void)
{
#ifdef _IOT_APP_DISPLAY_H
    /* 恢复出厂时若STA动画仍在运行，先释放显示状态。 */
    iot_app_display_sta_running_finish();
#endif

    IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_STOP();

    memset((uint8_t *)&g_att_search,
           0,
           sizeof(g_att_search));

    g_att_search.state = OPTICAL_ATT_STATE_IDLE;
    g_att_search.source = IOT_APP_OPTICAL_ADJUST_SOURCE_NONE;

    iot_app_data_peak_reduction_flag =
        IOT_APP_DATA_DEFAULT_PEAK_REDUCTION_FLAG;
    iot_app_data_peak_reduction_finish_flag =
        IOT_APP_DATA_DEFAULT_PEAK_REDUCTION_FINISH_FLAG;
    iot_app_data_peak_reduction_last_att =
        IOT_APP_DATA_DEFAULT_PEAK_REDUCTION_LAST_ATT;

    optical_sta_factory_reset();

    iot_app_data_optical_auto_adjust_att =
        IOT_APP_DATA_DEFAULT_AUTO_ADJUST_ATT;
    iot_app_data_optical_current_att = IOT_APP_DATA_DEFAULT_ATT;
    iot_app_data_optical_current_att_backup =
        IOT_APP_DATA_DEFAULT_AUTO_ADJUST_ATT;

    iot_app_optical_set_att(
        iot_app_data_optical_current_mode,
        iot_app_data_optical_auto_adjust_att);

    iot_app_optical_peak_reduction_lux = 0U;
}

/* 打包饱和消除前ATT及增益。 */
uint32_t iot_app_optical_peak_history_nv_get(void)
{
    uint32_t packed_history;

    if ((!g_att_search.history_valid) ||
        (!g_att_search.history_persist_enable) ||
        (!iot_app_data_peak_reduction_flag))
    {
        return 0U;
    }

    packed_history =
        ((uint32_t)(uint8_t)g_att_search.saved_att) |
        ((uint32_t)g_att_search.saved_gain_x100 <<
            IOT_APP_OPTICAL_PEAK_HISTORY_NV_GAIN_SHIFT) |
        (IOT_APP_OPTICAL_PEAK_HISTORY_NV_MAGIC <<
            IOT_APP_OPTICAL_PEAK_HISTORY_NV_MAGIC_SHIFT);

    return packed_history;
}

/* 校验并恢复历史记录。 */
void iot_app_optical_peak_history_nv_restore(uint32_t packed_history)
{
    uint8_t magic;
    int8_t history_att;
    uint16_t history_gain_percent_x100;

    magic = (uint8_t)(
        packed_history >> IOT_APP_OPTICAL_PEAK_HISTORY_NV_MAGIC_SHIFT);

    history_att = (int8_t)(uint8_t)(packed_history & 0xffUL);

    history_gain_percent_x100 = (uint16_t)(
        (packed_history >> IOT_APP_OPTICAL_PEAK_HISTORY_NV_GAIN_SHIFT) &
        0xffffUL);

    if ((!iot_app_data_peak_reduction_flag) ||
        (magic != (uint8_t)IOT_APP_OPTICAL_PEAK_HISTORY_NV_MAGIC) ||
        (history_att < OPTICAL_ATT_MIN) ||
        (history_att > OPTICAL_ATT_MAX) ||
        ((history_gain_percent_x100 != 0U) &&
         ((history_gain_percent_x100 <
           IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_MIN) ||
          (history_gain_percent_x100 >
           IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_MAX))))
    {
        g_att_search.saved_att = 0;
        g_att_search.saved_gain_x100 = 0U;
        g_att_search.history_valid = 0U;
        g_att_search.history_persist_enable = 0U;
        return;
    }

    g_att_search.saved_att = history_att;
    g_att_search.saved_gain_x100 =
        history_gain_percent_x100;
    g_att_search.history_valid = 1U;
    g_att_search.history_persist_enable = 1U;

    /* data[3] 已先恢复当前功率模式，因此这里补回历史所属模式。 */
    g_att_search.mode = iot_app_data_optical_current_mode;
}

/* 结束饱和消除并锁定最终ATT。 */
void iot_app_optical_peak_finish(void)
{
    uint8_t mode;
    int8_t final_att;
    uint16_t finish_lux;

    mode = g_att_search.mode;

    /* 饱和消除保持原来的完成方式。 */
    if (g_att_search.best_valid)
    {
        final_att = g_att_search.best_att;
        finish_lux = g_att_search.best_lux;
    }
    else
    {
        final_att = g_att_search.current_att;
        finish_lux = iot_app_optical_raw_trigger_lux;
    }

    final_att = optical_att_limit_att(final_att);

    iot_app_data_optical_auto_adjust_att = final_att;
    iot_app_data_optical_current_att = (final_att < 0) ? 0 : final_att;
    iot_app_data_optical_current_att_backup = final_att;

    if (mode >= IOT_APP_OPTICAL_MODE_MAX)
    {
        mode = iot_app_data_optical_current_mode;
    }

    iot_app_optical_set_att(mode, final_att);
    g_att_search.current_att = final_att;

    optical_sta_gain_clear();
    iot_app_optical_peak_reduction_lux = finish_lux;

    if (iot_app_data_peak_reduction_flag)
    {
        iot_app_data_peak_reduction_finish_flag = 1U;
    }

    g_att_search.running = 0U;
    g_att_search.state = OPTICAL_ATT_STATE_IDLE;
    g_att_search.source = IOT_APP_OPTICAL_ADJUST_SOURCE_NONE;

    IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_STOP();
    iot_app_data_flash_store();
}

/* 开启或关闭饱和消除。 */
void iot_app_optical_peak_reduction_enable(bool enable)
{
    int8_t history_att;
    uint16_t history_gain_percent_x100;
    uint16_t peak_target_lux;

    if (!enable)
    {
        optical_att_restore_history();

        g_att_search.running = 0U;
        g_att_search.state = OPTICAL_ATT_STATE_IDLE;
        g_att_search.source = IOT_APP_OPTICAL_ADJUST_SOURCE_NONE;

        iot_app_data_peak_reduction_flag = 0U;
        iot_app_data_peak_reduction_finish_flag = 0U;

        IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_STOP();
        iot_app_optical_sta_function_restore_pending_process();
        iot_app_data_flash_store();
        return;
    }

    /* 其他调整或STA候选确认正在占用ATT时，先按其自身规则取消。 */
    if (g_att_search.running ||
        optical_sta_pending_valid())
    {
        optical_att_cancel();
    }

    peak_target_lux = iot_app_optical_get_peak_reduction_target();

    /* 启动条件使用未经过 STA 映射的原始快速光强。 */
    if (iot_app_optical_raw_trigger_lux < peak_target_lux)
    {
        iot_app_data_peak_reduction_flag = 0U;
        iot_app_data_peak_reduction_finish_flag = 0U;

         iot_app_data_flash_store();      // 必须追加保存

        return;
    }

    history_att = optical_att_limit_att(
        iot_app_data_optical_auto_adjust_att);
    history_gain_percent_x100 = iot_app_optical_peak_gain_get();

    /* 饱和消除期间暂停 STA 比例，但保留分模式 STA 记录。 */
    optical_sta_gain_clear();

    memset((uint8_t *)&g_att_search,
           0,
           sizeof(g_att_search));

    g_att_search.running = 1U;
    g_att_search.source = IOT_APP_OPTICAL_ADJUST_SOURCE_PEAK;
    g_att_search.mode = iot_app_data_optical_current_mode;

    g_att_search.saved_att = history_att;
    g_att_search.saved_gain_x100 =
        history_gain_percent_x100;
    g_att_search.history_valid = 1U;
    g_att_search.history_persist_enable = 1U;

    g_att_search.current_att = history_att;
    g_att_search.best_att = history_att;
    g_att_search.best_error = 0xffffU;

    g_att_search.lux_tolerance =
        optical_att_get_lux_tolerance();
    g_att_search.saturation_lux =
        optical_att_get_saturation_lux();
    g_att_search.search_target_lux = peak_target_lux;
    g_att_search.sta_requested_lux = peak_target_lux;

    iot_app_data_peak_reduction_last_att = history_att;
    iot_app_data_peak_reduction_flag = 1U;
    iot_app_data_peak_reduction_finish_flag = 0U;

    iot_app_data_flash_store();

    optical_att_apply_att(history_att);
    IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_START();
}

/* 获取当前模式饱和消除目标。 */
static uint16_t iot_app_optical_get_peak_reduction_target(void)
{
    switch(iot_app_data_optical_current_mode)
    {
        case IOT_APP_OPTICAL_MODE_FINE:
        case IOT_APP_OPTICAL_MODE_HIGH_SPEED:
            return 2000;                        // 目标值2000
        case IOT_APP_OPTICAL_MODE_SUPER:
            return 4000;                        // 目标值4000
        case IOT_APP_OPTICAL_MODE_MEGA:
            return 5000;                        // 目标值5000
        default:
            return 4000;
    }
}
