/* =====================================================================
 * 滑动截尾均值滤波器
 *
 * 完整窗口算法：
 *
 *   32 点滑动窗口
 *        ↓
 *   对 32 点升序排序
 *        ↓
 *   去掉最小 4 点和最大 4 点
 *        ↓
 *   对中间 24 点求算术平均
 *
 * 这样相比原来的“去掉 8 + 8、平均 16 点”：
 *
 *   1. 保留更多正常采样点；
 *   2. 对连续白噪声的平均效果更好；
 *   3. 仍能去除少量脉冲型异常值；
 *   4. 输出波动通常会更小。
 *
 * 每个滤波器 RAM：
 *
 *   buf：32 × 2 = 64 字节
 *   tmp：32 × 2 = 64 字节
 *   状态变量及对齐：约 6 字节
 *
 *   总计约 134 字节。
 * ===================================================================== */

#include "adc_trim_mean.h"


/*
 * 16 位无符号整数升序插入排序。
 *
 * 排序后：
 *
 *   a[0]       为最小值
 *   a[n - 1]   为最大值
 */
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


/*
 * 初始化滤波器。
 */
void trim_filter_init(trim_filter_t *f)
{
    uint16_t i;

    if (f == 0)
    {
        return;
    }

    f->idx    = 0u;
    f->count  = 0u;
    f->filled = 0u;

    for (i = 0u; i < ADC_TRIM_MEAN_WINDOW_SIZE; i++)
    {
        f->buf[i] = 0u;
        f->tmp[i] = 0u;
    }
}


/*
 * 输入一个新的 ADC 数据，并返回当前滤波结果。
 *
 * 启动阶段：
 *
 *   数据不足 32 点时，按照相同比例截去两端数据。
 *
 * 完整阶段：
 *
 *   固定使用最近 32 点，
 *   去掉最小 4 点和最大 4 点，
 *   对中间 24 点求平均。
 */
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

    /*
     * 将新 ADC 数据放入循环缓冲区。
     */
    f->buf[f->idx] = adc;

    /*
     * 当前窗口大小为 32，是 2 的整数次幂，
     * 因此可使用位与实现循环索引。
     */
    f->idx =
        (f->idx + 1u) &
        (ADC_TRIM_MEAN_WINDOW_SIZE - 1u);

    /*
     * 启动阶段累计实际数据数量。
     */
    if (f->filled == 0u)
    {
        f->count++;

        if (f->count >= ADC_TRIM_MEAN_WINDOW_SIZE)
        {
            f->count  = ADC_TRIM_MEAN_WINDOW_SIZE;
            f->filled = 1u;
        }
    }

    /*
     * valid 表示当前实际参与排序的数据数量。
     */
    if (f->filled != 0u)
    {
        valid = ADC_TRIM_MEAN_WINDOW_SIZE;
    }
    else
    {
        valid = f->count;
    }

    p = f->tmp;

    /*
     * 复制有效数据，避免排序破坏原循环缓冲区。
     */
    for (i = 0u; i < valid; i++)
    {
        p[i] = f->buf[i];
    }

    /*
     * 对当前有效数据进行升序排序。
     */
    insertion_sort_u16(p, valid);

    /*
     * 启动阶段按完整窗口的截尾比例计算：
     *
     * 完整窗口每端去掉：
     *
     *     4 / 32 = 1 / 8
     *
     * 因此数据不足 32 点时，每端截去 valid / 8。
     *
     * 示例：
     *
     * valid = 8  -> 每端去掉 1
     * valid = 16 -> 每端去掉 2
     * valid = 24 -> 每端去掉 3
     * valid = 32 -> 每端去掉 4
     */
    cut_lo =
        (uint16_t)(
            ((uint32_t)valid * ADC_TRIM_MEAN_CUT_SIZE) /
            ADC_TRIM_MEAN_WINDOW_SIZE
        );

    cut_hi = valid - cut_lo;

    /*
     * 截尾后参与平均的数据数量。
     */
    n = cut_hi - cut_lo;

    if (n == 0u)
    {
        return adc;
    }

    /*
     * 累加截尾后的有效数据。
     */
    sum = 0u;

    for (i = cut_lo; i < cut_hi; i++)
    {
        sum += p[i];
    }

    /*
     * 使用实际参与平均的数据数量 n 作为除数。
     *
     * 加 n / 2 用于整数除法四舍五入。
     *
     * 完整窗口时：
     *
     *     n = 32 - 4 - 4 = 24
     *
     * 即：
     *
     *     result = (sum + 12) / 24
     *
     * 由于 24 不是 2 的整数次幂，因此不能再使用右移除法。
     */
    return (uint16_t)((sum + (n / 2u)) / n);
}
