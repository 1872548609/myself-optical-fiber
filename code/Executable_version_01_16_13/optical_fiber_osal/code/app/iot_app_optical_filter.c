#include "iot_app_optical_zero.h"
/* ADC帧滤波、一级死区及显示平滑。 */

#include <stdint.h>
#include "hal_types.h"
#include "iot_app_common_data.h"
#include "iot_app_optical_mapping.h"
#include "iot_app_optical_filter.h"
#include "optical_composite_filter.h"
#include <string.h>

#define IOT_APP_OPTICAL_FIRST_ORDER_FILTER_ALPHA                    5

/* 计算32位无符号绝对差。 */
static uint32_t optical_abs_diff_u32(uint32_t a, uint32_t b)
{
    return (a >= b) ? (a - b) : (b - a);
}

/* MEGA：各点位滑动平均 → 帧中值 → 24帧截尾平均。 */

#define IOT_APP_OPTICAL_SLOT_MOVING_AVG_WINDOW        5U
#define IOT_APP_OPTICAL_ROBUST_FRAME_COUNT            24U
#define IOT_APP_OPTICAL_ROBUST_TRIM_COUNT             (IOT_APP_OPTICAL_ROBUST_FRAME_COUNT / 4U)
#define IOT_APP_OPTICAL_ROBUST_VALID_COUNT            (IOT_APP_OPTICAL_ROBUST_FRAME_COUNT / 2U)

/* 其他模式：截尾窗口、截尾数量及死区。 */
#define IOT_APP_OPTICAL_OTHER_FILTER_WINDOW_SIZE    8U
#define IOT_APP_OPTICAL_OTHER_FILTER_TRIM_SIZE       2U
#define IOT_APP_OPTICAL_OTHER_FILTER_DEADBAND        3U

/* 其他模式滑动窗口。 */
#define WINDOW_SIZE 5

/* 帧合并方式：1=中值，0=平均。 */
#define IOT_APP_OPTICAL_FRAME_REDUCE_USE_MEDIAN       1U

/* MEGA一级ADC死区。 */
#define OPTICAL_ADC_RESULT_DEADBAND                   4U

typedef struct
{
    uint16_t data[IOT_APP_OPTICAL_SLOT_MOVING_AVG_WINDOW];
    uint32_t sum;
    uint8_t  index;
    uint8_t  count;
} optical_moving_avg_u16_t;

static optical_moving_avg_u16_t optical_slot_avg[IOT_APP_OPTICAL_FRAME_SLOT_COUNT];
static uint16_t optical_frame_adc_data[IOT_APP_OPTICAL_ROBUST_FRAME_COUNT];
static uint16_t optical_frame_adc_sorted[IOT_APP_OPTICAL_ROBUST_FRAME_COUNT];
static uint8_t  optical_frame_adc_index = 0U;
static uint8_t  optical_frame_adc_count = 0U;
static uint8_t  optical_adc_filter_mode_backup = 0xffU;

static uint32_t buffer[WINDOW_SIZE] = {0};
static uint32_t buffer_sum = 0;
static uint8_t  buffer_index = 0;
static uint8_t  buffer_init = 0;

/* 可选组合滤波，开关由组合滤波模块控制。 */
static optical_composite_filter_t optical_composite_filter;

/* 一级死区基准独立于组合滤波输出。 */
static uint32_t optical_adc_first_stage_deadband_value = 0U;
static uint8_t  optical_adc_first_stage_deadband_initialized = 0U;
/* ATT或模式变化时复位MEGA历史及组合滤波。 */

/* 复位指定滤波历史及采样帧。 */
void optical_adc_filter_reset(void)
{
    memset((uint8_t *)optical_slot_avg,
           0,
           sizeof(optical_slot_avg));

    memset((uint8_t *)optical_frame_adc_data,
           0,
           sizeof(optical_frame_adc_data));

    optical_frame_adc_index = 0U;
    optical_frame_adc_count = 0U;

    optical_adc_filter_mode_backup =
        iot_app_data_optical_current_mode;

    /* 丢弃未完成的采样帧。 */
    optical_adc_capture_reset();

    optical_composite_filter_reset(&optical_composite_filter);
    optical_adc_first_stage_deadband_value = 0U;
    optical_adc_first_stage_deadband_initialized = 0U;
}

/* 点位滑动平均。 */

