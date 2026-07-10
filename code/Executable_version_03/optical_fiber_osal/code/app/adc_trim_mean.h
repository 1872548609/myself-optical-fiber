#ifndef ADC_TRIM_MEAN_H
#define ADC_TRIM_MEAN_H

#include <stdint.h>

/*
 * 32 点滑动截尾均值：
 * 去掉最小 8 点和最大 8 点，对中间 16 点求平均。
 */
#define ADC_TRIM_MEAN_WINDOW_SIZE        32u
#define ADC_TRIM_MEAN_CUT_SIZE            8u
#define ADC_TRIM_MEAN_MID_SHIFT           4u

typedef struct
{
    uint16_t buf[ADC_TRIM_MEAN_WINDOW_SIZE];
    uint16_t tmp[ADC_TRIM_MEAN_WINDOW_SIZE];
    uint16_t idx;
    uint8_t  filled;
    uint16_t count;
} trim_filter_t;

void trim_filter_init(trim_filter_t *f);
uint16_t trim_filter_update(trim_filter_t *f, uint16_t adc);

#endif /* ADC_TRIM_MEAN_H */
