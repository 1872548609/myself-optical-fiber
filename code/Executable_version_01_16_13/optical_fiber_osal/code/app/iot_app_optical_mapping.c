/* 各功率模式的ADC范围、MEGA步长10查表、其他模式分段映射及光强限幅。 */

#include <stdint.h>
#include "iot_app_optical_zero.h"
#include "hal_types.h"
#include "iot_app_common_data.h"
#include "iot_app_optical_mapping.h"
#include "iot_app_optical_filter.h"

/* MEGA固定光强偏移（当前为0），不是手动清零标定值。
 * ADC_MIN/MAX用于映射前限幅，LUX_MIN/MAX为输出边界，
 * ADC_NOISE_VALUE供上游差值计算扣除固定噪声。 */
#define IOT_APP_OPTICAL_MEGA_ATT_LUX_VALUE_ZERO                     0
#define IOT_APP_OPTICAL_MEGA_ATT_ADC_VALUE_MIN                      IOT_APP_OPTICAL_ZERO_FACTORY_ADC
#define IOT_APP_OPTICAL_MEGA_ATT_ADC_VALUE_MAX                      293U     /* 新曲线饱和差值ADC */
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

/*
 * MEGA LUT：02版本mega模式细测光强.xlsx（Sheet1，330~700mm，38点）。
 * 输入是上游已扣除固定噪声的差值ADC，不是原始ADC：
 *   delta_adc = max(4095 - raw_adc - 15, 0)
 * 电压按3.3V、12位量程换算；稳健拟合 V(d) = 3.40340965 - 115.83333106/d。
 * 用拟合电压反推距离，按本次实测距离-LUX曲线离线插值，生成逐ADC值表，再以10个ADC为间隔取样。
 * 700mm对应差值约62，LUX=2820；更弱信号因测量接近满量程，
 * 上一版采用(出厂零点23, 0)到(62, 2820)的连续线性连接；本版为稀疏表插值近似。
 * 差值 >= 293 时饱和为9999。目标表值已是实测显示光强，
 * 不再重复乘1.4。表内光强未做60量化，保留检测/STA精度。
 */
#define OPTICAL_MEGA_LUT_STEP  10U

/* 23,33,...,293，共28点；修改步长时必须同时重新生成下表。 */
static const uint16_t optical_mega_lux_lut[] =
{
       0U,  723U, 1446U, 2169U, 2840U, 3033U, 3209U,  /* delta_adc: 23~83, step 10 */
    3441U, 3678U, 4011U, 4265U, 4558U, 4824U, 5098U,  /* delta_adc: 93~153, step 10 */
    5414U, 5681U, 6046U, 6318U, 6659U, 6859U, 7174U,  /* delta_adc: 163~223, step 10 */
    7550U, 7905U, 8287U, 8662U, 9076U, 9541U, 9999U,  /* delta_adc: 233~293, step 10 */
};


/*
 * 固定步长10查表：由差值ADC直接计算下标和余数，再做一次线性插值。
 * 无循环、无需搜索区间、无浮点；表头23和表尾293均为精确锚点。
 * 手动零点仍只影响原先第一段(ADC < 90)，保持90及以上曲线不变。
 * 在低段把当前零点~90等比例换算到出厂零点~90，再查同一张表。
 */
