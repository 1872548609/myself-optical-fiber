/* STA与饱和消除共用的ATT搜索、夹逼及历史恢复。 */

#include "main.h"
#include "iot_app_optical_mapping.h"
#include "iot_app_optical_sta.h"
#include "iot_app_optical_peak.h"
#include "iot_app_optical_att_adjust.h"

static void optical_att_update_best(uint16_t fast_lux, uint16_t fast_adc);
static uint8_t optical_att_predict_att(int8_t *next_att);

optical_att_search_t g_att_search;

/* 计算无符号光强绝对差。 */
uint16_t optical_att_abs_diff_u16(uint16_t a, uint16_t b)
{
    if (a >= b)
    {
        return a - b;
    }

    return b - a;
}

/* 限制ATT在自动调节范围内。 */
int8_t optical_att_limit_att(int16_t att)
{
    if (att < OPTICAL_ATT_MIN)
    {
        att = OPTICAL_ATT_MIN;
    }
    else if (att > OPTICAL_ATT_MAX)
    {
        att = OPTICAL_ATT_MAX;
    }

    return (int8_t)att;
}

/* 获取当前模式目标容差。 */
uint16_t optical_att_get_lux_tolerance(void)
{
    switch (iot_app_data_optical_current_mode)
    {
    case IOT_APP_OPTICAL_MODE_MEGA:
        return 120U;

    case IOT_APP_OPTICAL_MODE_SUPER:
        return 50U;

    case IOT_APP_OPTICAL_MODE_FINE:
        return 30U;

    case IOT_APP_OPTICAL_MODE_HIGH_SPEED:
        return 30U;

    default:
        return 50U;
    }
}

/* 计算饱和保护阈值。 */
uint16_t optical_att_get_saturation_lux(void)
{
    uint16_t lux_max;
    uint16_t margin;
    uint16_t tolerance;
    iot_app_optical_adc_to_lux_t *table;

    table = &iot_app_optical_adc_to_lux_table[
        iot_app_data_optical_current_mode];

    lux_max = table->lux_max;

    margin = lux_max / 20U;

    tolerance = optical_att_get_lux_tolerance();

    if (margin < (uint16_t)(tolerance * 2U))
    {
        margin = tolerance * 2U;
    }

    if (margin >= lux_max)
    {
        margin = lux_max / 4U;
    }

    return lux_max - margin;
}

/* 获取受饱和保护限制的STA搜索目标。 */
uint16_t optical_att_get_target_lux(void)
{
    uint16_t target_lux;
    uint16_t saturation_lux;
    uint16_t tolerance;
    iot_app_optical_adc_to_lux_t *table;

    table = &iot_app_optical_adc_to_lux_table[
        iot_app_data_optical_current_mode];

    /* 这里沿用你当前 STA 设定值。 */
    target_lux = iot_app_data_optical_current_sta;

    saturation_lux = optical_att_get_saturation_lux();
    tolerance = optical_att_get_lux_tolerance();

    if (target_lux < table->lux_min)
    {
        target_lux = table->lux_min;
    }

    /* STA 若设到接近最大映射值， */
    if (target_lux >= saturation_lux)
    {
        if (saturation_lux > tolerance)
        {
            target_lux = saturation_lux - tolerance;
        }
        else
        {
            target_lux = table->lux_min;
        }
    }

    return target_lux;
}

/* 返回三个样本中值的索引。 */
uint8_t optical_att_median3_index(uint16_t a, uint16_t b, uint16_t c)
{
    if (((a >= b) && (a <= c)) || ((a >= c) && (a <= b)))
    {
        return 0U;
    }

    if (((b >= a) && (b <= c)) || ((b >= c) && (b <= a)))
    {
        return 1U;
    }

    return 2U;
}

/* 计算三个样本的极差。 */
uint16_t optical_att_span3(uint16_t a, uint16_t b, uint16_t c)
{
    uint16_t min_value;
    uint16_t max_value;

    min_value = a;
    max_value = a;

    if (b < min_value)
    {
        min_value = b;
    }

    if (b > max_value)
    {
        max_value = b;
    }

    if (c < min_value)
    {
        min_value = c;
    }

    if (c > max_value)
    {
        max_value = c;
    }

    return max_value - min_value;
}

