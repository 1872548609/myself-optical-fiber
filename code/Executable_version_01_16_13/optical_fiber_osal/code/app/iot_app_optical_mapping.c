/* 各功率模式的ADC范围、MEGA逐点查表、其他模式分段映射及光强限幅。 */

#include <stdint.h>
#include "iot_app_optical_zero.h"
#include "hal_types.h"
#include "iot_app_common_data.h"
#include "iot_app_optical_mapping.h"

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
 * 用拟合电压反推距离，按本次实测距离-LUX曲线离线插值，生成逐ADC值表。
 * 700mm对应差值约62，LUX=2820；更弱信号因测量接近满量程，
 * 采用(出厂零点23, 0)到(62, 2820)的连续线性连接，待实机校准。
 * 差值 >= 293 时饱和为9999。目标表值已是实测显示光强，
 * 不再重复乘1.4。表内光强未做60量化，保留检测/STA精度。
 */
static const uint16_t optical_mega_lux_lut[IOT_APP_OPTICAL_MEGA_ATT_ADC_VALUE_MAX + 1U] =
{
       0U,    0U,    0U,    0U,    0U,    0U,    0U,    0U,    0U,    0U,  /* delta_adc:   0~  9 */
       0U,    0U,    0U,    0U,    0U,    0U,    0U,    0U,    0U,    0U,  /* delta_adc:  10~ 19 */
       0U,    0U,    0U,    0U,   72U,  145U,  217U,  289U,  362U,  434U,  /* delta_adc:  20~ 29 */
     506U,  578U,  651U,  723U,  795U,  868U,  940U, 1012U, 1085U, 1157U,  /* delta_adc:  30~ 39 */
    1229U, 1302U, 1374U, 1446U, 1518U, 1591U, 1663U, 1735U, 1808U, 1880U,  /* delta_adc:  40~ 49 */
    1952U, 2025U, 2097U, 2169U, 2242U, 2314U, 2386U, 2458U, 2531U, 2603U,  /* delta_adc:  50~ 59 */
    2675U, 2748U, 2820U, 2840U, 2860U, 2880U, 2900U, 2919U, 2939U, 2958U,  /* delta_adc:  60~ 69 */
    2977U, 2996U, 3015U, 3033U, 3052U, 3070U, 3088U, 3106U, 3123U, 3141U,  /* delta_adc:  70~ 79 */
    3158U, 3175U, 3192U, 3209U, 3226U, 3245U, 3278U, 3311U, 3343U, 3368U,  /* delta_adc:  80~ 89 */
    3384U, 3399U, 3415U, 3441U, 3472U, 3502U, 3533U, 3551U, 3566U, 3581U,  /* delta_adc:  90~ 99 */
    3596U, 3620U, 3649U, 3678U, 3706U, 3741U, 3783U, 3824U, 3865U, 3904U,  /* delta_adc: 100~109 */
    3931U, 3958U, 3984U, 4011U, 4037U, 4063U, 4089U, 4114U, 4139U, 4165U,  /* delta_adc: 110~119 */
    4190U, 4214U, 4239U, 4265U, 4301U, 4337U, 4373U, 4409U, 4443U, 4466U,  /* delta_adc: 120~129 */
    4489U, 4512U, 4535U, 4558U, 4580U, 4603U, 4625U, 4647U, 4669U, 4696U,  /* delta_adc: 130~139 */
    4728U, 4760U, 4792U, 4824U, 4855U, 4878U, 4898U, 4919U, 4939U, 4959U,  /* delta_adc: 140~149 */
    4980U, 5019U, 5059U, 5098U, 5137U, 5176U, 5215U, 5245U, 5274U, 5302U,  /* delta_adc: 150~159 */
    5330U, 5358U, 5386U, 5414U, 5441U, 5468U, 5496U, 5523U, 5549U, 5576U,  /* delta_adc: 160~169 */
    5602U, 5629U, 5655U, 5681U, 5706U, 5732U, 5758U, 5798U, 5840U, 5882U,  /* delta_adc: 170~179 */
    5923U, 5964U, 6005U, 6046U, 6076U, 6100U, 6124U, 6147U, 6171U, 6194U,  /* delta_adc: 180~189 */
    6218U, 6242U, 6280U, 6318U, 6356U, 6394U, 6432U, 6469U, 6506U, 6543U,  /* delta_adc: 190~199 */
    6572U, 6601U, 6630U, 6659U, 6688U, 6716U, 6745U, 6773U, 6790U, 6804U,  /* delta_adc: 200~209 */
    6818U, 6832U, 6846U, 6859U, 6873U, 6886U, 6900U, 6939U, 6979U, 7018U,  /* delta_adc: 210~219 */
    7058U, 7097U, 7136U, 7174U, 7213U, 7251U, 7289U, 7327U, 7364U, 7402U,  /* delta_adc: 220~229 */
    7439U, 7476U, 7513U, 7550U, 7586U, 7622U, 7658U, 7694U, 7730U, 7765U,  /* delta_adc: 230~239 */
    7801U, 7836U, 7871U, 7905U, 7940U, 7974U, 8013U, 8053U, 8093U, 8132U,  /* delta_adc: 240~249 */
    8171U, 8210U, 8249U, 8287U, 8326U, 8364U, 8402U, 8440U, 8477U, 8515U,  /* delta_adc: 250~259 */
    8552U, 8589U, 8626U, 8662U, 8699U, 8735U, 8771U, 8807U, 8849U, 8895U,  /* delta_adc: 260~269 */
    8941U, 8986U, 9031U, 9076U, 9121U, 9165U, 9209U, 9253U, 9297U, 9341U,  /* delta_adc: 270~279 */
    9389U, 9440U, 9491U, 9541U, 9592U, 9642U, 9692U, 9742U, 9791U, 9840U,  /* delta_adc: 280~289 */
    9890U, 9938U, 9987U, 9999U,  /* delta_adc: 290~293 */
};

/*
 * 出厂零点时直接按ADC下标查表，无循环、乘除法或浮点。
 * 手动零点仍只影响原先第一段(ADC < 90)，保持90及以上曲线不变。
 * 在低段把当前零点~90等比例换算到出厂零点~90，再查同一张表。
 */
static uint32_t optical_mega_adc_to_lux(uint32_t adc)
{
    uint32_t zero = optical_zero_get();
    uint32_t span;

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

    return optical_mega_lux_lut[adc];
}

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