/* 更新点位滑动平均。 */
static uint32_t optical_moving_sum_u16_push(optical_moving_avg_u16_t *avg, uint16_t new_sample)
{
    if (avg == 0)
    {
        return new_sample;
    }

    if (avg->count < IOT_APP_OPTICAL_SLOT_MOVING_AVG_WINDOW)
    {
        avg->data[avg->index] = new_sample;
        avg->sum += new_sample;

        avg->index++;
        if (avg->index >= IOT_APP_OPTICAL_SLOT_MOVING_AVG_WINDOW)
        {
            avg->index = 0U;
        }

        avg->count++;
    }
    else
    {
        avg->sum -= avg->data[avg->index];

        avg->data[avg->index] = new_sample;
        avg->sum += new_sample;

        avg->index++;
        if (avg->index >= IOT_APP_OPTICAL_SLOT_MOVING_AVG_WINDOW)
        {
            avg->index = 0U;
        }
    }

    return avg->sum;
}

/* 三点取中值。 */

/* 返回三个采样值的中值。 */
static uint32_t optical_median3_u32(uint32_t a, uint32_t b, uint32_t c)
{
    uint32_t temp;

    if (a > b)
    {
        temp = a;
        a = b;
        b = temp;
    }

    if (b > c)
    {
        temp = b;
        b = c;
        c = temp;
    }

    if (a > b)
    {
        temp = a;
        a = b;
        b = temp;
    }

    return b;
}

/* 适配 Cortex-M0：满窗常数除法使用有界乘法与移位。
 * 0..65535 上 /3、/5 的结果与整数除法完全一致。
 * 超出该范围仍使用原除法；12位ADC正常运行不会进入回退分支。 */
static uint32_t optical_divide_u32(uint32_t n, uint32_t d)
{
    if (n <= 65535U)
    {
        switch (d)
        {
            case 3U:  return (n * 43691U) >> 17U;
            case 5U:  return (n * 52429U) >> 18U;
            case 12U: return ((n >> 2U) * 43691U) >> 17U;
            default: break;
        }
    }
    return n / d;
}

/* 同时维护原FIFO与有序窗口。每帧只移动一个变化值。
 * 新旧值相等时跳过排序，但仍推进FIFO索引；重复值按数值删除任意一个都等价。
 * count=0 时不读取旧有序内容，故复位count已足够。 */
static void optical_sorted_window_push(
    uint16_t *ring, uint16_t *sorted,
    uint8_t *index, uint8_t *count,
    uint8_t capacity, uint16_t sample)
{
    uint8_t pos;
    uint8_t n = *count;
    uint8_t at = *index;

    if (n < capacity)
    {
        pos = n;
        while (pos > 0U && sorted[pos - 1U] > sample)
        {
            sorted[pos] = sorted[pos - 1U];
            pos--;
        }
        sorted[pos] = sample;
        *count = (uint8_t)(n + 1U);
    }
    else
    {
        uint16_t old = ring[at];
        if (sample != old)
        {
            uint8_t lo = 0U;
            uint8_t hi = n;
            /* 二分查找即将移出的旧值。 */
            while (lo < hi)
            {
                uint8_t mid = (uint8_t)((lo + hi) >> 1U);
                if (sorted[mid] < old)
                    lo = (uint8_t)(mid + 1U);
                else
                    hi = mid;
            }
            pos = lo;
            if (sample > old)
            {
                while (pos + 1U < n && sorted[pos + 1U] < sample)
                {
                    sorted[pos] = sorted[pos + 1U];
                    pos++;
                }
            }
            else
            {
                while (pos > 0U && sorted[pos - 1U] > sample)
                {
                    sorted[pos] = sorted[pos - 1U];
                    pos--;
                }
            }
            sorted[pos] = sample;
        }
    }

    ring[at] = sample;
    at++;
    *index = (at >= capacity) ? 0U : at;
}

static uint16_t optical_sorted_trim_mean(
    const uint16_t *sorted, uint8_t count)
{
    uint8_t cut = count >> 2U;
    uint8_t end = count - cut;
    uint8_t valid = count - 2U * cut;
    uint32_t sum = 0U;
    uint8_t i;

    if (count == 0U)
        return 0U;
    for (i = cut; i < end; i++)
        sum += sorted[i];

    /* 常见满窗除法明确展开，避免通用软件除法。 */
    if (valid == 4U)
        return (uint16_t)((sum + 2U) >> 2U);
    if (valid == 12U)
        return (uint16_t)optical_divide_u32(sum + 6U, 12U);
    return (uint16_t)optical_divide_u32(sum + (valid >> 1U), valid);
}

/* 点位滑动平均。 */

