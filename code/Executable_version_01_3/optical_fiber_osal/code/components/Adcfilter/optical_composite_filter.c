#include "main.h"
#include "optical_composite_filter.h"
#include <string.h>

#if (OPTICAL_COMPOSITE_FILTER_RTT_ENABLE != 0U)
#include "SEGGER_RTT.h"
#endif

typedef struct
{
    uint16_t window_size;
    int32_t  k_enter_scaled;
    int32_t  k_exit_scaled;
    int32_t  alpha_num;
    int32_t  alpha_den;
    uint8_t  enabled;
} optical_composite_config_t;

static optical_composite_config_t optical_composite_get_config(uint8_t mode)
{
    optical_composite_config_t cfg;

    cfg.window_size = OPTICAL_COMPOSITE_K_WINDOW_MEGA;
    cfg.k_enter_scaled = OPTICAL_COMPOSITE_K_ENTER_MEGA;
    cfg.k_exit_scaled = OPTICAL_COMPOSITE_K_EXIT_MEGA;
    cfg.alpha_num = OPTICAL_COMPOSITE_LPF_ALPHA_NUM_MEGA;
    cfg.alpha_den = OPTICAL_COMPOSITE_LPF_ALPHA_DEN_MEGA;
    cfg.enabled = 0U;

    switch (mode)
    {
        case IOT_APP_OPTICAL_MODE_MEGA:
            cfg.window_size = OPTICAL_COMPOSITE_K_WINDOW_MEGA;
            cfg.k_enter_scaled = OPTICAL_COMPOSITE_K_ENTER_MEGA;
            cfg.k_exit_scaled = OPTICAL_COMPOSITE_K_EXIT_MEGA;
            cfg.alpha_num = OPTICAL_COMPOSITE_LPF_ALPHA_NUM_MEGA;
            cfg.alpha_den = OPTICAL_COMPOSITE_LPF_ALPHA_DEN_MEGA;
            cfg.enabled = OPTICAL_COMPOSITE_FILTER_ENABLE_MEGA;
            break;

        case IOT_APP_OPTICAL_MODE_SUPER:
            cfg.window_size = OPTICAL_COMPOSITE_K_WINDOW_SUPER;
            cfg.k_enter_scaled = OPTICAL_COMPOSITE_K_ENTER_SUPER;
            cfg.k_exit_scaled = OPTICAL_COMPOSITE_K_EXIT_SUPER;
            cfg.alpha_num = OPTICAL_COMPOSITE_LPF_ALPHA_NUM_SUPER;
            cfg.alpha_den = OPTICAL_COMPOSITE_LPF_ALPHA_DEN_SUPER;
            cfg.enabled = OPTICAL_COMPOSITE_FILTER_ENABLE_SUPER;
            break;

        case IOT_APP_OPTICAL_MODE_FINE:
            cfg.window_size = OPTICAL_COMPOSITE_K_WINDOW_FINE;
            cfg.k_enter_scaled = OPTICAL_COMPOSITE_K_ENTER_FINE;
            cfg.k_exit_scaled = OPTICAL_COMPOSITE_K_EXIT_FINE;
            cfg.alpha_num = OPTICAL_COMPOSITE_LPF_ALPHA_NUM_FINE;
            cfg.alpha_den = OPTICAL_COMPOSITE_LPF_ALPHA_DEN_FINE;
            cfg.enabled = OPTICAL_COMPOSITE_FILTER_ENABLE_FINE;
            break;

        case IOT_APP_OPTICAL_MODE_HIGH_SPEED:
            cfg.window_size = OPTICAL_COMPOSITE_K_WINDOW_HSP;
            cfg.k_enter_scaled = OPTICAL_COMPOSITE_K_ENTER_HSP;
            cfg.k_exit_scaled = OPTICAL_COMPOSITE_K_EXIT_HSP;
            cfg.alpha_num = OPTICAL_COMPOSITE_LPF_ALPHA_NUM_HSP;
            cfg.alpha_den = OPTICAL_COMPOSITE_LPF_ALPHA_DEN_HSP;
            cfg.enabled = OPTICAL_COMPOSITE_FILTER_ENABLE_HSP;
            break;

        default:
            cfg.enabled = 0U;
            break;
    }

    if (cfg.window_size > OPTICAL_COMPOSITE_K_WINDOW_CAPACITY)
    {
        cfg.window_size = OPTICAL_COMPOSITE_K_WINDOW_CAPACITY;
    }

    if (cfg.k_enter_scaled < 0)
    {
        cfg.k_enter_scaled = -cfg.k_enter_scaled;
    }

    if (cfg.k_exit_scaled < 0)
    {
        cfg.k_exit_scaled = -cfg.k_exit_scaled;
    }

    if (cfg.k_exit_scaled > cfg.k_enter_scaled)
    {
        cfg.k_exit_scaled = cfg.k_enter_scaled;
    }

    if (cfg.alpha_num < 0)
    {
        cfg.alpha_num = 0;
    }

    if (cfg.alpha_num > cfg.alpha_den)
    {
        cfg.alpha_num = cfg.alpha_den;
    }

    return cfg;
}

