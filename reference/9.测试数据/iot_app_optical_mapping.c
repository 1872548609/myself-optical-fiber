/* 各功率模式的ADC范围、分段映射及光强限幅。 */

#include <stdint.h>
#include "iot_app_optical_zero.h"
#include "hal_types.h"
#include "iot_app_common_data.h"
#include "iot_app_optical_mapping.h"

/* MEGA固定光强偏移（当前为0），不是手动清零标定值。
 * ADC_MIN/MAX用于映射前限幅，LUX_MIN/MAX为输出边界，
 * ADC_NOISE_VALUE供上游差值计算扣除固定噪声。 */
#define IOT_APP_OPTICAL_MEGA_ATT_LUX_VALUE_ZERO                     0
#define IOT_APP_OPTICAL_MEGA_ATT_ADC_VALUE_MIN                      7
#define IOT_APP_OPTICAL_MEGA_ATT_ADC_VALUE_MAX                      900      /* ADC上限 */
#define IOT_APP_OPTICAL_MEGA_ATT_LUX_VALUE_MIN                      0
#define IOT_APP_OPTICAL_MEGA_ATT_LUX_VALUE_MAX                      9999 + IOT_APP_OPTICAL_MEGA_ATT_LUX_VALUE_ZERO
#define IOT_APP_OPTICAL_MEGA_ATT_ADC_NOISE_VALUE                    15

/* SUPER模式：ADC有效范围、光强输出范围及固定噪声扣除值。 */
#define IOT_APP_OPTICAL_SUPER_ATT_ADC_VALUE_MIN                     3
#define IOT_APP_OPTICAL_SUPER_ATT_ADC_VALUE_MAX                     1100    //==1100
#define IOT_APP_OPTICAL_SUPER_ATT_LUX_VALUE_MIN                     0
#define IOT_APP_OPTICAL_SUPER_ATT_LUX_VALUE_MAX                     8000
#define IOT_APP_OPTICAL_SUPER_ATT_ADC_NOISE_VALUE                   17

/* FINE模式：ADC有效范围、光强输出范围及固定噪声扣除值。 */
#define IOT_APP_OPTICAL_FINE_ATT_ADC_VALUE_MIN                      3
#define IOT_APP_OPTICAL_FINE_ATT_ADC_VALUE_MAX                      800     //==800
#define IOT_APP_OPTICAL_FINE_ATT_LUX_VALUE_MIN                      0
#define IOT_APP_OPTICAL_FINE_ATT_LUX_VALUE_MAX                      4000
#define IOT_APP_OPTICAL_FINE_ATT_ADC_NOISE_VALUE                    16

/* HSP模式：ADC有效范围、光强输出范围及固定噪声扣除值。 */
#define IOT_APP_OPTICAL_HSP_ATT_ADC_VALUE_MIN                       3
#define IOT_APP_OPTICAL_HSP_ATT_ADC_VALUE_MAX                       950     //== 950
#define IOT_APP_OPTICAL_HSP_ATT_LUX_VALUE_MIN                       0
#define IOT_APP_OPTICAL_HSP_ATT_LUX_VALUE_MAX                       4000
#define IOT_APP_OPTICAL_HSP_ATT_ADC_NOISE_VALUE                     19