/* MEGA三点帧滤波。 */
uint16_t optical_adc_frame_filter_push(const uint16_t *slot_adc)
{
    uint8_t i;
    uint32_t slot_value[IOT_APP_OPTICAL_FRAME_SLOT_COUNT];
    uint8_t count;
    uint16_t frame_adc;

    if (slot_adc == 0)
    {
        return (uint16_t)iot_app_data_optical_current_adc_value;
    }

    /* 模式变化时复位。 */
    if (optical_adc_filter_mode_backup !=
        iot_app_data_optical_current_mode)
    {
        optical_adc_filter_reset();
    }

    /* 先得到每个点位的滑动和，再统一取中值并平均。 */
    for (i = 0U; i < IOT_APP_OPTICAL_FRAME_SLOT_COUNT; i++)
    {
        slot_value[i] = optical_moving_sum_u16_push(&optical_slot_avg[i], slot_adc[i]);
    }

#if (IOT_APP_OPTICAL_FRAME_REDUCE_USE_MEDIAN != 0U)

    /* 同一窗口长度下，整数四舍五入是单调映射，先取和的中值
     * 再做一次平均，与三个位置分别四舍五入后取中值完全等价。 */
    count = optical_slot_avg[0].count;
    frame_adc = (uint16_t)optical_divide_u32(
        optical_median3_u32(slot_value[0], slot_value[1], slot_value[2])
        + (count >> 1U), count);

#else

    count = optical_slot_avg[0].count;
    for (i = 0U; i < IOT_APP_OPTICAL_FRAME_SLOT_COUNT; i++)
        slot_value[i] = optical_divide_u32(slot_value[i] + (count >> 1U), count);
    frame_adc = (uint16_t)optical_divide_u32(slot_value[0] + slot_value[1] + slot_value[2] + 1U, 3U);

#endif

    optical_sorted_window_push(
        optical_frame_adc_data, optical_frame_adc_sorted,
        &optical_frame_adc_index, &optical_frame_adc_count,
        IOT_APP_OPTICAL_ROBUST_FRAME_COUNT, frame_adc);

    return optical_sorted_trim_mean(
        optical_frame_adc_sorted, optical_frame_adc_count);
}

/* 其他模式同样维持一个有序窗口，原状态及8点截尾参数不变。 */
static uint16_t optical_adc_other_mode_trim_filter_push(uint16_t current_data)
{
    static uint16_t filter_data[IOT_APP_OPTICAL_OTHER_FILTER_WINDOW_SIZE];
    static uint16_t sorted_data[IOT_APP_OPTICAL_OTHER_FILTER_WINDOW_SIZE];
    static uint8_t filter_index = 0U;
    static uint8_t filter_count = 0U;

    optical_sorted_window_push(
        filter_data, sorted_data, &filter_index, &filter_count,
        IOT_APP_OPTICAL_OTHER_FILTER_WINDOW_SIZE, current_data);
    return optical_sorted_trim_mean(sorted_data, filter_count);
}
/* 点位滑动平均。 */

/* 其他模式滑动平均。 */
uint32_t adc_filter(uint32_t new_sample)
{
    if (!buffer_init)
    {
        for (uint8_t i = 0; i < WINDOW_SIZE; i++)
        {
            buffer[i] = new_sample;
            buffer_sum += new_sample;
        }
        buffer_init = 1;
        return new_sample;
    }

    buffer_sum -= buffer[buffer_index];
    buffer[buffer_index] = new_sample;
    buffer_sum += new_sample;

    buffer_index++;
    if (buffer_index >= WINDOW_SIZE)
    {
        buffer_index = 0;
    }

    return optical_divide_u32(buffer_sum, WINDOW_SIZE);
}

/* 其他模式一级滤波：一阶 → 滑动 → 截尾 → 死区。 */

/* 其他模式一级滤波入口。 */
uint16_t optical_adc_other_mode_filter_push(uint16_t current_data)
{
    uint32_t output;

    /* 一阶滤波：当前值与上次最终ADC加权。 */
#if IOT_APP_OPTICAL_FIRST_ORDER_FILTER_ALPHA == 5
    output = ((uint32_t)current_data + iot_app_data_optical_current_adc_value + 1U) >> 1U;
#else
    output =
        (uint32_t)IOT_APP_OPTICAL_FIRST_ORDER_FILTER_ALPHA *
        (uint32_t)current_data;

    output +=
        (uint32_t)(
            10U -
            IOT_APP_OPTICAL_FIRST_ORDER_FILTER_ALPHA) *
        (uint32_t)iot_app_data_optical_current_adc_value;

    output = (output + 5U) / 10U;
#endif

    /* 点位滑动平均。 */
    output = adc_filter((uint16_t)output);

    /* 点位滑动平均。 */
    output =
        optical_adc_other_mode_trim_filter_push(
            (uint16_t)output);

    /* 差值不超过死区时保持上次ADC。 */
    if (optical_abs_diff_u32(
            output,
            iot_app_data_optical_current_adc_value)
        <= IOT_APP_OPTICAL_OTHER_FILTER_DEADBAND)
    {
        output =
            iot_app_data_optical_current_adc_value;
    }

    /* 全局ADC由 optical_adc_result_apply() 更新。 */
    return (uint16_t)output;
}