static uint32_t optical_mega_adc_to_lux(uint32_t adc)
{
    uint32_t zero = optical_zero_get();
    uint32_t span;
    uint32_t offset;
    uint32_t index;
    uint32_t remainder;
    uint32_t lux_low;
    uint32_t lux_high;

    if (adc <= zero)
        return 0U;

    if (adc >= IOT_APP_OPTICAL_MEGA_ATT_ADC_VALUE_MAX)
        return 9999U;

    if ((zero != IOT_APP_OPTICAL_ZERO_FACTORY_ADC) &&
        (adc < IOT_APP_OPTICAL_ZERO_FIRST_ADC))
    {
        /* adc > zero 且 adc < FIRST_ADC，故 span 必然大于0。 */
        span = IOT_APP_OPTICAL_ZERO_FIRST_ADC - zero;
        adc = IOT_APP_OPTICAL_ZERO_FACTORY_ADC +
              ((adc - zero) *
               (IOT_APP_OPTICAL_ZERO_FIRST_ADC -
                IOT_APP_OPTICAL_ZERO_FACTORY_ADC) + span / 2U) / span;
    }

    /* 先扣除表起点，得到从ADC=23开始的相对坐标。 */
    offset = adc - IOT_APP_OPTICAL_ZERO_FACTORY_ADC;
    index = offset / OPTICAL_MEGA_LUT_STEP;
    remainder = offset % OPTICAL_MEGA_LUT_STEP;

    /* 正好落到锚点，直接返回；上方饱和判断确保index+1不越界。 */
    lux_low = optical_mega_lux_lut[index];
    if (remainder == 0U)
        return lux_low;

    lux_high = optical_mega_lux_lut[index + 1U];

    /* 线性插值，整数四舍五入。 */
    return lux_low +
           ((lux_high - lux_low) * remainder +
            OPTICAL_MEGA_LUT_STEP / 2U) / OPTICAL_MEGA_LUT_STEP;
}


#if OPTICAL_MEGA_OVERSAMPLE_ENABLE
/* MEGA专用x6高精度查表。沿用原28个LUX锚点，
 * 原ADC步长10 -> x6坐标步长60，无新增标定数据。
 * 原12位接口继续供校零、STA及其他调用者使用。 */
uint16_t optical_mega_delta_to_lux_x6(uint32_t adc_x6)
{
    uint32_t zero_x6 = optical_zero_get() * OPTICAL_MEGA_ADC_SCALE;
    uint32_t factory_x6 = IOT_APP_OPTICAL_ZERO_FACTORY_ADC * OPTICAL_MEGA_ADC_SCALE;
    uint32_t first_x6 = IOT_APP_OPTICAL_ZERO_FIRST_ADC * OPTICAL_MEGA_ADC_SCALE;
    uint32_t span, offset, index, remain, low, high;
    const uint32_t step_x6 = OPTICAL_MEGA_LUT_STEP * OPTICAL_MEGA_ADC_SCALE;

    if (adc_x6 <= zero_x6)
        return 0U;
    if (adc_x6 >= IOT_APP_OPTICAL_MEGA_ATT_ADC_VALUE_MAX * OPTICAL_MEGA_ADC_SCALE)
        return 9999U;

    if ((zero_x6 != factory_x6) && (adc_x6 < first_x6))
    {
        span = first_x6 - zero_x6;
        adc_x6 = factory_x6 +
                 ((adc_x6 - zero_x6) * (first_x6 - factory_x6) + span / 2U) / span;
    }
    /* 防止异常标定值导致无符号下溢。 */
    if (adc_x6 <= factory_x6)
        return 0U;

    offset = adc_x6 - factory_x6;
    index = offset / step_x6;
    remain = offset - index * step_x6;
    low = optical_mega_lux_lut[index];
    if (remain == 0U)
        return (uint16_t)low;
    high = optical_mega_lux_lut[index + 1U];
    return (uint16_t)(low + ((high - low) * remain + step_x6 / 2U) / step_x6);
}
#endif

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

/* 按当前模式映射差值ADC。MEGA查表，其他模式保持原有分段线性。 */

/* 按当前模式进行ADC到LUX映射。 */
uint32_t Optical_ADC_To_Lux(uint32_t adc)
{
    uint32_t lux = 0;

    switch(iot_app_data_optical_current_mode)
    {
        case IOT_APP_OPTICAL_MODE_MEGA:
        {
            lux = optical_mega_adc_to_lux(adc);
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

/* 映射入口：先按当前模式的ADC上下限返回边界光强，范围内才执行映射。 */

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