/* 应用搜索ATT并更新等待状态。 */
void optical_att_apply_att(int8_t att)
{
    att = optical_att_limit_att(att);

    g_att_search.current_att = att;

    iot_app_data_optical_auto_adjust_att = att;

    if (att < 0)
    {
        iot_app_data_optical_current_att = 0;
    }
    else
    {
        iot_app_data_optical_current_att = att;
    }

    iot_app_optical_set_att(
        iot_app_data_optical_current_mode,
        att);

    g_att_search.settle_tick = 0U;
    g_att_search.sample_count = 0U;
    g_att_search.target_match_count = 0U;

    g_att_search.state =
        OPTICAL_ATT_STATE_WAIT_SETTLE;
}

/* 记录最小目标误差及配对ADC。 */
static void optical_att_update_best(uint16_t fast_lux, uint16_t fast_adc)
{
    uint16_t error;

    if (fast_lux >= g_att_search.saturation_lux)
    {
        return;
    }

    error = optical_att_abs_diff_u16(
        fast_lux,
        g_att_search.search_target_lux);

    if ((!g_att_search.best_valid) || (error < g_att_search.best_error))
    {
        g_att_search.best_valid = 1U;
        g_att_search.best_att =
            g_att_search.current_att;
        g_att_search.best_lux = fast_lux;
        g_att_search.best_adc = fast_adc;
        g_att_search.best_error = error;
    }
}

/* 利用目标两侧记录预测下一ATT。 */
static uint8_t optical_att_predict_att(int8_t *next_att)
{
    int32_t numerator;
    int32_t denominator;
    int32_t predict_att;
    int16_t move;

    if (next_att == NULL)
    {
        return 0U;
    }

    if ((!g_att_search.above_target_valid) || (!g_att_search.below_target_valid))
    {
        return 0U;
    }

    /* 说明本次采样中 ATT -> 快速光强关系不单调。 */
    if (g_att_search.above_target_att <= g_att_search.below_target_att)
    {
        return 0U;
    }

    if (g_att_search.above_target_lux <= g_att_search.below_target_lux)
    {
        return 0U;
    }

    denominator =
        (int32_t)g_att_search.above_target_lux -
        (int32_t)g_att_search.below_target_lux;

    numerator =
        ((int32_t)g_att_search.search_target_lux -
         (int32_t)g_att_search.below_target_lux) *
        ((int32_t)g_att_search.above_target_att -
         (int32_t)g_att_search.below_target_att);

    /* 正数四舍五入。 */
    predict_att =
        (int32_t)g_att_search.below_target_att +
        (numerator + denominator / 2) / denominator;

    /* 限制单次移动范围。 */
    move =
        (int16_t)predict_att -
        (int16_t)g_att_search.current_att;

    if (move > OPTICAL_ATT_MAX_PREDICT_STEP)
    {
        predict_att =
            (int16_t)g_att_search.current_att +
            OPTICAL_ATT_MAX_PREDICT_STEP;
    }
    else if (move < -OPTICAL_ATT_MAX_PREDICT_STEP)
    {
        predict_att =
            (int16_t)g_att_search.current_att -
            OPTICAL_ATT_MAX_PREDICT_STEP;
    }

    *next_att = optical_att_limit_att(predict_att);

    return 1U;
}