#define OPTICAL_DISPLAY_ADC_DEADBAND      6U     /* 显示死区。 */
#define OPTICAL_DISPLAY_ADC_FAST_BAND     24U    /* 快速跟随阈值。 */
#define OPTICAL_DISPLAY_ADC_SLOW_DIV      4U     /* 慢速跟随除数。 */

static uint32_t optical_display_delta_adc = 0;
static uint8_t  optical_display_adc_init = 0;
static uint8_t  optical_display_mode_backup = 0xff;

/* 显示ADC平滑，不影响快速输出。 */

/* 显示通道ADC死区及跟随。 */
uint32_t optical_display_adc_smooth(uint32_t new_adc)
{
    int32_t diff;
    uint32_t abs_diff;
    uint32_t step;
    iot_app_optical_adc_to_lux_t *table;

    table = &iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode];

    /* 首次运行或模式切换时直接同步。 */
    if ((!optical_display_adc_init) ||
        (optical_display_mode_backup != iot_app_data_optical_current_mode))
    {
        optical_display_adc_init = 1;
        optical_display_mode_backup = iot_app_data_optical_current_mode;
        optical_display_delta_adc = new_adc;
        return optical_display_delta_adc;
    }

    /* 零点和满量程直接跟随。 */
    if ((new_adc == 0U) || (new_adc >= table->adc_max) ||
        (iot_app_data_optical_current_mode == IOT_APP_OPTICAL_MODE_MEGA &&
         new_adc <= optical_zero_get()))
    {
        optical_display_delta_adc = new_adc;
        return optical_display_delta_adc;
    }

    diff = (int32_t)new_adc - (int32_t)optical_display_delta_adc;
    abs_diff = optical_abs_diff_u32(new_adc, optical_display_delta_adc);

    if (abs_diff <= OPTICAL_DISPLAY_ADC_DEADBAND)
    {
        return optical_display_delta_adc;
    }

    if (abs_diff >= OPTICAL_DISPLAY_ADC_FAST_BAND)
    {
        step = (abs_diff + 1U) >> 1;       /* 快速：差值的一半，向上取整。 */
    }
    else
    {
        abs_diff -= OPTICAL_DISPLAY_ADC_DEADBAND;
        step = (abs_diff + OPTICAL_DISPLAY_ADC_SLOW_DIV - 1U) / OPTICAL_DISPLAY_ADC_SLOW_DIV;      /* 慢速：扣除死区后除以4，向上取整。 */

        if (step == 0U)
        {
            step = 1U;
        }
    }

    if (diff > 0)
    {
        optical_display_delta_adc += step;
    }
    else
    {
        if (optical_display_delta_adc > step)
        {
            optical_display_delta_adc -= step;
        }
        else
        {
            optical_display_delta_adc = 0U;
        }
    }

    return optical_display_delta_adc;
}

/* 应用一级死区及可选组合滤波。 */
uint32_t optical_adc_filter_finalize(uint32_t current_adc)
{
    uint32_t first_stage_adc;

    /* 点位滑动平均。 */
    first_stage_adc = current_adc;

    /* 一级死区使用独立基准。 */
    if (iot_app_data_optical_current_mode ==
    IOT_APP_OPTICAL_MODE_MEGA)
    {

        if (optical_adc_first_stage_deadband_initialized == 0U)
        {
            optical_adc_first_stage_deadband_value =
                first_stage_adc;

            optical_adc_first_stage_deadband_initialized = 1U;
        }
        else if (optical_abs_diff_u32(
                     first_stage_adc,
                     optical_adc_first_stage_deadband_value)
                 <= OPTICAL_ADC_RESULT_DEADBAND)
        {
            first_stage_adc =
                optical_adc_first_stage_deadband_value;
        }
        else
        {
            optical_adc_first_stage_deadband_value =
                first_stage_adc;
        }
    }
    else
    {
        /* 其他模式已处理死区，不重复处理。 */
        optical_adc_first_stage_deadband_value =
            first_stage_adc;

        optical_adc_first_stage_deadband_initialized = 1U;
    }

    /* 一级死区使用独立基准。 */
    current_adc = optical_composite_filter_update(
        &optical_composite_filter,
        (uint16_t)first_stage_adc,
        iot_app_data_optical_current_mode);

    return current_adc;
}

/* 初始化滤波状态。 */
void optical_adc_filter_init(void)
{
    optical_composite_filter_init(&optical_composite_filter);
    optical_adc_first_stage_deadband_value = 0U;
    optical_adc_first_stage_deadband_initialized = 0U;
}
