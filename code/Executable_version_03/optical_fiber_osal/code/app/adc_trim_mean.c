/* =====================================================================
 * 截尾均值滤波器：去掉两端各 1/4，对中间 1/2 求平均
 *
 * 算法：32 点滑动窗口 -> 排序 -> 丢弃最小 8 个与最大 8 个
 *       -> 对中间 16 个求算术平均
 *
 * 每个滤波器 RAM：
 *   buf 64 字节 + tmp 64 字节 + 状态变量及对齐，约 134 字节。
 * ===================================================================== */

#include "adc_trim_mean.h"

static void insertion_sort_u16(uint16_t *a, uint16_t n)
{
    uint16_t i;
    uint16_t j;
    uint16_t key;

    for (i = 1u; i < n; i++)
    {
        key = a[i];
        j = i;

        while ((j > 0u) && (a[j - 1u] > key))
        {
            a[j] = a[j - 1u];
            j--;
        }

        a[j] = key;
    }
}

void trim_filter_init(trim_filter_t *f)
{
    uint16_t i;

    if (f == 0)
    {
        return;
    }

    f->idx = 0u;
    f->filled = 0u;
    f->count = 0u;

    for (i = 0u; i < ADC_TRIM_MEAN_WINDOW_SIZE; i++)
    {
        f->buf[i] = 0u;
        f->tmp[i] = 0u;
    }
}

uint16_t trim_filter_update(trim_filter_t *f, uint16_t adc)
{
    uint16_t i;
    uint16_t n;
    uint16_t valid;
    uint16_t cut_lo;
    uint16_t cut_hi;
    uint32_t sum;
    uint16_t *p;

    if (f == 0)
    {
        return adc;
    }

    f->buf[f->idx] = adc;
    f->idx = (f->idx + 1u) & (ADC_TRIM_MEAN_WINDOW_SIZE - 1u);

    if (f->filled == 0u)
    {
        f->count++;

        if (f->count >= ADC_TRIM_MEAN_WINDOW_SIZE)
        {
            f->filled = 1u;
        }
    }

    valid = (f->filled != 0u) ? ADC_TRIM_MEAN_WINDOW_SIZE : f->count;
    p = f->tmp;

    for (i = 0u; i < valid; i++)
    {
        p[i] = f->buf[i];
    }

    insertion_sort_u16(p, valid);

    /* 启动阶段也按 1/4 比例截去两端。 */
    cut_lo = (uint16_t)(((uint32_t)valid * ADC_TRIM_MEAN_CUT_SIZE) /
                        ADC_TRIM_MEAN_WINDOW_SIZE);
    cut_hi = valid - cut_lo;
    n = cut_hi - cut_lo;

    if (n == 0u)
    {
        return adc;
    }

    sum = 0u;

    for (i = cut_lo; i < cut_hi; i++)
    {
        sum += p[i];
    }

    if (f->filled != 0u)
    {
        return (uint16_t)((sum +
                          (1u << (ADC_TRIM_MEAN_MID_SHIFT - 1u))) >>
                          ADC_TRIM_MEAN_MID_SHIFT);
    }

    return (uint16_t)((sum + (n / 2u)) / n);
}
