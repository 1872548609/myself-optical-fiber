#ifndef ADC_TRIM_MEAN_H
#define ADC_TRIM_MEAN_H

#include <stdint.h>

/*
 * 32 点滑动截尾均值：
 *
 * 去掉最小 4 点和最大 4 点，
 * 对中间 24 点求平均。
 */
#define ADC_TRIM_MEAN_WINDOW_SIZE    32u
#define ADC_TRIM_MEAN_CUT_SIZE        4u

/*
 * 完整窗口中参与平均的数据数量：
 *
 * 32 - 4 - 4 = 24
 */
#define ADC_TRIM_MEAN_VALID_SIZE \
    (ADC_TRIM_MEAN_WINDOW_SIZE - 2u * ADC_TRIM_MEAN_CUT_SIZE)

typedef struct
{
    uint16_t buf[ADC_TRIM_MEAN_WINDOW_SIZE];
    uint16_t tmp[ADC_TRIM_MEAN_WINDOW_SIZE];

    uint16_t idx;
    uint16_t count;
    uint8_t  filled;
} trim_filter_t;

void trim_filter_init(trim_filter_t *f);

uint16_t trim_filter_update(trim_filter_t *f, uint16_t adc);

#endif /* ADC_TRIM_MEAN_H */