void optical_composite_filter_reset(optical_composite_filter_t *filter)
{
    if (filter == 0)
    {
        return;
    }

    memset(filter, 0, sizeof(*filter));
    filter->mode_backup = 0xffU;
}

void optical_composite_filter_init(optical_composite_filter_t *filter)
{
    optical_composite_filter_reset(filter);
}

static uint16_t optical_composite_lpf_to_u16(int64_t low_pass_scaled)
{
    int64_t value;

    if (low_pass_scaled <= 0)
    {
        return 0U;
    }

    value = (low_pass_scaled + (OPTICAL_COMPOSITE_FIXED_SCALE / 2L)) /
            OPTICAL_COMPOSITE_FIXED_SCALE;

    if (value > 65535L)
    {
        value = 65535L;
    }

    return (uint16_t)value;
}

static void optical_composite_lpf_update(
    optical_composite_filter_t *filter,
    uint16_t input,
    const optical_composite_config_t *cfg)
{
    int64_t target_scaled;
    int64_t error_scaled;

    target_scaled = (int64_t)input * OPTICAL_COMPOSITE_FIXED_SCALE;

    if (filter->low_pass_initialized == 0U)
    {
        filter->low_pass_scaled = target_scaled;
        filter->low_pass_initialized = 1U;
        return;
    }

    error_scaled = target_scaled - filter->low_pass_scaled;

    filter->low_pass_scaled +=
        (error_scaled * (int64_t)cfg->alpha_num) /
        (int64_t)cfg->alpha_den;
}

static void optical_composite_k_push(
    optical_composite_filter_t *filter,
    uint16_t input,
    uint16_t window_size)
{
    filter->k_data[filter->k_write_index] = input;

    filter->k_write_index++;
    if (filter->k_write_index >= window_size)
    {
        filter->k_write_index = 0U;
    }

    if (filter->k_count < window_size)
    {
        filter->k_count++;
    }
}

static int32_t optical_composite_k_calculate(
    const optical_composite_filter_t *filter,
    uint16_t window_size)
{
    uint16_t i;
    uint16_t index;
    int64_t sum_x;
    int64_t sum_y;
    int64_t sum_xy;
    int64_t sum_x2;
    int64_t numerator;
    int64_t denominator;
    int64_t scaled_numerator;

    if ((filter == 0) ||
        (window_size < 2U) ||
        (filter->k_count < window_size))
    {
        return 0;
    }

    sum_x = 0;
    sum_y = 0;
    sum_xy = 0;
    sum_x2 = 0;

    /*
     * 缓冲区满后，k_write_index 指向最旧值。
     * 按“最旧 -> 最新”的时间顺序配置 x=0..N-1。
     */
    index = filter->k_write_index;

    for (i = 0U; i < window_size; i++)
    {
        int64_t x;
        int64_t y;

        x = (int64_t)i;
        y = (int64_t)filter->k_data[index];

        sum_x += x;
        sum_y += y;
        sum_xy += x * y;
        sum_x2 += x * x;

        index++;
        if (index >= window_size)
        {
            index = 0U;
        }
    }

    numerator =
        (int64_t)window_size * sum_xy -
        sum_x * sum_y;

    denominator =
        (int64_t)window_size * sum_x2 -
        sum_x * sum_x;

    if (denominator <= 0)
    {
        return 0;
    }

    scaled_numerator = numerator * OPTICAL_COMPOSITE_FIXED_SCALE;

    /* 有符号四舍五入。 */
    if (scaled_numerator >= 0)
    {
        scaled_numerator += denominator / 2;
    }
    else
    {
        scaled_numerator -= denominator / 2;
    }

    return (int32_t)(scaled_numerator / denominator);
}

static int32_t optical_composite_abs_i32(int32_t value)
{
    if (value >= 0)
    {
        return value;
    }

    /* 当前 K 的实际范围远小于 INT32_MIN。 */
    return -value;
}