/* 按饱和、容差及夹逼结果决定下一步。 */
void optical_att_decide(uint16_t fast_lux, uint16_t fast_adc, void (*finish)(void))
{
    int32_t signed_error;
    uint16_t abs_error;
    uint16_t saved_side_error;
    uint16_t current_side_error;
    int16_t next_att;
    int16_t att_distance;
    int8_t predict_att;
    uint8_t predict_ok;

    /* 限制搜索评估次数。 */
    if (g_att_search.evaluation_count >= OPTICAL_ATT_MAX_EVALUATE_COUNT)
    {
        finish();
        return;
    }

    g_att_search.evaluation_count++;

    /* 第一优先级：快速脱离映射饱和区。 */
    if (fast_lux >= g_att_search.saturation_lux)
    {
        next_att =(int16_t)g_att_search.current_att -OPTICAL_ATT_SATURATION_STEP;

        next_att = optical_att_limit_att(next_att);

        if (next_att == g_att_search.current_att)
        {
            finish();
            return;
        }

        optical_att_apply_att((int8_t)next_att);
        return;
    }

    /* 更新目标误差及最佳点。 */
    signed_error =(int32_t)fast_lux -(int32_t)g_att_search.search_target_lux;

    abs_error = optical_att_abs_diff_u16(fast_lux, g_att_search.search_target_lux);

    optical_att_update_best(fast_lux, fast_adc);

    /* 连续命中容差后结束搜索。 */
    if (abs_error <= g_att_search.lux_tolerance)
    {

        if (g_att_search.target_match_count <
            OPTICAL_ATT_MATCH_CONFIRM_COUNT)
        {
            g_att_search.target_match_count++;
        }

        if (g_att_search.target_match_count >= OPTICAL_ATT_MATCH_CONFIRM_COUNT)
        {
            finish();
            return;
        }

        g_att_search.sample_count = 0U;

        g_att_search.state =
            OPTICAL_ATT_STATE_SAMPLE;

        return;
    }

    g_att_search.target_match_count = 0U;

    /* 保存目标两侧最接近的采样点。 */
    if (signed_error > 0)
    {
        /* fast_lux 高于目标：光偏强。 */
        current_side_error = (uint16_t)signed_error;

        if (g_att_search.above_target_valid)
        {
            saved_side_error =g_att_search.above_target_lux -g_att_search.search_target_lux;
        }
        else
        {
            saved_side_error = 0xffffU;
        }

        if ((!g_att_search.above_target_valid) || (current_side_error < saved_side_error))
        {
            g_att_search.above_target_valid = 1U;

            g_att_search.above_target_att =g_att_search.current_att;

            g_att_search.above_target_lux = fast_lux;
        }
    }
    else
    {
        /* fast_lux 低于目标：光偏弱。 */
        current_side_error = (uint16_t)(-signed_error);

        if (g_att_search.below_target_valid)
        {
            saved_side_error =
                g_att_search.search_target_lux -
                g_att_search.below_target_lux;
        }
        else
        {
            saved_side_error = 0xffffU;
        }

        if ((!g_att_search.below_target_valid) || (current_side_error < saved_side_error))
        {
            g_att_search.below_target_valid = 1U;

            g_att_search.below_target_att =
                g_att_search.current_att;

            g_att_search.below_target_lux = fast_lux;
        }
    }

    /* 已经夹住目标则不会进入后面的未夹住粗调，进入到这一步这里面就回退出 */
    if (g_att_search.above_target_valid && g_att_search.below_target_valid)
    {

        att_distance =(int16_t)g_att_search.above_target_att -(int16_t)g_att_search.below_target_att;

        if (att_distance < 0)
        {
            att_distance = -att_distance;
        }

        /* 两个 ATT 相邻，目标落在硬件无法细分的两个点之间。 */
        if (att_distance <= 1)
        {
            finish();
            return;
        }

        predict_ok =optical_att_predict_att(&predict_att);

        if (predict_ok)
        {
            next_att = predict_att;
        }
        else
        {
            /* 曲线局部不单调或采样异常时， */
            if (signed_error > 0)
            {
                next_att =(int16_t)g_att_search.current_att - 1;
            }
            else
            {
                next_att =(int16_t)g_att_search.current_att + 1;
            }
        }

        /* 插值整数化后可能预测回当前 ATT 也按单步调整 */
        if (next_att == g_att_search.current_att)
        {
            if (signed_error > 0)
            {
                /* 光偏强，减 ATT。 */
                next_att--;
            }
            else
            {
                /* 光偏弱，加 ATT。 */
                next_att++;
            }
        }

        next_att = optical_att_limit_att(next_att);

        if (next_att == g_att_search.current_att)
        {
            finish();
            return;
        }

        optical_att_apply_att((int8_t)next_att);
        return;
    }

    /* 还没有获得目标另一侧点，只能粗调。 */
    if (signed_error > 0)
    {
        next_att =(int16_t)g_att_search.current_att -OPTICAL_ATT_COARSE_STEP;
    }
    else
    {
        next_att =(int16_t)g_att_search.current_att +OPTICAL_ATT_COARSE_STEP;
    }

    next_att = optical_att_limit_att(next_att);

    if (next_att == g_att_search.current_att)
    {
        finish();
        return;
    }

    optical_att_apply_att((int8_t)next_att);
}

uint16_t iot_app_optical_raw_trigger_lux = 0U;

/* 按搜索来源分发完成处理。 */
static void optical_att_search_finish(void)
{
    if (g_att_search.source == IOT_APP_OPTICAL_ADJUST_SOURCE_STA)
    {
        optical_sta_search_finish();
    }
    else
    {
        iot_app_optical_peak_finish();
    }
}