/* 按功率模式枚举顺序排列；每行依次为ADC下限、上限、光强下限、上限、噪声扣除值。 */
iot_app_optical_adc_to_lux_t iot_app_optical_adc_to_lux_table[IOT_APP_OPTICAL_MODE_MAX] =
{
    {IOT_APP_OPTICAL_MEGA_ATT_ADC_VALUE_MIN , IOT_APP_OPTICAL_MEGA_ATT_ADC_VALUE_MAX    , IOT_APP_OPTICAL_MEGA_ATT_LUX_VALUE_MIN    , IOT_APP_OPTICAL_MEGA_ATT_LUX_VALUE_MAX    , IOT_APP_OPTICAL_MEGA_ATT_ADC_NOISE_VALUE   },
    {IOT_APP_OPTICAL_SUPER_ATT_ADC_VALUE_MIN, IOT_APP_OPTICAL_SUPER_ATT_ADC_VALUE_MAX   , IOT_APP_OPTICAL_SUPER_ATT_LUX_VALUE_MIN   , IOT_APP_OPTICAL_SUPER_ATT_LUX_VALUE_MAX   , IOT_APP_OPTICAL_SUPER_ATT_ADC_NOISE_VALUE  },
    {IOT_APP_OPTICAL_FINE_ATT_ADC_VALUE_MIN , IOT_APP_OPTICAL_FINE_ATT_ADC_VALUE_MAX    , IOT_APP_OPTICAL_FINE_ATT_LUX_VALUE_MIN    , IOT_APP_OPTICAL_FINE_ATT_LUX_VALUE_MAX    , IOT_APP_OPTICAL_FINE_ATT_ADC_NOISE_VALUE   },
    {IOT_APP_OPTICAL_HSP_ATT_ADC_VALUE_MIN  , IOT_APP_OPTICAL_HSP_ATT_ADC_VALUE_MAX     , IOT_APP_OPTICAL_HSP_ATT_LUX_VALUE_MIN     , IOT_APP_OPTICAL_HSP_ATT_LUX_VALUE_MAX     , IOT_APP_OPTICAL_HSP_ATT_ADC_NOISE_VALUE    },
};

/* 获取指定模式的光强上限；未知模式沿用MEGA上限。 */

/* 获取指定模式光强上限。 */
uint16_t iot_app_optical_get_mode_lux_max(uint8_t mode)
{
    switch (mode)
    {
        case IOT_APP_OPTICAL_MODE_MEGA:
            return IOT_APP_OPTICAL_MEGA_ATT_LUX_VALUE_MAX;

        case IOT_APP_OPTICAL_MODE_SUPER:
            return IOT_APP_OPTICAL_SUPER_ATT_LUX_VALUE_MAX;

        case IOT_APP_OPTICAL_MODE_FINE:
            return IOT_APP_OPTICAL_FINE_ATT_LUX_VALUE_MAX;

        case IOT_APP_OPTICAL_MODE_HIGH_SPEED:
            return IOT_APP_OPTICAL_HSP_ATT_LUX_VALUE_MAX;

        default:
            return IOT_APP_OPTICAL_MEGA_ATT_LUX_VALUE_MAX;
    }
}