#if (OPTICAL_COMPOSITE_FILTER_RTT_ENABLE != 0U)
static void optical_composite_debug_print(
    optical_composite_filter_t *filter,
    uint16_t first_stage,
    uint16_t low_pass,
    uint16_t output,
    uint8_t mode)
{
    filter->rtt_div_count++;

    if (filter->rtt_div_count < OPTICAL_COMPOSITE_FILTER_RTT_DIV)
    {
        return;
    }

    filter->rtt_div_count = 0U;

    SEGGER_RTT_printf(
        0,
        "CF,mode:%u,f1:%u,kx1000:%ld,fast:%u,lpf:%u,out:%u\r\n",
        (unsigned int)mode,
        (unsigned int)first_stage,
        (long)filter->k_scaled,
        (unsigned int)filter->fast_mode,
        (unsigned int)low_pass,
        (unsigned int)output);
}
#endif

uint16_t optical_composite_filter_update(
    optical_composite_filter_t *filter,
    uint16_t first_stage_value,
    uint8_t mode)
{
    optical_composite_config_t cfg;
    uint16_t low_pass_value;
    uint16_t output;
    int32_t abs_k;

    if (filter == 0)
    {
        return first_stage_value;
    }

    if (filter->mode_backup != mode)
    {
        optical_composite_filter_reset(filter);
        filter->mode_backup = mode;
    }

    cfg = optical_composite_get_config(mode);

#if (OPTICAL_COMPOSITE_FILTER_ENABLE == 0U)
    cfg.enabled = 0U;
#endif

    if (cfg.enabled == 0U)
    {
        /* 关闭模式完全旁路：不更新 K，也不更新低通。 */
        filter->last_output = first_stage_value;
        return first_stage_value;
    }

    /* 每次一级滤波结果到来，都持续更新二级低通。 */
    optical_composite_lpf_update(filter, first_stage_value, &cfg);

    /* 最近 N 点环形队列，新值覆盖最旧值。 */
    optical_composite_k_push(filter, first_stage_value, cfg.window_size);

    /* 窗口未满时，直接输出最新一级滤波值。 */
    if (filter->k_count < cfg.window_size)
    {
        filter->k_scaled = 0;
        filter->last_output = first_stage_value;

#if (OPTICAL_COMPOSITE_FILTER_RTT_ENABLE != 0U)
        optical_composite_debug_print(
            filter,
            first_stage_value,
            optical_composite_lpf_to_u16(filter->low_pass_scaled),
            first_stage_value,
            mode);
#endif
        return first_stage_value;
    }

    filter->k_scaled =
        optical_composite_k_calculate(filter, cfg.window_size);

    abs_k = optical_composite_abs_i32(filter->k_scaled);

    if (filter->fast_mode == 0U)
    {
        /* 单次达到进入阈值，立即进入快速通道。 */
        if (abs_k >= cfg.k_enter_scaled)
        {
            filter->fast_mode = 1U;
        }
    }
    else
    {
        /* 单次低于退出阈值，立即退出快速通道。 */
        if (abs_k <= cfg.k_exit_scaled)
        {
            filter->fast_mode = 0U;

#if (OPTICAL_COMPOSITE_LPF_SYNC_ON_FAST_EXIT != 0U)
            /*
             * 可选功能：退出快速状态时，把二级低通状态同步为当前一级值。
             *
             * 开启后可以避免切回稳定通道时输出回到滞后的低通值；
             * 但这会覆盖低通历史。若 K 在阈值附近反复进出快速模式，
             * 低通累计可能被多次重置。
             */
            filter->low_pass_scaled =
                (int64_t)first_stage_value *
                OPTICAL_COMPOSITE_FIXED_SCALE;
#else
            /*
             * 保留二级低通历史。
             * optical_composite_lpf_update() 在快速模式期间仍然每次更新，
             * 所以退出快速模式时直接继续使用已经累计的低通状态。
             */
#endif
        }
    }

    low_pass_value =
        optical_composite_lpf_to_u16(filter->low_pass_scaled);

    if (filter->fast_mode != 0U)
    {
        output = first_stage_value;
    }
    else
    {
        output = low_pass_value;
    }

    filter->last_output = output;

#if (OPTICAL_COMPOSITE_FILTER_RTT_ENABLE != 0U)
    optical_composite_debug_print(
        filter,
        first_stage_value,
        low_pass_value,
        output,
        mode);
#endif

    return output;
}

int32_t optical_composite_filter_get_k_scaled(
    const optical_composite_filter_t *filter)
{
    if (filter == 0)
    {
        return 0;
    }

    return filter->k_scaled;
}

uint8_t optical_composite_filter_is_fast(
    const optical_composite_filter_t *filter)
{
    if (filter == 0)
    {
        return 0U;
    }

    return filter->fast_mode;
}
