/* MEGA及其他模式独立滤波：两个24帧增量式滑动截尾窗口。 */
#include "iot_app_optical_zero.h"
#include <stdint.h>
#include "hal_types.h"
#include "iot_app_common_data.h"
#include "iot_app_optical_mapping.h"
#include "iot_app_optical_filter.h"
#include "optical_composite_filter.h"

/* 一阶系数为5/10，仅SUPER/FINE/HSP使用。 */
#define IOT_APP_OPTICAL_FIRST_ORDER_FILTER_ALPHA       5U
#define OPTICAL_TRIM_WINDOW_SIZE                     24U
#define OPTICAL_TRIM_CUT_COUNT                       (OPTICAL_TRIM_WINDOW_SIZE / 4U)
#define OPTICAL_TRIM_VALID_COUNT                     (OPTICAL_TRIM_WINDOW_SIZE - 2U * OPTICAL_TRIM_CUT_COUNT)
#define OPTICAL_MEGA_ADC_DEADBAND                     4U
#define OPTICAL_OTHER_ADC_DEADBAND                    3U

#if (OPTICAL_TRIM_WINDOW_SIZE < 4U) || (OPTICAL_TRIM_WINDOW_SIZE > 252U) || \
    ((OPTICAL_TRIM_WINDOW_SIZE % 4U) != 0U)
#error Optical trim window must be a multiple of four, 4..252
#endif
#if (IOT_APP_OPTICAL_FIRST_ORDER_FILTER_ALPHA > 10U)
#error Invalid optical first order filter alpha
#endif

typedef struct
{
    uint16_t ring[OPTICAL_TRIM_WINDOW_SIZE];   /* FIFO: 删除最早一帧 */
    uint16_t sorted[OPTICAL_TRIM_WINDOW_SIZE]; /* 当前窗口的有序值 */
    uint32_t middle_sum;                     /* 当前中间有效值的累加和 */
    uint8_t index;
    uint8_t count;
} optical_trim_window_t;

/* 两个分支的FIFO、有序表和中间和完全独立。 */
static optical_trim_window_t optical_mega_trim;
static optical_trim_window_t optical_other_trim;
static optical_composite_filter_t optical_composite_filter;
static uint8_t optical_adc_filter_mode_backup = 0xffU;
static volatile uint8_t optical_filter_reset_pending = 1U;

/* MEGA的4 ADC死区保持原版独立基准，不依赖组合滤波输出。 */
static uint32_t optical_mega_deadband_value;
static uint8_t optical_mega_deadband_initialized;

static uint32_t optical_abs_diff_u32(uint32_t a, uint32_t b)
{
    return (a >= b) ? (a - b) : (b - a);
}

static void optical_trim_reset(optical_trim_window_t *w)
{
    /* count=0后所有有效位置重新写入，无需清空两个数组。 */
    w->index = 0U;
    w->count = 0U;
    w->middle_sum = 0U;
}

static void optical_filter_history_reset(void)
{
    optical_trim_reset(&optical_mega_trim);
    optical_trim_reset(&optical_other_trim);
    optical_mega_deadband_value = 0U;
    optical_mega_deadband_initialized = 0U;
    optical_adc_filter_mode_backup = iot_app_data_optical_current_mode;
    optical_composite_filter_reset(&optical_composite_filter);
    optical_filter_reset_pending = 0U;
}

/* ATT实际改变：丢弃未完成帧，下一有效ADC IRQ再复位滤波历史。 */
void optical_adc_filter_reset(void)
{
    optical_adc_capture_reset();
    optical_filter_reset_pending = 1U;
}

static void optical_filter_prepare(void)
{
    /* 模式切换即使PWM未改变，也不继承前一模式的窗口。 */
    if (optical_filter_reset_pending ||
        optical_adc_filter_mode_backup != iot_app_data_optical_current_mode)
    {
        optical_filter_history_reset();
    }
}

static uint16_t optical_clip_u16(uint16_t value, uint16_t low, uint16_t high)
{
    if (value < low)
        return low;
    if (value > high)
        return high;
    return value;
}

/* 滑动截尾增量更新：
 * 预热时仅将新值插入已有序列，并按实际count计算中间和。
 * 满窗时定位离开FIFO的旧值，再向一个方向移动必要的元素；
 * 中间和根据替换前的两个截尾边界做增量更新，不再遍历中间12点。
 * 新旧值相等时无需排序或调整中间和，仍推进FIFO索引。
 * 重复ADC值删除任一相同值等价，二分定位第一个相同值。 */