/* 按当前模式对差值ADC执行分段线性映射，MEGA插值结果四舍五入。 */
uint32_t Optical_ADC_To_Lux(uint32_t adc)
{
    uint32_t lux = 0;

    switch(iot_app_data_optical_current_mode)
    {
        case IOT_APP_OPTICAL_MODE_MEGA:
        {
            /* MEGA：11号 t052 差值 ADC 对应同距离的 A002 光强。
             * 从当前标定零点开始，跳过已落在零区内的节点。 */
            static const struct
            {
                uint16_t adc;
                uint16_t lux;
            } curve[] =
            {
                { 35U,  900U},
                { 43U, 1440U},
                { 53U, 1800U},
                { 68U, 2760U},
                { 83U, 3540U},
                {133U, 6000U},
                {178U, 8400U},
                {233U, 9999U}
            };
            uint32_t start_adc = optical_zero_get();
            uint32_t start_lux = 0U;
            uint32_t i;

            if (adc <= start_adc)
            {
                return 0U;
            }

            for (i = 0U; i < sizeof(curve) / sizeof(curve[0]); ++i)
            {
                uint32_t end_adc = curve[i].adc;
                uint32_t end_lux = curve[i].lux;

                if (end_adc <= start_adc)
                {
                    continue;
                }

                if (adc <= end_adc)
                {
                    uint32_t span = end_adc - start_adc;
                    uint32_t rise = end_lux - start_lux;

                    /* 整数线性插值，四舍五入到 1 LUX。 */
                    return start_lux + ((adc - start_adc) * rise + span / 2U) / span;
                }

                start_adc = end_adc;
                start_lux = end_lux;
            }

            lux = IOT_APP_OPTICAL_MEGA_ATT_LUX_VALUE_MAX;
            break;
        }

        case IOT_APP_OPTICAL_MODE_SUPER:
        {
            /* 四段线性映射，后段累加前段终点以保持连续。 */
            //== adc有效范围大约 3~1100
            if (adc <= 80)
                lux = adc * 2;
            else if (adc <= 250)
                lux = 80 * 2 + (adc - 80) * 4;
            else if (adc <= 600)
                lux = 80 * 2 + 170 * 4 + (adc - 250) * 7;
            else
                lux = 80 * 2 + 170 * 4 + 350 * 7 + (adc - 600) * 10;

            if (lux > 8000)
                lux = 8000;
        } break;

        case IOT_APP_OPTICAL_MODE_FINE:
        {
            /* 四段线性映射，后段累加前段终点以保持连续。 */
            //== adc有效范围大约 3~800
            if (adc <= 60)
                lux = adc * 2;
            else if (adc <= 180)
                lux = 60 * 2 + (adc - 60) * 3;
            else if (adc <= 420)
                lux = 60 * 2 + 120 * 3 + (adc - 180) * 5;
            else
                lux = 60 * 2 + 120 * 3 + 240 * 5 + (adc - 420) * 7;

            if (lux > 4000)
                lux = 4000;
        } break;

        case IOT_APP_OPTICAL_MODE_HIGH_SPEED:
        {
            /* 四段线性映射，后段累加前段终点以保持连续。 */
            //== adc有效范围大约 3~950
            if (adc <= 70)
                lux = adc * 2;
            else if (adc <= 220)
                lux = 70 * 2 + (adc - 70) * 3;
            else if (adc <= 500)
                lux = 70 * 2 + 150 * 3 + (adc - 220) * 5;
            else
                lux = 70 * 2 + 150 * 3 + 280 * 5 + (adc - 500) * 6;

            if (lux > 4000)
                lux = 4000;
        } break;

        default:
            lux = 0;
        break;
    }

    return lux;
}

/* 映射入口：先按当前模式的ADC上下限直接返回边界光强，范围内才执行分段映射。 */

/* 检查ADC范围并转换原始光强。 */
uint16_t optical_delta_adc_to_lux_raw(uint32_t delta_adc)
{
    iot_app_optical_adc_to_lux_t *table;

    table = &iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode];

    if (delta_adc >= table->adc_max)
    {
        return (uint16_t)table->lux_max;
    }

    if (delta_adc <= (iot_app_data_optical_current_mode == IOT_APP_OPTICAL_MODE_MEGA ?
                      optical_zero_get() : table->adc_min))
    {
        return (uint16_t)table->lux_min;
    }

    return (uint16_t)Optical_ADC_To_Lux(delta_adc);
}

/* 对已计算光强执行MEGA固定偏移及最终限幅；使用有符号中间量避免减法下溢。 */

/* 应用光强偏移及限幅。 */
uint16_t optical_lux_limit_and_offset(uint16_t lux)
{
    int32_t adjusted_lux;
    iot_app_optical_adc_to_lux_t *table;

    table = &iot_app_optical_adc_to_lux_table[
        iot_app_data_optical_current_mode];

    adjusted_lux = (int32_t)lux;

    if ((iot_app_data_optical_current_mode == IOT_APP_OPTICAL_MODE_MEGA) &&
        IOT_APP_OPTICAL_MEGA_ATT_LUX_VALUE_ZERO)
    {
        adjusted_lux -= IOT_APP_OPTICAL_MEGA_ATT_LUX_VALUE_ZERO;
    }

    if (adjusted_lux < (int32_t)table->lux_min)
    {
        adjusted_lux = table->lux_min;
    }
    else if (adjusted_lux > (int32_t)table->lux_max)
    {
        adjusted_lux = table->lux_max;
    }

    return (uint16_t)adjusted_lux;
}