/* 推进公共搜索状态机。 */
void optical_att_search_process(void)
{
    uint16_t fast_lux;
    uint16_t fast_adc;
    uint16_t sample_span;
    uint8_t median_index;
    uint8_t index;

    if (!g_att_search.running)
    {
        IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_STOP();
        return;
    }

    /* 调节期间切换模式，旧目标失效。 */
    if (g_att_search.mode !=
        iot_app_data_optical_current_mode)
    {
        optical_att_cancel();
        return;
    }

    switch (g_att_search.state)
    {
    case OPTICAL_ATT_STATE_WAIT_SETTLE:

        if (g_att_search.settle_tick <
            OPTICAL_ATT_SETTLE_TICK)
        {
            g_att_search.settle_tick++;
            return;
        }

        g_att_search.sample_count = 0U;
        g_att_search.state =
            OPTICAL_ATT_STATE_SAMPLE;
        return;

    case OPTICAL_ATT_STATE_SAMPLE:

        if (g_att_search.sample_count <
            OPTICAL_ATT_LUX_SAMPLE_COUNT)
        {
            index = g_att_search.sample_count;

            /* Lux与ADC必须成对保存。 */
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
                OPTICAL_ATT_STATE_WAIT_SETTLE;
            return;
        }

        optical_att_decide(fast_lux, fast_adc, optical_att_search_finish);
        return;

    case OPTICAL_ATT_STATE_STA_FINAL_WAIT_SETTLE:
    case OPTICAL_ATT_STATE_STA_FINAL_SAMPLE:
        optical_sta_final_process();
        return;

    default:
        optical_att_cancel();
        return;
    }
}

/* 恢复搜索前ATT及增益。 */
void optical_att_restore_history(void)
{
    int8_t restore_att;
    uint8_t restore_mode;

    if (!g_att_search.history_valid)
    {
        return;
    }

    restore_att = g_att_search.saved_att;
    restore_mode = g_att_search.mode;

    if (restore_mode >= IOT_APP_OPTICAL_MODE_MAX)
    {
        restore_mode = iot_app_data_optical_current_mode;
    }

    iot_app_data_optical_auto_adjust_att = restore_att;
    iot_app_data_optical_current_att = (restore_att < 0) ? 0 : restore_att;
    iot_app_data_optical_current_att_backup = restore_att;

    /* 使用进入功能时记录的模式，避免模式切换时下发到错误模式。 */
    iot_app_optical_set_att(restore_mode, restore_att);
    g_att_search.current_att = restore_att;

    if (iot_app_optical_sta_function_is_enabled())
    {
        iot_app_optical_peak_gain_restore(
            g_att_search.saved_gain_x100);
    }
    else
    {
        /* STA 总开关已关闭，禁止历史恢复重新激活 STA 映射。 */
        iot_app_optical_peak_gain_restore(0U);
    }

    g_att_search.history_valid = 0U;
    g_att_search.history_persist_enable = 0U;
}

/* 取消公共搜索。 */
void optical_att_cancel(void)
{
    uint8_t source;
    uint8_t sta_cancel;

    source = g_att_search.source;
    sta_cancel = (uint8_t)(((source == IOT_APP_OPTICAL_ADJUST_SOURCE_STA) ||
                            optical_sta_pending_valid()) ? 1U : 0U);

    /* 取消、异常退出或模式切换：丢弃未提交候选， */
    iot_app_optical_sta_pending_clear();
    optical_att_restore_history();

    g_att_search.running = 0U;
    g_att_search.state = OPTICAL_ATT_STATE_IDLE;
    g_att_search.source = IOT_APP_OPTICAL_ADJUST_SOURCE_NONE;

    if (source == IOT_APP_OPTICAL_ADJUST_SOURCE_PEAK)
    {
        iot_app_data_peak_reduction_flag = 0U;
        iot_app_data_peak_reduction_finish_flag = 0U;
    }
#ifdef _IOT_APP_DISPLAY_H
    else if (sta_cancel)
    {
        /* 模式切换、总开关关闭等取消路径必须同步关闭STA动画。 */
        iot_app_display_sta_running_finish();
    }
#endif

    IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_STOP();
    iot_app_optical_sta_function_restore_pending_process();
    iot_app_data_flash_store();
}