static uint16_t optical_trim_push(optical_trim_window_t *w, uint16_t sample)
{
    uint8_t at = w->index;
    uint8_t n = w->count;
    uint8_t pos;

    if (n < OPTICAL_TRIM_WINDOW_SIZE)
    {
        uint8_t cut;
        uint8_t i;

        /* 预热：把新值插入现有有序部分，不排序旧值。 */
        pos = n;
        while (pos > 0U && w->sorted[pos - 1U] > sample)
        {
            w->sorted[pos] = w->sorted[pos - 1U];
            pos--;
        }
        w->sorted[pos] = sample;
        n++;
        w->count = n;

        /* 预热期截尾数会随count变化，按有效样本重新计算中间和。
         * 到达24点后，以下满窗路径全部使用增量更新。 */
        cut = n >> 2U;
        w->middle_sum = 0U;
        for (i = cut; i < n - cut; i++)
            w->middle_sum += w->sorted[i];
    }
    else
    {
        uint16_t old = w->ring[at];

        if (sample != old)
        {
            uint8_t lo = 0U;
            uint8_t hi = n;

            /* 二分定位待移除旧值，24点最多5次比较。 */
            while (lo < hi)
            {
                uint8_t mid = (uint8_t)((lo + hi) >> 1U);
                if (w->sorted[mid] < old)
                    lo = (uint8_t)(mid + 1U);
                else
                    hi = mid;
            }
            pos = lo;

            if (sample > old)
            {
                /* 新值上移：中间和变化相当于将新旧值限制在
                 * 原 sorted[6] 和 sorted[18] 之间，再求差。 */
                uint16_t low = w->sorted[OPTICAL_TRIM_CUT_COUNT];
                uint16_t high = w->sorted[OPTICAL_TRIM_WINDOW_SIZE - OPTICAL_TRIM_CUT_COUNT];
                w->middle_sum += (uint32_t)optical_clip_u16(sample, low, high)
                               - (uint32_t)optical_clip_u16(old, low, high);

                while (pos + 1U < n && w->sorted[pos + 1U] < sample)
                {
                    w->sorted[pos] = w->sorted[pos + 1U];
                    pos++;
                }
            }
            else
            {
                /* 新值下移：对称地使用原 sorted[5]、sorted[17]。
                 * 先更新中间和，再移动元素，边界必须取旧有序表。 */
                uint16_t low = w->sorted[OPTICAL_TRIM_CUT_COUNT - 1U];
                uint16_t high = w->sorted[OPTICAL_TRIM_WINDOW_SIZE - OPTICAL_TRIM_CUT_COUNT - 1U];
                w->middle_sum -= (uint32_t)optical_clip_u16(old, low, high)
                               - (uint32_t)optical_clip_u16(sample, low, high);

                while (pos > 0U && w->sorted[pos - 1U] > sample)
                {
                    w->sorted[pos] = w->sorted[pos - 1U];
                    pos--;
                }
            }
            w->sorted[pos] = sample;
        }
    }

    w->ring[at] = sample;
    at++;
    w->index = (at >= OPTICAL_TRIM_WINDOW_SIZE) ? 0U : at;

    /* 满窗24点，截去最小6及最大6，剩余12点四舍五入。
     * 12位ADC的中间和最大49140，加6仍小于65536。
     * /12 = 先右移2位再用精确16位常数除3，避免M0软件除法。 */
    if (n == OPTICAL_TRIM_WINDOW_SIZE)
    {
#if (OPTICAL_TRIM_WINDOW_SIZE == 24U)
        return (uint16_t)((((w->middle_sum + 6U) >> 2U) * 43691U) >> 17U);
#else
        return (uint16_t)((w->middle_sum + OPTICAL_TRIM_VALID_COUNT / 2U) /
                          OPTICAL_TRIM_VALID_COUNT);
#endif
    }
    else
    {
        uint8_t valid = n - 2U * (n >> 2U);
        return (uint16_t)((w->middle_sum + valid / 2U) / valid);
    }
}

/* MEGA: 六点平均后的帧ADC直接进入专用24帧截尾窗口。
 * 4 ADC死区在 optical_adc_filter_finalize() 处理，沿用旧MEGA顺序。 */
uint16_t optical_adc_mega_filter_push(uint16_t frame_adc)
{
    optical_filter_prepare();
    return optical_trim_push(&optical_mega_trim, frame_adc);
}

/* SUPER/FINE/HSP：一阶 -> 独立24帧截尾 -> 3 ADC死区。 */
uint16_t optical_adc_other_mode_filter_push(uint16_t frame_adc)
{
    uint32_t output;

    optical_filter_prepare();

    /* 保留前版一阶反馈：使用上一次最终ADC，而非新增独立EMA寄存。 */
#if (IOT_APP_OPTICAL_FIRST_ORDER_FILTER_ALPHA == 5U)
    output = ((uint32_t)frame_adc + iot_app_data_optical_current_adc_value + 1U) >> 1U;
#else
    output = ((uint32_t)IOT_APP_OPTICAL_FIRST_ORDER_FILTER_ALPHA * frame_adc +
              (10U - IOT_APP_OPTICAL_FIRST_ORDER_FILTER_ALPHA) *
              (uint32_t)iot_app_data_optical_current_adc_value + 5U) / 10U;
#endif

    output = optical_trim_push(&optical_other_trim, (uint16_t)output);

    if (optical_abs_diff_u32(output, iot_app_data_optical_current_adc_value) <=
        OPTICAL_OTHER_ADC_DEADBAND)
    {
        output = iot_app_data_optical_current_adc_value;
    }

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

/* MEGA的4 ADC死区使用独立基准；其他模式已完成3 ADC死区。
 * 保持旧MEGA调零pre_delta取死区前值，以及可选组合滤波接口。 */
uint32_t optical_adc_filter_finalize(uint32_t current_adc)
{
    if (iot_app_data_optical_current_mode == IOT_APP_OPTICAL_MODE_MEGA)
    {
        if (!optical_mega_deadband_initialized)
        {
            optical_mega_deadband_initialized = 1U;
            optical_mega_deadband_value = current_adc;
        }
        else if (optical_abs_diff_u32(current_adc, optical_mega_deadband_value) <=
                 OPTICAL_MEGA_ADC_DEADBAND)
        {
            current_adc = optical_mega_deadband_value;
        }
        else
        {
            optical_mega_deadband_value = current_adc;
        }
    }

    /* 组合滤波默认关闭；保留原接口，不改变显示端逻辑。 */
    return optical_composite_filter_update(
        &optical_composite_filter,
        (uint16_t)current_adc,
        iot_app_data_optical_current_mode);
}

void optical_adc_filter_init(void)
{
    optical_composite_filter_init(&optical_composite_filter);
    optical_filter_history_reset();
}
