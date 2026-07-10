/**************************************************************************************************
Filename:       iot_app_optical.c
Revised:        $Date: 2019-8-20 15:35
Revision:       $Revision: V1.0.0

Description:

Copyright 2021 uwaycon. All rights reserved.
                                                
**************************************************-*****************^******************************/
#include "main.h"

#ifdef __cplusplus
extern "C"
{
#endif

#ifdef _IOT_APP_OPTICAL_H
/*************************************************-*************************************************
*                                               NOTE
**************************************************-*****************^******************************/
//-- source insight use UTF-8 to encode, File->Reload As Encoding...->UTF-8
//-- source insight set default encode, Option->Preferences->Files->Default encoding->UTF-8

/*************************************************-*************************************************
*                                          CONSTANT DEFINED
**************************************************-*****************^******************************/
/*
//-- 实测友商的模式与PWM的关系，PB0输出的PWM时间周期如下
MEGA       : 200us + 100us + 100us + 100us, pulse 5us low, 240-9999, adc value range : 40mv - 216mv, 自己程序在友商相同距离下的adc的值的范围 : 0mv - 136mv
SUPER      : 100us + 50us  + 50us  + 50us,  pulse 5us low, 15-8000,  adc value range : 40mv - 2.00v, 自己程序在友商相同距离下的adc的值的范围 : 0mv - 1.28v
FINE       : 100us + 50us  + 50us  + 50us,  pulse 5us low, 3-4000,   adc value range : 40mv - 1.68v, 自己程序在友商相同距离下的adc的值的范围 : 0mv - 1.04v
HSP        : 50us  + 25us  + 25us  + 25us,  pulse 5us low, 3-4000,   adc value range : 40mv - 1.60v, 自己程序在友商相同距离下的adc的值的范围 : 0mv - 1.00v, 0 - 1070

//-- 实测友商的模式的ATT与PWM的关系，PA5输出的PWM时间周期如下
MEGA/SUPER/FINE : ATT
PWM PERIOD : 10khz 100us, ATT 0   : 60us low + 40us hi
PWM PERIOD : 10khz 100us, ATT 50  : 40us low + 60us hi
PWM PERIOD : 10khz 100us, ATT 100 : 20us low + 80us hi

PWM PERIOD : 10khz 100us, ATT 0   : 59us
PWM PERIOD : 10khz 100us, ATT 5   : 58us
PWM PERIOD : 10khz 100us, ATT 7   : 57us
PWM PERIOD : 10khz 100us, ATT 10  : 56us
PWM PERIOD : 10khz 100us, ATT 12  : 55us
PWM PERIOD : 10khz 100us, ATT 15  : 54us
PWM PERIOD : 10khz 100us, ATT 17  : 53us
PWM PERIOD : 10khz 100us, ATT 20  : 52us
PWM PERIOD : 10khz 100us, ATT 22  : 51us
PWM PERIOD : 10khz 100us, ATT 25  : 50us
PWM PERIOD : 10khz 100us, ATT 27  : 49us
PWM PERIOD : 10khz 100us, ATT 30  : 48us
PWM PERIOD : 10khz 100us, ATT 32  : 47us
PWM PERIOD : 10khz 100us, ATT 35  : 46us
PWM PERIOD : 10khz 100us, ATT 37  : 45us
PWM PERIOD : 10khz 100us, ATT 40  : 44us
PWM PERIOD : 10khz 100us, ATT 42  : 43us
PWM PERIOD : 10khz 100us, ATT 45  : 42us
PWM PERIOD : 10khz 100us, ATT 47  : 41us
PWM PERIOD : 10khz 100us, ATT 50  : 40us
PWM PERIOD : 10khz 100us, ATT 100 : 20us


HSP : ATT
PWM PERIOD : 10khz 100us, ATT 0   : 60us low + 40us hi
PWM PERIOD : 10khz 100us, ATT 100 : 40us low + 60us hi

PWM PERIOD : 10khz 100us, ATT 0   : 59us
PWM PERIOD : 10khz 100us, ATT 7   : 58us
PWM PERIOD : 10khz 100us, ATT 12  : 57us
PWM PERIOD : 10khz 100us, ATT 17  : 56us
PWM PERIOD : 10khz 100us, ATT 22  : 55us
PWM PERIOD : 10khz 100us, ATT 27  : 54us
PWM PERIOD : 10khz 100us, ATT 32  : 53us
PWM PERIOD : 10khz 100us, ATT 37  : 52us
PWM PERIOD : 10khz 100us, ATT 42  : 51us
PWM PERIOD : 10khz 100us, ATT 47  : 50us
PWM PERIOD : 10khz 100us, ATT 52  : 49us
PWM PERIOD : 10khz 100us, ATT 57  : 48us
PWM PERIOD : 10khz 100us, ATT 62  : 47us
PWM PERIOD : 10khz 100us, ATT 67  : 46us
PWM PERIOD : 10khz 100us, ATT 72  : 45us
PWM PERIOD : 10khz 100us, ATT 77  : 44us
PWM PERIOD : 10khz 100us, ATT 82  : 43us
PWM PERIOD : 10khz 100us, ATT 87  : 42us
PWM PERIOD : 10khz 100us, ATT 92  : 41us
PWM PERIOD : 10khz 100us, ATT 97  : 40us
PWM PERIOD : 10khz 100us, ATT 100 : 39us

*/
/*
// 计算每个模式的噪声值，多次无光采集ADC值，对取样数据去平均值和标准差，最后对它们的和取整，得到的就是噪声值（仍需检验和修改）
*/

// MEGA模式
#define IOT_APP_OPTICAL_ADC14_FULL_SCALE                            16380UL
#define IOT_APP_OPTICAL_ADC14_SCALE                                 4UL
#define IOT_APP_OPTICAL_MEGA_ATT_ADC_VALUE_MIN                      28      /* 7 * 4 */
#define IOT_APP_OPTICAL_MEGA_ATT_ADC_VALUE_MAX                      3600    /* 300 * 4 */
#define IOT_APP_OPTICAL_MEGA_ATT_ADC_NOISE_VALUE                    60      /* 15 * 4 */
#define IOT_APP_OPTICAL_MEGA_ATT_LUX_VALUE_ZERO                     0     //==100
#define IOT_APP_OPTICAL_MEGA_ATT_LUX_VALUE_MIN                      0
#define IOT_APP_OPTICAL_MEGA_ATT_LUX_VALUE_MAX                      9999 + IOT_APP_OPTICAL_MEGA_ATT_LUX_VALUE_ZERO

#define IOT_APP_OPTICAL_SUPER_ATT_ADC_VALUE_MIN                     3
#define IOT_APP_OPTICAL_SUPER_ATT_ADC_VALUE_MAX                     1100    //==1100
#define IOT_APP_OPTICAL_SUPER_ATT_LUX_VALUE_MIN                     0
#define IOT_APP_OPTICAL_SUPER_ATT_LUX_VALUE_MAX                     8000
#define IOT_APP_OPTICAL_SUPER_ATT_ADC_NOISE_VALUE                   17

#define IOT_APP_OPTICAL_FINE_ATT_ADC_VALUE_MIN                      3
#define IOT_APP_OPTICAL_FINE_ATT_ADC_VALUE_MAX                      800     //==800
#define IOT_APP_OPTICAL_FINE_ATT_LUX_VALUE_MIN                      0
#define IOT_APP_OPTICAL_FINE_ATT_LUX_VALUE_MAX                      4000
#define IOT_APP_OPTICAL_FINE_ATT_ADC_NOISE_VALUE                    16

#define IOT_APP_OPTICAL_HSP_ATT_ADC_VALUE_MIN                       3
#define IOT_APP_OPTICAL_HSP_ATT_ADC_VALUE_MAX                       950     //== 950
#define IOT_APP_OPTICAL_HSP_ATT_LUX_VALUE_MIN                       0
#define IOT_APP_OPTICAL_HSP_ATT_LUX_VALUE_MAX                       4000
#define IOT_APP_OPTICAL_HSP_ATT_ADC_NOISE_VALUE                     19
/*************************************************-*************************************************
*                                             INCLUDES
**************************************************-*****************^******************************/

/*************************************************-*************************************************
*                                          CONSTANT DEFINED
**************************************************-*****************^******************************/
//-- ATT : CC value 20us - 60us, 0->max, 100->min
#define IOT_APP_OPTICAL_ATT_PWM_PERIOD_VALUE                        4800

#define IOT_APP_OPTICAL_ATT_PWM_CC_VALUE_MAX                        4704

#define IOT_APP_OPTICAL_ATT_PWM_CC1_VALUE_MAX                       2960    //-- 实际2880就可以，但是方便加减整数计算，step为20，即将最大值设置为2960， 20 * 100 = 2000
#define IOT_APP_OPTICAL_ATT_PWM_CC1_VALUE_MIN                       960
#define IOT_APP_OPTICAL_ATT_PWM_CC1_VALUE_STEP                      20

//-- HSP MODE ATT : CC value 40us - 60us, 0->max, 100->min
#define IOT_APP_OPTICAL_HSP_ATT_PWM_CC1_VALUE_MAX                   2920    //-- 实际2880就可以，但是方便加减整数计算，step为10，即将最大值设置为2920， 10 * 100 = 1000
#define IOT_APP_OPTICAL_HSP_ATT_PWM_CC1_VALUE_MIN                   1920
#define IOT_APP_OPTICAL_HSP_ATT_PWM_CC1_VALUE_STEP                  10

#define IOT_APP_OPTICAL_ATT_PERIOD_VALUE_25US                       1200
#define IOT_APP_OPTICAL_ATT_PERIOD_VALUE_50US                       2400
#define IOT_APP_OPTICAL_ATT_PERIOD_VALUE_100US                      4800
#define IOT_APP_OPTICAL_ATT_PERIOD_VALUE_200US                      9600

#define IOT_APP_OPTICAL_KEY_MASK                                    (HAL_KEY_SET|HAL_KEY_RIGHT_SUB|HAL_KEY_LEFT_ADD)

#define IOT_APP_OPTICAL_ADC_DATA_BUF_SIZE                           100
#define IOT_APP_OPTICAL_ADC_DELTA_MIN_DATA_BUF_SIZE                 50

#define IOT_APP_OPTICAL_LONG_PERIOD_START_COUNT                     2
#define IOT_APP_OPTICAL_SHORT_PERIOD_START_COUNT                    3

#define IOT_APP_OPTICAL_FIRST_ORDER_FILTER_ALPHA                    1

//== 光强自动调整参数，步长和容差
#define IOT_APP_OPTICAL_AUTO_ADJUST_INTENSITY_STEP                  1  // 调整步长
#define IOT_APP_OPTICAL_AUTO_ADJUST_INTENSITY_TOLERANCE             10 // 允许的误差范围

#define IOT_APP_OPTICAL_ADC_NOISE_VALUE                             15

/*************************************************-*************************************************
*                                               MACRO
**************************************************-*****************^******************************/
#ifdef APM32F051

#define IOT_APP_OPTICAL_ADC_INTERRUPT_FUNC()                        void ADC1_COMP_IRQHandler(void)
#define IOT_APP_OPTICAL_ADC_INTERRUPT_ACTIVE()                      (ADC->STS & (uint32_t)(ADC_INT_FLAG_CC & 0xff))
#define IOT_APP_OPTICAL_ADC_INTERRUPT_FLAG_CLEAR()                  {}
#define IOT_APP_OPTICAL_ADC_INTERRUPT_FLAG_CLEAR_ALL()              {ADC->STS = 0xff;}
#define IOT_APP_OPTICAL_ADC_VALUE()                                 ((uint16_t)ADC->DATA)
#define IOT_APP_OPTICAL_ADC_START()                                 {if (iot_app_optical_adc_init_flag)ADC->CTRL_B.STARTCEN = BIT_SET;}
#define IOT_APP_OPTICAL_ADC_STOP()                                  {ADC->CTRL_B.STOPCEN = BIT_SET;}

#define IOT_APP_OPTICAL_ATT_PWM_INTERRUPT_FUNC()                    void TMR14_IRQHandler(void)

#define IOT_APP_OPTICAL_ATT_PERIOD_INTERRUPT_FUNC()                 void TMR3_IRQHandler(void)

#define IOT_APP_OPTICAL_DMA_INTERRUPT_FUNC()                        void DMA1_CH1_IRQHandler(void)
#define IOT_APP_OPTICAL_DMA_INTERRUPT_FLAG_ACTIVE()                 (1)
#define IOT_APP_OPTICAL_DMA_INTERRUPT_FLAG_CLEAR()                  {DMA1->INTFCLR |= (uint32_t)(DMA1_INT_FLAG_AL1 & 0x0FFFFFFF);}

#define IOT_APP_OPTICAL_TIMER_ATT_PERIOD_CHANNEL_1_INTERRUPT()       ((TMR3->STS & TMR_INT_FLAG_CH1) != 0)
#define IOT_APP_OPTICAL_TIMER_ATT_PERIOD_CHANNEL_1_INTERRUPT_CLEAR() {TMR3->STS = ~TMR_INT_FLAG_CH1;}
#define IOT_APP_OPTICAL_TIMER_ATT_PERIOD_CHANNEL_2_INTERRUPT()       ((TMR3->STS & TMR_INT_FLAG_CH2) != 0)
#define IOT_APP_OPTICAL_TIMER_ATT_PERIOD_CHANNEL_2_INTERRUPT_CLEAR() {TMR3->STS = ~TMR_INT_FLAG_CH2;}
#define IOT_APP_OPTICAL_TIMER_ATT_PERIOD_CHANNEL_3_INTERRUPT()       ((TMR3->STS & TMR_INT_FLAG_CH3) != 0)
#define IOT_APP_OPTICAL_TIMER_ATT_PERIOD_CHANNEL_3_INTERRUPT_CLEAR() {TMR3->STS = ~TMR_INT_FLAG_CH3;}
#define IOT_APP_OPTICAL_TIMER_ATT_PERIOD_CHANNEL_4_INTERRUPT()       ((TMR3->STS & TMR_INT_FLAG_CH4) != 0)
#define IOT_APP_OPTICAL_TIMER_ATT_PERIOD_CHANNEL_4_INTERRUPT_CLEAR() {TMR3->STS = ~TMR_INT_FLAG_CH4;}
#define IOT_APP_OPTICAL_TIMER_ATT_PERIOD_UPDATE_INTERRUPT()          ((TMR3->STS & TMR_INT_FLAG_UPDATE) != 0)
#define IOT_APP_OPTICAL_TIMER_ATT_PERIOD_UPDATE_INTERRUPT_CLEAR()    {TMR3->STS = ~TMR_INT_FLAG_UPDATE;}
#define IOT_APP_OPTICAL_TIMER_ATT_PERIOD_RELOAD(value)               {TMR3->AUTORLD = value;}

#define IOT_APP_OPTICAL_TIMER_ATT_PWM_CHANNEL_1_INTERRUPT()         ((TMR14->STS & TMR_INT_FLAG_CH1) != 0)
#define IOT_APP_OPTICAL_TIMER_ATT_PWM_CHANNEL_1_INTERRUPT_CLEAR()   {TMR14->STS = ~TMR_INT_FLAG_CH1;}
#define IOT_APP_OPTICAL_TIMER_ATT_PWM_UPDATE_INTERRUPT()            ((TMR14->STS & TMR_INT_FLAG_UPDATE) != 0)
#define IOT_APP_OPTICAL_TIMER_ATT_PWM_UPDATE_INTERRUPT_CLEAR()      {TMR14->STS = ~TMR_INT_FLAG_UPDATE;}

#else

#define IOT_APP_OPTICAL_ADC_INTERRUPT_FUNC()                        void ADC_COMP_IRQHandler(void)
//#define IOT_APP_OPTICAL_ADC_INTERRUPT_ACTIVE()                      ((std_adc_get_interrupt_enable(ADC_INTERRUPT_EOC)) && (std_adc_get_flag(ADC_FLAG_EOC)))
#define IOT_APP_OPTICAL_ADC_INTERRUPT_ACTIVE()                      (ADC->ISR & (ADC_FLAG_EOC))
#define IOT_APP_OPTICAL_ADC_INTERRUPT_FLAG_CLEAR()                  {ADC->ISR = ADC_FLAG_EOC;}
#define IOT_APP_OPTICAL_ADC_INTERRUPT_FLAG_CLEAR_ALL()              {}
#define IOT_APP_OPTICAL_ADC_VALUE()                                 std_adc_get_conversion_value()
#define IOT_APP_OPTICAL_ADC_START()                                 {if (iot_app_optical_adc_init_flag)ADC->CTRL_B.STARTCEN = BIT_SET;}
#define IOT_APP_OPTICAL_ADC_STOP()                                  {ADC->CTRL_B.STOPCEN = BIT_SET;}

#define IOT_APP_OPTICAL_ATT_PWM_INTERRUPT_FUNC()                    void TIM5_IRQHandler(void)

#define IOT_APP_OPTICAL_ATT_PERIOD_INTERRUPT_FUNC()                 void TIM3_IRQHandler(void)

#define IOT_APP_OPTICAL_DMA_INTERRUPT_FUNC()                        void DMA1_CH1_IRQHandler(void)
#define IOT_APP_OPTICAL_DMA_INTERRUPT_FLAG_ACTIVE()                 ((std_dma_get_interrupt_enable(DMA_CHANNEL_0, DMA_INTERRUPT_TF)) && (std_dma_get_flag(DMA_FLAG_TF0)))
#define IOT_APP_OPTICAL_DMA_INTERRUPT_FLAG_CLEAR()                  {std_dma_clear_flag(DMA_FLAG_TF0);}


#define IOT_APP_OPTICAL_TIMER_ATT_PERIOD_CHANNEL_1_INTERRUPT()       ((TIM3->SR & TIM_FLAG_CC3) != 0)
#define IOT_APP_OPTICAL_TIMER_ATT_PERIOD_CHANNEL_1_INTERRUPT_CLEAR() {TIM3->SR = ~TIM_FLAG_CC3;}
#define IOT_APP_OPTICAL_TIMER_ATT_PERIOD_CHANNEL_2_INTERRUPT()       ((TIM3->SR & TIM_FLAG_CC1) != 0)
#define IOT_APP_OPTICAL_TIMER_ATT_PERIOD_CHANNEL_2_INTERRUPT_CLEAR() {TIM3->SR = ~TIM_FLAG_CC1;}
#define IOT_APP_OPTICAL_TIMER_ATT_PERIOD_CHANNEL_3_INTERRUPT()       ((TIM3->SR & TIM_FLAG_CC2) != 0)
#define IOT_APP_OPTICAL_TIMER_ATT_PERIOD_CHANNEL_3_INTERRUPT_CLEAR() {TIM3->SR = ~TIM_FLAG_CC2;}
#define IOT_APP_OPTICAL_TIMER_ATT_PERIOD_CHANNEL_4_INTERRUPT()       ((TIM3->SR & TIM_FLAG_CC4) != 0)
#define IOT_APP_OPTICAL_TIMER_ATT_PERIOD_CHANNEL_4_INTERRUPT_CLEAR() {TIM3->SR = ~TIM_FLAG_CC4;}
#define IOT_APP_OPTICAL_TIMER_ATT_PERIOD_UPDATE_INTERRUPT()          ((TIM3->SR & TIM_FLAG_UPDATE) != 0)
#define IOT_APP_OPTICAL_TIMER_ATT_PERIOD_UPDATE_INTERRUPT_CLEAR()    {TIM3->SR = ~TIM_FLAG_UPDATE;}
#define IOT_APP_OPTICAL_TIMER_ATT_PERIOD_RELOAD(value)               {TIM3->ARR = value;}

#define IOT_APP_OPTICAL_TIMER_ATT_PWM_CHANNEL_1_INTERRUPT()         ((TIM5->SR & TIM_FLAG_CC1) != 0)
#define IOT_APP_OPTICAL_TIMER_ATT_PWM_CHANNEL_1_INTERRUPT_CLEAR()   {TIM5->SR = (~(TIM_FLAG_CC1));}
#define IOT_APP_OPTICAL_TIMER_ATT_PWM_UPDATE_INTERRUPT()            ((TIM5->SR & TIM_FLAG_UPDATE) != 0)
#define IOT_APP_OPTICAL_TIMER_ATT_PWM_UPDATE_INTERRUPT_CLEAR()      {TIM5->SR = (~(TIM_FLAG_UPDATE));}

#endif

#define IOT_APP_DATA_MIDDLE(a, b, c)                                ((a >  b) ? (b > c ? b : (a > c ? c : a)) : (a > c ? a : (b > c ? c : b)))
#define IOT_APP_DATA_MIN(a, b, c)                                   ((a >= b) ? (b >= c ? c : b) : (a >= c ? c : a))
#define IOT_APP_DATA_ABS(a, b)                                      ((a >= b) ? (a - b) : (b - a))

/*************************************************-*************************************************
*                                           STRUCT DEFINED
**************************************************-*****************^******************************/

/*************************************************-*************************************************
*                                          GLOBAL VARIABLES
**************************************************-*****************^******************************/

/*************************************************-*************************************************
*                                          LOCAL VARIABLES
**************************************************-*****************^******************************/
uint8_t  iot_app_optical_task_id;   // 任务ID，由OSAL分配，用于内部任务/事件处理
uint16_t iot_app_optical_timer14_pwm_cc_value = IOT_APP_OPTICAL_ATT_PWM_CC1_VALUE_MIN;//-- 0-100 : max-min, step

uint8_t  iot_app_optical_timer3_period_count = 0;
uint32_t iot_app_optical_timer3_period_short = IOT_APP_OPTICAL_ATT_PERIOD_VALUE_25US;
uint32_t iot_app_optical_timer3_period_long  = IOT_APP_OPTICAL_ATT_PERIOD_VALUE_50US;

uint8_t  iot_app_optical_adc_init_flag = 0;
uint8_t  iot_app_optical_adc_data_index = 0;
uint16_t iot_app_optical_adc_data[IOT_APP_OPTICAL_ADC_DATA_BUF_SIZE] = {0};

//== 过采样mega模式
#define IOT_APP_OPTICAL_MEGA_ADC14_SAMPLE_COUNT    16U

uint8_t  iot_app_optical_mega_adc_data_index = 0U;
uint16_t iot_app_optical_mega_adc_data[
    IOT_APP_OPTICAL_MEGA_ADC14_SAMPLE_COUNT] = {0};

uint32_t iot_app_optical_mega_adc_sum = 0U;

uint16_t iot_app_optical_adc_read_vdd_count = 0;
uint16_t iot_app_optical_adc_interrupt_count = 0;
int16_t  iot_app_optical_adc_delta_min_data[IOT_APP_OPTICAL_ADC_DELTA_MIN_DATA_BUF_SIZE] = {0};
uint8_t  iot_app_optical_adc_delta_min_data_index = 0;

//== 光强映射上下限噪声容限
iot_app_optical_adc_to_lux_t iot_app_optical_adc_to_lux_table[IOT_APP_OPTICAL_MODE_MAX] = 
{
    {IOT_APP_OPTICAL_MEGA_ATT_ADC_VALUE_MIN , IOT_APP_OPTICAL_MEGA_ATT_ADC_VALUE_MAX    , IOT_APP_OPTICAL_MEGA_ATT_LUX_VALUE_MIN    , IOT_APP_OPTICAL_MEGA_ATT_LUX_VALUE_MAX    ,IOT_APP_OPTICAL_MEGA_ATT_ADC_NOISE_VALUE   },
    {IOT_APP_OPTICAL_SUPER_ATT_ADC_VALUE_MIN, IOT_APP_OPTICAL_SUPER_ATT_ADC_VALUE_MAX   , IOT_APP_OPTICAL_SUPER_ATT_LUX_VALUE_MIN   , IOT_APP_OPTICAL_SUPER_ATT_LUX_VALUE_MAX   ,IOT_APP_OPTICAL_SUPER_ATT_ADC_NOISE_VALUE  },
    {IOT_APP_OPTICAL_FINE_ATT_ADC_VALUE_MIN , IOT_APP_OPTICAL_FINE_ATT_ADC_VALUE_MAX    , IOT_APP_OPTICAL_FINE_ATT_LUX_VALUE_MIN    , IOT_APP_OPTICAL_FINE_ATT_LUX_VALUE_MAX    ,IOT_APP_OPTICAL_FINE_ATT_ADC_NOISE_VALUE   },
    {IOT_APP_OPTICAL_HSP_ATT_ADC_VALUE_MIN  , IOT_APP_OPTICAL_HSP_ATT_ADC_VALUE_MAX     , IOT_APP_OPTICAL_HSP_ATT_LUX_VALUE_MIN     , IOT_APP_OPTICAL_HSP_ATT_LUX_VALUE_MAX     ,IOT_APP_OPTICAL_HSP_ATT_ADC_NOISE_VALUE    },
};

/*************************************************-*************************************************
*                                          LOCAL VARIABLES
**************************************************-*****************^******************************/
int16_t  delta_data = 0;
int16_t  delta_min;
int16_t  delta_temp[3];
uint8_t  delta_positive_threshold_count = 0;
uint8_t  delta_negative_threshold_count = 0;


uint32_t iot_app_optical_peak_reduction_lux = 0;            // 记录最终锁定 ATT 下、经过映射增益后的光强值

static uint8_t iot_app_optical_mega_adc14_filter_init = 0U;
/*==========================================================
 * 饱和消除完成后的统一映射增益
 *
 * 保存单位：百分比 x100（保留 0.01% 精度）
 *
 * 0     ：关闭补偿，完全使用原始 ADC -> lux 映射
 * 10000 ：100.00%，等同于不补偿
 * 11111 ：111.11%，映射完成后放大 1.1111 倍
 *  9000 ： 90.00%，映射完成后缩小 0.9000 倍
 *
 * 说明：
 * - 不使用 float，避免 MCU 浮点运算开销。
 * - 最终 lux 在乘法、除法后才四舍五入为整数。
 * - 新一轮饱和消除开始前必须清零，避免旧增益参与闭环。
 *==========================================================*/
/*
 * 饱和消除后的软件增益总开关
 *
 * 1：开启软件增益。
 *    饱和消除结束后，若 ATT 无法继续逼近目标，
 *    则按 target_lux / best_lux 建立局部映射增益。
 *
 * 0：关闭软件增益。
 *    饱和消除仍会正常搜索 ATT、记录 best_att、
 *    锁定最终 ATT，但显示值、输出判断、STA 等
 *    全部保持原始 ADC -> lux 映射结果。
 */
#define IOT_APP_OPTICAL_PEAK_GAIN_ENABLE              1U

#define IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_SCALE      10000UL

/*
 * 允许的局部映射补偿范围：
 *
 * 5000  = 50.00%
 * 10000 = 100.00%
 * 20000 = 200.00%
 */
#define IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_MIN         5000UL
#define IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_MAX        20000UL

/*
 * 0：关闭补偿。
 * 非 0：完整映射完成后需要乘以的百分比 x100。
 */
uint16_t iot_app_optical_peak_gain_percent_x100 = 0U;

/*
 * 这些函数在后文定义；此处声明是因为映射和模式切换函数会提前调用。
 */
static void iot_app_optical_peak_gain_clear(void);
static void iot_app_optical_peak_gain_build(uint16_t target_lux,
                                             uint16_t final_lux);
static uint16_t optical_apply_peak_gain(uint16_t lux);
/**************************************************************************************************
 * 饱和消除：快速光强闭环参数
 *
 * ATT 增大 = 增光 = iot_app_optical_trigger_lux 增大
 * ATT 减小 = 减光 = iot_app_optical_trigger_lux 减小
 **************************************************************************************************/

/*
 * 自动调节允许低于手动 ATT=0。
 *
 * 现有 iot_app_optical_set_att() 的负数分支本来就是给自动调节
 * 使用更低 PWM 光强准备的，因此饱和时允许继续往负 ATT 降光。
 */
#define IOT_APP_OPTICAL_PEAK_ATT_MIN                  (-40)
#define IOT_APP_OPTICAL_PEAK_ATT_MAX                  100

/* 饱和消除事件周期为 10ms；每次改 ATT 后等待约 40ms。 */
#define IOT_APP_OPTICAL_PEAK_SETTLE_TICK              4U

/* 每个 ATT 点读取 3 次快速光强，取中值。 */
#define IOT_APP_OPTICAL_PEAK_LUX_SAMPLE_COUNT         3U

/* 同一 ATT 下，三次快速光强的最大允许跨度。*/
#define IOT_APP_OPTICAL_PEAK_SAMPLE_STABLE_SPAN_MAX   80U

/* 连续两轮落入容差，才真正完成。 */
#define IOT_APP_OPTICAL_PEAK_MATCH_CONFIRM_COUNT      2U

/* 接近映射最大值时，快速减光。 */
#define IOT_APP_OPTICAL_PEAK_SATURATION_STEP          8

/* 目标尚未夹住时的粗调步长。 */
#define IOT_APP_OPTICAL_PEAK_COARSE_STEP              4

/* 插值预测时，限制单次最大 ATT 改变量。 */
#define IOT_APP_OPTICAL_PEAK_MAX_PREDICT_STEP         6

/* 防止异常光路、异常参数导致无限搜索。 */
#define IOT_APP_OPTICAL_PEAK_MAX_EVALUATE_COUNT       100U

typedef enum
{
    IOT_APP_OPTICAL_PEAK_STATE_IDLE = 0,
    IOT_APP_OPTICAL_PEAK_STATE_WAIT_SETTLE,
    IOT_APP_OPTICAL_PEAK_STATE_SAMPLE,
} iot_app_optical_peak_state_t;

typedef struct
{
    uint8_t running;
    uint8_t mode;

    iot_app_optical_peak_state_t state;

    int8_t current_att;      //== 当前饱和消除后的att
    int8_t pre_att;

    /*
     * 搜索过程中的历史最优点。
     * 无法严格达到目标时，最终保留这个 ATT。
     */
    uint8_t best_valid;
    int8_t best_att;
    uint16_t best_lux;
    uint16_t best_error;

    /*
     * 本次饱和消除的快速光强目标。
     * 直接来自 STA，不再反算成 ADC。
     */
    uint16_t target_lux;

    /*
     * 快速光强接近模式上限时，认为映射已进入饱和区域。
     */
    uint16_t saturation_lux;

    uint16_t lux_tolerance;

    /*
     * high_lux：快速光强大于目标，光偏强。
     * low_lux ：快速光强小于目标，光偏弱。
     *
     * ATT 增大=增光，因此正常情况下：
     * high_att > low_att。
     */
    uint8_t high_valid;
    int8_t high_att;
    uint16_t high_lux;

    uint8_t low_valid;
    int8_t low_att;
    uint16_t low_lux;

    uint8_t settle_tick;      //== 设定开始稳定次数tick

    uint8_t sample_count;     //== 采样确认次数
    uint16_t sample[IOT_APP_OPTICAL_PEAK_LUX_SAMPLE_COUNT];  //== 采到的光强

    uint8_t match_count;
    uint8_t evaluate_count;
} iot_app_optical_peak_ctrl_t;

static iot_app_optical_peak_ctrl_t iot_app_optical_peak_ctrl;

/**************************************************************************************************    
 *
 * 滤波+光强映射转换
 *
 **************************************************************************************************/
uint32_t Optical_ADC_To_Lux(uint32_t adc)
{
    uint32_t lux = 0;

    switch(iot_app_data_optical_current_mode)
    {
       case IOT_APP_OPTICAL_MODE_MEGA:
        {
            /*
             * MEGA 14 位 ADC 映射：
             *
             * ADC      lux
             * 0        0
             * 120      240
             * 320      1040
             * 640      3600
             * 920      6540
             * 3600     9999
             *
             * 0~3600 都参与 lux 映射。
             */
            if (adc <= 120U)
            {
                lux =
                    (adc * 240U + 60U) /
                    120U;
            }
            else if (adc <= 320U)
            {
                lux =
                    240U +
                    (((adc - 120U) * 800U) + 100U) /
                    200U;
            }
            else if (adc <= 640U)
            {
                lux =
                    1040U +
                    (((adc - 320U) * 2560U) + 160U) /
                    320U;
            }
            else if (adc <= 920U)
            {
                lux =
                    3600U +
                    (((adc - 640U) * 2940U) + 140U) /
                    280U;
            }
            else if (adc <= 3600U)
            {
                /*
                 * 920 ~ 3600 ADC
                 * 6540 ~ 9999 lux
                 *
                 * 让实际可到达的高 ADC 区间继续参与映射，
                 * 不会提前封顶。
                 */
                lux =
                    6540U +
                    (((adc - 920U) * 3459U) + 1340U) /
                    2680U;
            }
            else
            {
                lux = 9999U;
            }
        }
        break;

        case IOT_APP_OPTICAL_MODE_SUPER:
        {
            //== adc有效范围大约 3~1100
            if (adc <= 80)                lux = adc * 2;                           
            else if (adc <= 250)         lux = 80 * 2 + (adc - 80) * 4;           
            else if (adc <= 600)         lux = 80 * 2 + 170 * 4 + (adc - 250) * 7;
            else                         lux = 80 * 2 + 170 * 4 + 350 * 7 + (adc - 600) * 10;

            if (lux > 8000) lux = 8000;
        } break;

        case IOT_APP_OPTICAL_MODE_FINE:
        {
            //== adc有效范围大约 3~800
            if (adc <= 60)                lux = adc * 2;
            else if (adc <= 180)         lux = 60 * 2 + (adc - 60) * 3;
            else if (adc <= 420)         lux = 60 * 2 + 120 * 3 + (adc - 180) * 5;
            else                         lux = 60 * 2 + 120 * 3 + 240 * 5 + (adc - 420) * 7;

            if (lux > 4000) lux = 4000;
        } break;

        case IOT_APP_OPTICAL_MODE_HIGH_SPEED:
        {
            //== adc有效范围大约 3~950
            if (adc <= 70)                lux = adc * 2;
            else if (adc <= 220)         lux = 70 * 2 + (adc - 70) * 3;
            else if (adc <= 500)         lux = 70 * 2 + 150 * 3 + (adc - 220) * 5;
            else                         lux = 70 * 2 + 150 * 3 + 280 * 5 + (adc - 500) * 6;

            if (lux > 4000) lux = 4000;
        } break;

        default:
            lux = 0;
        break;
    }

    return lux;
}

 //= 滑动平均
#define WINDOW_SIZE 5

static uint32_t buffer[WINDOW_SIZE] = {0};
static uint32_t buffer_sum = 0;
static uint8_t  buffer_index = 0;
static uint8_t  buffer_init = 0;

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

    return buffer_sum / WINDOW_SIZE;
}

/*************************************************
 * 光强显示稳定 + 输出快速判断
 *
 * 1. iot_app_optical_trigger_lux：快速光强，用于输出判断，不走慢显示滤波
 * 2. iot_app_data_optical_current_lux：显示光强，走显示用慢跟随，避免1ADC抖动导致数码管大跳动
 * 3. ADC映射上下限不变，仍然保持原来的范围
 *************************************************/

#define OPTICAL_DISPLAY_ADC_DEADBAND      2U     // ±2 ADC 内认为是抖动，不更新显示
#define OPTICAL_DISPLAY_ADC_FAST_BAND     24U    // ADC大变化时快速跟随
#define OPTICAL_DISPLAY_ADC_SLOW_DIV      4U     // 小变化时，每次跟随差值的1/4

#define OPTICAL_OUTPUT_ON_COUNT           2U     // 连续2次满足才打开输出
#define OPTICAL_OUTPUT_OFF_COUNT          2U     // 连续2次满足才关闭输出

#define OPTICAL_OUTPUT_HYS_MEGA           120U   // MEGA阈值滞回，单位lux
#define OPTICAL_OUTPUT_HYS_SUPER          50U
#define OPTICAL_OUTPUT_HYS_FINE           30U
#define OPTICAL_OUTPUT_HYS_HSP            30U

static uint32_t optical_display_delta_adc = 0;
static uint8_t  optical_display_adc_init = 0;
static uint8_t  optical_display_mode_backup = 0xff;

/*
 * 快速光强：输出判断使用它
 */
static uint16_t iot_app_optical_trigger_lux = 0;

//== 取绝对值
static uint32_t optical_abs_diff_u32(uint32_t a, uint32_t b)
{
    return (a >= b) ? (a - b) : (b - a);
}

//== 输出模式应差
static uint16_t optical_get_output_hys_lux(void)
{
    switch (iot_app_data_optical_current_mode)
    {
        case IOT_APP_OPTICAL_MODE_MEGA:
            return OPTICAL_OUTPUT_HYS_MEGA;

        case IOT_APP_OPTICAL_MODE_SUPER:
            return OPTICAL_OUTPUT_HYS_SUPER;

        case IOT_APP_OPTICAL_MODE_FINE:
            return OPTICAL_OUTPUT_HYS_FINE;

        case IOT_APP_OPTICAL_MODE_HIGH_SPEED:
            return OPTICAL_OUTPUT_HYS_HSP;

        default:
            return 50U;
    }
}

//== 光强映射
static uint16_t optical_delta_adc_to_lux_raw(uint32_t delta_adc)
{
    iot_app_optical_adc_to_lux_t *table;

    table = &iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode];

    if (delta_adc >= table->adc_max)
    {
        return (uint16_t)table->lux_max;
    }

    if (delta_adc <= table->adc_min)
    {
        return (uint16_t)table->lux_min;
    }

    return (uint16_t)Optical_ADC_To_Lux(delta_adc);
}

//== 零点偏移
static uint16_t optical_lux_limit_and_offset(uint16_t lux)
{
    int32_t adjusted_lux;
    iot_app_optical_adc_to_lux_t *table;

    table = &iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode];

    adjusted_lux = (int32_t)lux;

    /*
     * MEGA 零点偏移
     */
    if ((iot_app_data_optical_current_mode == IOT_APP_OPTICAL_MODE_MEGA) &&
        IOT_APP_OPTICAL_MEGA_ATT_LUX_VALUE_ZERO)
    {
        adjusted_lux -= IOT_APP_OPTICAL_MEGA_ATT_LUX_VALUE_ZERO;
    }

    //== 限幅
    if (adjusted_lux < (int32_t)table->lux_min)
    {
        adjusted_lux = table->lux_min;
    }
    else if (adjusted_lux > (int32_t)table->lux_max)
    {
        adjusted_lux = table->lux_max;
    }

//    return (uint16_t)adjusted_lux;
/*
     * 原始 ADC -> lux 映射、零点偏移、范围限制全部完成后，
     * 在这里统一乘以饱和消除生成的局部增益百分比。
     *
     * 因此后续的显示、输出判断、STA、区域检测和计数，
     * 读取到的都是同一条“补偿后的映射曲线”。
     *
     * 增益为 0 时，optical_apply_peak_gain() 原样返回，
     * 与原版映射行为完全一致。
     */
    return optical_apply_peak_gain((uint16_t)adjusted_lux);
}


#define IOT_APP_OPTICAL_MEGA_DISPLAY_DROP_ADC14_LSB    1U

/*
 * 仅用于数码管显示：
 *
 * MEGA 内部 ADC 是 14 位；
 * 显示时把新增的低 2 位抹掉，
 * 即显示 ADC 对齐到 4 的整数倍。
 *
 * 例如：
 * 1234 -> 1232
 * 1235 -> 1236
 * 1236 -> 1236
 * 1237 -> 1236
 *
 * 内部快速值、输出判断、STA、饱和消除
 * 都不会走这里。
 */
static uint32_t optical_display_adc_quantize(uint32_t adc)
{
#if (IOT_APP_OPTICAL_MEGA_DISPLAY_DROP_ADC14_LSB != 0U)

    if (iot_app_data_optical_current_mode ==
        IOT_APP_OPTICAL_MODE_MEGA)
    {
        /*
         * 四舍五入到 4 的整数倍：
         *
         * +2      ：四舍五入
         * & ~0x03 ：清掉 ADC14 新增的低 2 位
         */
        adc = (adc + 2U) & ~0x03U;
    }

#endif

    return adc;
}
//== 平滑消抖
static uint32_t optical_display_adc_smooth(uint32_t new_adc)
{
    int32_t diff;
    uint32_t abs_diff;
    uint32_t step;
    uint32_t deadband;
    uint32_t fast_band;
    iot_app_optical_adc_to_lux_t *table;

    table =
        &iot_app_optical_adc_to_lux_table[
            iot_app_data_optical_current_mode];

    /*
     * 当前只有 MEGA 使用 14 位 ADC 量纲：
     *
     * 原 12 位显示滤波参数：
     * deadband = 2
     * fast_band = 24
     *
     * MEGA 14 位下保持相同物理范围，
     * 所以 ADC 门限扩大 4 倍。
     */
    deadband = OPTICAL_DISPLAY_ADC_DEADBAND;
    fast_band = OPTICAL_DISPLAY_ADC_FAST_BAND;

    if (iot_app_data_optical_current_mode ==
        IOT_APP_OPTICAL_MODE_MEGA)
    {
        deadband *= 4U;       // 2  -> 8
        fast_band *= 4U;      // 24 -> 96
    }

    /*
     * 第一次进入，或者模式切换，直接同步。
     * 避免上一个模式的滤波值污染当前模式。
     */
    if ((!optical_display_adc_init) ||
        (optical_display_mode_backup !=
         iot_app_data_optical_current_mode))
    {
        optical_display_adc_init = 1U;
        optical_display_mode_backup =
            iot_app_data_optical_current_mode;

        optical_display_delta_adc = new_adc;

        return optical_display_delta_adc;
    }

    /*
     * 端点直接跟随，保证显示范围仍然能到 min/max。
     *
     * 注意：
     * MEGA 的 table->adc_max 必须已经改成 14 位值：
     * 原 300 -> 1200。
     */
    if ((new_adc == 0U) ||
        (new_adc >= table->adc_max))
    {
        optical_display_delta_adc = new_adc;

        return optical_display_delta_adc;
    }

    diff =
        (int32_t)new_adc -
        (int32_t)optical_display_delta_adc;

    abs_diff =
        optical_abs_diff_u32(
            new_adc,
            optical_display_delta_adc);

    /*
     * 小抖动直接吃掉。
     */
    if (abs_diff <= deadband)
    {
        return optical_display_delta_adc;
    }

    /*
     * 大变化快速跟随，小变化慢速跟随。
     */
    if (abs_diff >= fast_band)
    {
        step = (abs_diff + 1U) >> 1;
    }
    else
    {
        abs_diff -= deadband;

        step =
            (abs_diff +
             OPTICAL_DISPLAY_ADC_SLOW_DIV -
             1U) /
            OPTICAL_DISPLAY_ADC_SLOW_DIV;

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

//== 快速光强和输出光强获取
static void optical_update_lux_from_delta_adc(uint32_t delta_adc)
{
    uint32_t display_adc;
    uint16_t fast_lux;
    uint16_t display_lux;

    /*
     * 快速光强：用于输出判断。
     */
    fast_lux = optical_delta_adc_to_lux_raw(delta_adc);                     //== 映射光强到对应范围
    iot_app_optical_trigger_lux = optical_lux_limit_and_offset(fast_lux);   //== 限制光强最大值与零点偏移

    /*
     * 慢速光强：用于数码管显示。
     */
    //display_adc = optical_display_adc_smooth(delta_adc);                    //== 多一步平滑抖动
//    display_adc = delta_adc;
//    display_lux = optical_delta_adc_to_lux_raw(display_adc);
//    iot_app_data_optical_current_lux = optical_lux_limit_and_offset(display_lux);

    /*
     * 显示支路：
     *
     * 先做原有 ADC 平滑，
     * 再丢弃 MEGA 14 位新增的低 2 位，
     * 最后才映射到 lux。
     */
    display_adc = optical_display_adc_smooth(delta_adc);
//    display_adc = delta_adc;

    display_adc = optical_display_adc_quantize(display_adc);

    display_lux = optical_delta_adc_to_lux_raw(display_adc);

    iot_app_data_optical_current_lux = optical_lux_limit_and_offset(display_lux);
}

//== io输出控制（原版）
/*
 * 当前检测逻辑状态：
 *
 * 0：当前不满足输出条件
 * 1：当前满足输出条件
 *
 * 注意：
 * 该变量保存的是“检测逻辑结果”，不是 NPN 引脚电平。
 * 常开/常闭切换时，使用它重新映射实际输出即可，
 * 不需要等待下一次光强跨阈值。
 */
static uint8_t optical_output_logical_state = 0U;

//== io输出控制
static void optical_output_set(uint8_t output_on)
{
    /*
     * 无论本次是正常阈值切换、上电首次同步，
     * 还是常开常闭切换后的强制刷新，
     * 都记录当前逻辑状态。
     */
    optical_output_logical_state = output_on ? 1U : 0U;

    if (output_on)
    {
        if (!iot_app_data_output_mode)
        {
            HAL_NPN_OUT_ON();
            HAL_NIXIETUBE_DISPLAY_SET_RED_LED(1);
        }
        else
        {
            HAL_NPN_OUT_OFF();
            HAL_NIXIETUBE_DISPLAY_SET_RED_LED(0);
        }
    }
    else
    {
        if (!iot_app_data_output_mode)
        {
            HAL_NPN_OUT_OFF();
            HAL_NIXIETUBE_DISPLAY_SET_RED_LED(0);
        }
        else
        {
            HAL_NPN_OUT_ON();
            HAL_NIXIETUBE_DISPLAY_SET_RED_LED(1);
        }
    }
}

/***********************************************************************************************************************
 * @brief  常开常闭模式切换后，立即按当前检测逻辑状态刷新物理输出
 * @note   不重新做阈值判断，不影响滞回、计数和消抖状态。
 ***********************************************************************************************************************/
void iot_app_optical_output_mode_apply_now(void)
{
    /*
     * 动画未完成时，原程序本来就禁止输出，
     * 此时不允许菜单切换提前驱动输出。
     */
    if (!iot_app_data_animation)
    {
        return;
    }

    /*
     * 使用已经确认过的逻辑状态，
     * 根据新的 iot_app_data_output_mode 重映射 NPN 输出和红灯。
     */
    optical_output_set(optical_output_logical_state);
}

//== 阈值判断（原版）
static void optical_output_control_update(void)
{
    uint16_t judge_lux;
    uint16_t hys;
    uint16_t threshold;
    uint16_t low;
    uint16_t high;

    static uint8_t threshold_on_count = 0;
    static uint8_t threshold_off_count = 0;
    static bool threshold_last_flag = false;
    static uint8_t first_check_flag = 1;

    if (!iot_app_data_animation)    //== 动画完成标志初始化完成，动画未完成不允许输出
    {
        threshold_on_count = 0;
        threshold_off_count = 0;
        return;
    }

    judge_lux = iot_app_optical_trigger_lux;
    hys = optical_get_output_hys_lux();

    //== 第一次进入时，同步当前状态，避免刚上电误计数。
    if (first_check_flag)
    {
        first_check_flag = 0;

        if (iot_app_display_stg_fun_dtec_flag)
        {
            low = iot_app_display_area_detection_low_value;
            high = iot_app_display_area_detection_high_value;

            if ((judge_lux > low) && (judge_lux < high))
            {
                threshold_last_flag = true;
            }
            else
            {
                threshold_last_flag = false;
            }
        }
        else
        {
            threshold = iot_app_data_optical_lux_threshold_value;

            if (judge_lux > threshold)
            {
                threshold_last_flag = true;
            }
            else
            {
                threshold_last_flag = false;
            }
        }
        
        /*
         * 上电首次获得有效判断后：
         * 软件状态和真实输出必须同步。
         */
        optical_output_set(threshold_last_flag ? 1U : 0U);

        threshold_on_count  = 0U;
        threshold_off_count = 0U;

        return;
    }

    if (iot_app_display_stg_fun_dtec_flag)
    {
        /*
         * 区间检测模式：
         * OFF -> ON：必须进入 low+hys 到 high-hys 之间
         * ON -> OFF：必须低于 low-hys 或高于 high+hys
         */
        low = iot_app_display_area_detection_low_value;
        high = iot_app_display_area_detection_high_value;

        if (!threshold_last_flag)
        {
            uint16_t on_low;
            uint16_t on_high;

            on_low = low + hys;

            if (high > hys)
            {
                on_high = high - hys;
            }
            else
            {
                on_high = high;
            }

            if ((judge_lux > on_low) && (judge_lux < on_high))
            {
                threshold_off_count = 0;

                if (threshold_on_count < 255)
                {
                    threshold_on_count++;
                }

                if (threshold_on_count >= OPTICAL_OUTPUT_ON_COUNT)
                {
                    if (iot_app_data_stg_disp_acct_flag)
                    {
                        if (!(++iot_app_data_optical_stg_disp_acct_count % 10000))
                        {
                            iot_app_data_optical_stg_disp_acct_count = 1;
                        }
                    }

                    optical_output_set(1);
                    threshold_last_flag = true;
                    threshold_on_count = 0;
                }
            }
            else
            {
                threshold_on_count = 0;
            }
        }
        else
        {
            uint8_t out_of_area = 0;

            if (judge_lux + hys < low)
            {
                out_of_area = 1;
            }

            if (judge_lux > high + hys)
            {
                out_of_area = 1;
            }

            if (out_of_area)
            {
                threshold_on_count = 0;

                if (threshold_off_count < 255)
                {
                    threshold_off_count++;
                }

                if (threshold_off_count >= OPTICAL_OUTPUT_OFF_COUNT)
                {
                    optical_output_set(0);
                    threshold_last_flag = false;
                    threshold_off_count = 0;
                }
            }
            else
            {
                threshold_off_count = 0;
            }
        }
    }
    else
    {
        /*
         * 单阈值模式：
         * OFF -> ON：大于 threshold+hys
         * ON -> OFF：小于 threshold-hys
         */
        threshold = iot_app_data_optical_lux_threshold_value;

        if (!threshold_last_flag)
        {
            if (judge_lux > threshold + hys)
            {
                threshold_off_count = 0;

                if (threshold_on_count < 255)
                {
                    threshold_on_count++;
                }

                if (threshold_on_count >= OPTICAL_OUTPUT_ON_COUNT)
                {
                    if (iot_app_data_stg_disp_acct_flag)
                    {
                        if (!(++iot_app_data_optical_stg_disp_acct_count % 10000))
                        {
                            iot_app_data_optical_stg_disp_acct_count = 1;
                        }
                    }

                    optical_output_set(1);
                    threshold_last_flag = true;
                    threshold_on_count = 0;
                }
            }
            else
            {
                threshold_on_count = 0;
            }
        }
        else
        {
            if (judge_lux + hys < threshold)
            {
                threshold_on_count = 0;

                if (threshold_off_count < 255)
                {
                    threshold_off_count++;
                }

                if (threshold_off_count >= OPTICAL_OUTPUT_OFF_COUNT)
                {
                    optical_output_set(0);
                    threshold_last_flag = false;
                    threshold_off_count = 0;
                }
            }
            else
            {
                threshold_off_count = 0;
            }
        }
    }
}



/*************************************************-*************************************************
*                                             FUNCTIONS
**************************************************-*****************^******************************/
 
/*************************************************-*************************************************
*                                             FUNCTIONS
**************************************************-*****************^******************************/
#ifdef APM32F051
//void TMR1_CC_IRQHandler(void)
//{
//    uint8_t channel_1_flag = 0;
//    
//    //-- channel 1设置的时间为channel 3前面一点，就是LED发光后的一定的时间去读取ADC的值，仅作为触发ADC，没实际控制IO
//    if ((TMR1->STS & TMR_INT_FLAG_CH4) != 0)
//    {
//        TMR1->STS = ~TMR_INT_FLAG_CH4;
//        channel_1_flag = 1;
//        
//        //memset((uint8_t*)&iot_app_optical_adc_data, 0xff, sizeof(iot_app_optical_adc_data));
//        //IOT_APP_OPTICAL_TEST_IO_OFF();
//        //IOT_APP_OPTICAL_ADC_START();

//        #ifdef IOT_APP_TIMER3_INTERRUPT_CHANNEL_COUNT
//        iot_app_timer3_interrupt_channel_1_count++;
//        #endif
//    }

//    if ((TMR1->STS & TMR_INT_FLAG_UPDATE) != 0)
//    {
//        //-- channel 2和channel 3比较点输出高，周期点输出低，也就是一个周期里面前半段为低电平
//        
//        TMR1->STS = ~TMR_INT_FLAG_UPDATE;
//        
//        #ifdef IOT_APP_TIMER3_INTERRUPT_CHANNEL_COUNT
//        iot_app_timer3_interrupt_update_count++;
//        #endif
//        
//        iot_app_optical_timer3_period_count++;
//        if (iot_app_optical_timer3_period_count == IOT_APP_OPTICAL_SHORT_PERIOD_START_COUNT)
//        {
//            //-- 这个判断必须要最先
//            if (iot_app_optical_adc_data_index == 4 &&
//                iot_app_optical_adc_interrupt_count == 4 &&
//                iot_app_optical_adc_read_vdd_count == 1/* &&
//                iot_app_timer3_interrupt_channel_1_count == 3 &&
//                iot_app_timer3_interrupt_channel_2_count == 3 &&
//                iot_app_timer3_interrupt_channel_3_count == 3 &&
//                iot_app_timer3_interrupt_channel_4_count == 3*/)
//            {
//                uint32_t current_data = iot_app_data_optical_current_adc_value;

//                {
//                    //-- 找一个合适的当前值
//                    
//                    #if 1
//                    current_data = IOT_APP_DATA_MIDDLE(iot_app_optical_adc_data[0]&0xffff, iot_app_optical_adc_data[1]&0xffff, iot_app_optical_adc_data[2]&0xffff);
//                    #endif

//                    #if 0
//                    current_data = (iot_app_optical_adc_data[0]&0xffff) + (iot_app_optical_adc_data[1]&0xffff) + (iot_app_optical_adc_data[2]&0xffff);
//                    current_data /= 3;
//                    #endif

//                    #if 0
//                    delta_temp[0] = (iot_app_optical_adc_data[0]&0xffff) - iot_app_data_optical_current_adc_value;
//                    delta_temp[1] = (iot_app_optical_adc_data[1]&0xffff) - iot_app_data_optical_current_adc_value;
//                    delta_temp[2] = (iot_app_optical_adc_data[2]&0xffff) - iot_app_data_optical_current_adc_value;
//                    delta_min = IOT_APP_DATA_MIN(delta_temp[0], delta_temp[1], delta_temp[2]);

//                    iot_app_optical_adc_delta_min_data[iot_app_optical_adc_delta_min_data_index++] = delta_min;
//                    iot_app_optical_adc_delta_min_data_index %= IOT_APP_OPTICAL_ADC_DELTA_MIN_DATA_BUF_SIZE;

//                    delta_data += delta_min;
//                    delta_data -= iot_app_optical_adc_delta_min_data[(iot_app_optical_adc_delta_min_data_index+1)%IOT_APP_OPTICAL_ADC_DELTA_MIN_DATA_BUF_SIZE];

//                    delta_data /= IOT_APP_OPTICAL_ADC_DELTA_MIN_DATA_BUF_SIZE;
//                    
//                    current_data = iot_app_data_optical_current_adc_value + delta_data;
//                    #endif

//                    #if 0
//                    delta_temp[0] = 4095 - (iot_app_optical_adc_data[0]&0xffff);
//                    delta_temp[1] = 4095 - (iot_app_optical_adc_data[1]&0xffff);
//                    delta_temp[2] = 4095 - (iot_app_optical_adc_data[2]&0xffff);
//                    delta_min = IOT_APP_DATA_MIN(delta_temp[0], delta_temp[1], delta_temp[2]);

//                    iot_app_optical_adc_delta_min_data[iot_app_optical_adc_delta_min_data_index++] = delta_min;
//                    iot_app_optical_adc_delta_min_data_index %= IOT_APP_OPTICAL_ADC_DELTA_MIN_DATA_BUF_SIZE;

//                    if (delta_min > 50)
//                    {
//                        delta_positive_threshold_count++;
//                        delta_negative_threshold_count = 0;
//                    }
//                    else if (delta_min < 50)
//                    {
//                        delta_negative_threshold_count++;
//                        delta_positive_threshold_count = 0;
//                    }
//                    else
//                    {
//                        delta_positive_threshold_count = 0;
//                        delta_negative_threshold_count = 0;
//                    }

//                    if (delta_positive_threshold_count > 3 || delta_negative_threshold_count > 3)
//                    {
//                        current_data += delta_min;
//                    }
//                    #endif
//                }

//                {
//                    //-- 滤波过滤
//                    #if 0
//                    //iot_app_data_optical_current_adc_value = current_data;
//                    iot_app_data_optical_current_adc_value += current_data;
//                    //iot_app_data_optical_current_adc_value += iot_app_optical_adc_data[1]&0xffff;
//                    iot_app_data_optical_current_adc_value >>= 1;
//                    #else
//                    uint32_t output = (IOT_APP_OPTICAL_FIRST_ORDER_FILTER_ALPHA * current_data + (10 - IOT_APP_OPTICAL_FIRST_ORDER_FILTER_ALPHA) * iot_app_data_optical_current_adc_value)/10;
//                    iot_app_data_optical_current_adc_value = output;
//                    #endif

//                    iot_app_data_vdd_adc_value += iot_app_optical_adc_data[3]&0xffff;
//                    iot_app_data_vdd_adc_value >>= 1;
//                }

//                {
//                    //-- 数据转换
//                    if (iot_app_data_vdd_adc_value >= iot_app_data_optical_current_adc_value)
//                    {
//                        iot_app_data_optical_delta_adc_value = iot_app_data_vdd_adc_value - iot_app_data_optical_current_adc_value;

//                        iot_app_data_optical_delta_voltage_mv = iot_app_data_optical_delta_adc_value;
//                        iot_app_data_optical_delta_voltage_mv *= 3300;
//                        iot_app_data_optical_delta_voltage_mv /= 4095;
//                        
//                        if (iot_app_data_optical_delta_adc_value > iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].adc_max)
//                        {
//                            iot_app_data_optical_current_lux = iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].lux_max;
//                        }
//                        else if (iot_app_data_optical_delta_adc_value < iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].adc_min)
//                        {
//                            iot_app_data_optical_current_lux = iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].lux_min;
//                        }
//                        else
//                        {
//                            //-- lux / (lux_max - lux_min) = adc_delta / (adc_max - adc_min)
//                            //-- lux = adc_delta * (lux_max - lux_min) / (adc_max - adc_min)
//                            iot_app_data_optical_current_lux = iot_app_data_optical_delta_adc_value;
//                            iot_app_data_optical_current_lux *= (iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].lux_max - iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].lux_min);
//                            iot_app_data_optical_current_lux /= (iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].adc_max - iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].adc_min);
//                            if (iot_app_data_optical_current_lux > iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].lux_max)
//                            {
//                                iot_app_data_optical_current_lux = iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].lux_max;
//                            }
//                            else if (iot_app_data_optical_current_lux < iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].lux_min)
//                            {
//                                iot_app_data_optical_current_lux = iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].lux_min;
//                            }
//                        }
//                    }
//                }

//                {
//                    //-- 逻辑判断，刷新显示
//                    const uint8_t  threshold_count = 20;
//                    static uint8_t threshold_on_count = 0;
//                    static uint8_t threshold_off_count = 0;

//                    //记录上次阈值变化的状态
//                    static bool threshold_last_flag = false;
//    
//                    if (iot_app_data_optical_current_lux > iot_app_data_optical_lux_threshold_value)
//                    {
//                        threshold_off_count = 0;
//                        if (threshold_on_count < 255)
//                        {
//                            threshold_on_count++;
//                        }
//                        
//                        if (threshold_on_count > threshold_count)
//                        {

//                            //当上次阈值变化的状态为false，说明上一件物品已完全通过
//                            if (!threshold_last_flag && iot_app_data_stg_disp_acct_flag)
//                            {
//                                //保持计数范围为(0,9999]
//                                if (!(++iot_app_data_optical_stg_disp_acct_count % 10000))
//                                {
//                                    iot_app_data_optical_stg_disp_acct_count = 1;
//                                }
//                            }

//                            if (!iot_app_data_output_mode)
//                            {
//                                HAL_NPN_OUT_ON();
//                                HAL_NIXIETUBE_DISPLAY_SET_RED_LED(1);
//                            }
//                            else    
//                            {
//                                HAL_NPN_OUT_OFF();
//                                HAL_NIXIETUBE_DISPLAY_SET_RED_LED(0);
//                            }

//                            //true-计数未结束
//                            threshold_last_flag = true;

//                        }
//                    }
//                    else
//                    {
//                        threshold_on_count = 0;
//                        if (threshold_off_count < 255)
//                        {
//                            threshold_off_count++;
//                        }

//                        if (threshold_off_count > threshold_count)
//                        {
//                            if (!iot_app_data_output_mode)
//                            {
//                                HAL_NPN_OUT_OFF();
//                                HAL_NIXIETUBE_DISPLAY_SET_RED_LED(0);
//                            }
//                            else    
//                            {
//                                HAL_NPN_OUT_ON();
//                                HAL_NIXIETUBE_DISPLAY_SET_RED_LED(1);
//                            }

//                            //false-计数已结束
//                            threshold_last_flag = false;

//                        }
//                    }
//                }

//                //iot_app_optical_adc_data[0] = 0;
//                //iot_app_optical_adc_data[1] = 0;
//                //iot_app_optical_adc_data[2] = 0;
//                //iot_app_optical_adc_data[3] = 0;
//            }
//            else
//            {
//                //-- data error, output test
//                //if (IOT_APP_OPTICAL_TEST_IO_OUTPUT_STATE())
//                //{
//                //    IOT_APP_OPTICAL_TEST_IO_OFF();
//                //}
//                //else
//                //{
//                //    IOT_APP_OPTICAL_TEST_IO_ON();
//                //}
//            }

//            TMR3->AUTORLD = iot_app_optical_timer3_period_short;
//            iot_app_optical_timer3_period_count = 0;
//            
//            iot_app_optical_adc_data_index = 0;
//            iot_app_optical_adc_read_vdd_count = 0;
//            iot_app_optical_adc_interrupt_count = 0;

//            if (!channel_1_flag)
//            {
//                iot_app_optical_adc_read_count = 0;
//            }

//            #ifdef IOT_APP_TIMER3_INTERRUPT_CHANNEL_COUNT
//            iot_app_timer3_interrupt_channel_1_count = 0;
//            iot_app_timer3_interrupt_channel_2_count = 0;
//            iot_app_timer3_interrupt_channel_3_count = 0;
//            iot_app_timer3_interrupt_channel_4_count = 0;
//            iot_app_timer3_interrupt_update_count = 0;
//            #endif
//        }
//        
//        else if (iot_app_optical_timer3_period_count == IOT_APP_OPTICAL_LONG_PERIOD_START_COUNT)
//        {
//            TMR3->AUTORLD = iot_app_optical_timer3_period_long;
//        }
//    }

//    if (channel_1_flag)
//    {
//        //if (iot_app_optical_timer3_period_count == (IOT_APP_OPTICAL_SHORT_PERIOD_START_COUNT-1))
//        {
//            iot_app_optical_adc_read_count = iot_app_optical_timer3_period_count;
//        }
//        //else
//        //{
//        //    iot_app_optical_adc_read_count++;
//        //}
//    }

//    //-- PA7 channel 1 for switch ADC to connect VDD, compare to output HI
//    if ((TMR1->STS & TMR_INT_FLAG_CH1) != 0)
//    {
//        TMR1->STS = ~TMR_INT_FLAG_CH1;
//        #ifdef IOT_APP_TIMER3_INTERRUPT_CHANNEL_COUNT
//        iot_app_timer3_interrupt_channel_2_count++;
//        #endif
//    }

//    //-- PB0 channel 2 for open LED transmit, compare to output HI
//    if ((TMR1->STS & TMR_INT_FLAG_CH2) != 0)
//    {
//        TMR1->STS = ~TMR_INT_FLAG_CH2;
//        #ifdef IOT_APP_TIMER3_INTERRUPT_CHANNEL_COUNT
//        iot_app_timer3_interrupt_channel_3_count++;
//        #endif
//    }

//    //-- channel 4设置的时间为channel 3后面一点，就是当PA7控制ADC连接到VDD后一定的时间去读取VDD的ADC的值，仅作为触发ADC，没实际控制IO
//    if ((TMR1->STS & TMR_INT_FLAG_CH3) != 0)
//    {
//        TMR1->STS = ~TMR_INT_FLAG_CH3;
//        
//        #ifdef IOT_APP_TIMER3_INTERRUPT_CHANNEL_COUNT
//        iot_app_timer3_interrupt_channel_4_count++;
//        #endif

//        //IOT_APP_OPTICAL_TEST_IO_ON();
//        //IOT_APP_OPTICAL_ADC_STOP();

//        if (iot_app_optical_timer3_period_count == IOT_APP_OPTICAL_LONG_PERIOD_START_COUNT)
//        {
//            iot_app_optical_adc_read_vdd_count++;
//            iot_app_optical_adc_read_count++;
//            //IOT_APP_OPTICAL_TEST_IO_ON();
//            //IOT_APP_OPTICAL_ADC_START();
//        }
//    }
//}


//void TMR1_BRK_UP_TRG_COM_IRQHandler(void)
//{
//    
//}
#endif

IOT_APP_OPTICAL_DMA_INTERRUPT_FUNC()
{
    //IOT_APP_OPTICAL_TEST_IO_OFF();
    if (IOT_APP_OPTICAL_DMA_INTERRUPT_FLAG_ACTIVE())
    {
        IOT_APP_OPTICAL_DMA_INTERRUPT_FLAG_CLEAR();
    }
}


IOT_APP_OPTICAL_ADC_INTERRUPT_FUNC()
{
//    HAL_NPN_OUT_ON(); 
    iot_app_optical_adc_interrupt_count++;
    
       if (IOT_APP_OPTICAL_ADC_INTERRUPT_ACTIVE())
    {
        IOT_APP_OPTICAL_ADC_INTERRUPT_FLAG_CLEAR();

        iot_app_optical_adc_data[iot_app_optical_adc_data_index] = IOT_APP_OPTICAL_ADC_VALUE();
        iot_app_optical_adc_data_index++;
        if (iot_app_optical_adc_data_index >= IOT_APP_OPTICAL_ADC_DATA_BUF_SIZE)
        {
            iot_app_optical_adc_data_index = 0;
        }

       if(iot_app_data_optical_current_mode == IOT_APP_OPTICAL_MODE_MEGA)
       {
            /*
             * 1. 找一个合适的当前 ADC 值
             */
            
           /*
             * MEGA 模式：
             * 连续累计 16 次原始 12 位 ADC，
             * 累加后除 4，得到等效 14 位 current_data。
             */
            uint16_t adc_sample;
            static uint32_t current_data;
            static uint32_t output;

            /*
             * 本次 ADC 完成结果只读取一次。
             */
            adc_sample = IOT_APP_OPTICAL_ADC_VALUE();

            /*
             * 保存原始 12 位 ADC，便于后续串口观察 16 个样本。
             */
            iot_app_optical_mega_adc_data[
                iot_app_optical_mega_adc_data_index] =
                adc_sample;

            /*
             * 同时累计，避免满 16 次后再循环求和。
             */
            iot_app_optical_mega_adc_sum += adc_sample;

            iot_app_optical_mega_adc_data_index++;

            /*
             * 未满 16 次：
             * 不更新 current_data。
             *
             * 注意不能在这里 return，
             * 否则会跳过 ADC 中断末尾的标志清除。
             */
            if (iot_app_optical_mega_adc_data_index >=
                IOT_APP_OPTICAL_MEGA_ADC14_SAMPLE_COUNT)
            {
                /*
                 * 16 次 12 位 ADC 累加后除 4：
                 *
                 * 4095 * 16 / 4 = 16380
                 *
                 * +2 用于四舍五入。
                 */
                current_data =
                    (iot_app_optical_mega_adc_sum + 2U) >> 2;

                /*
                 * 下一组重新开始。
                 */
                iot_app_optical_mega_adc_data_index = 0U;
                iot_app_optical_mega_adc_sum = 0U;

               /*
                 * 当前 current_data 已是：
                 *
                 * 16 个 12 位 ADC 累加后 /4
                 *
                 * 范围：
                 * 0 ~ 16380
                 */
                if (!iot_app_optical_mega_adc14_filter_init)
                {
                    /*
                     * 第一个完整 14 位采样组直接同步。
                     *
                     * 避免当前 ADC 仍残留旧 12 位值，
                     * 导致第一次一阶滤波混入不同量纲数据。
                     */
                    iot_app_optical_mega_adc14_filter_init = 1U;

                    iot_app_data_optical_current_adc_value = current_data;

                    /*
                     * 旧滑动平均缓存可能是 12 位数据，
                     * 第一次 14 位组后重新初始化。
                     */
                    buffer_init = 0U;
                    buffer_sum = 0U;
                    buffer_index = 0U;
                    memset(buffer, 0, sizeof(buffer));

                    /*
                     * 显示 ADC 缓存也切换为 14 位量纲。
                     */
                    optical_display_adc_init = 0U;
                }
                else
                {
                    /*
                     * 1. 一阶滤波
                     *
                     * current_data 和 current_adc_value 都已是 14 位量纲。
                     */
                    output = (IOT_APP_OPTICAL_FIRST_ORDER_FILTER_ALPHA * current_data +(10U - IOT_APP_OPTICAL_FIRST_ORDER_FILTER_ALPHA) *iot_app_data_optical_current_adc_value) /10U;

                    /*
                     * 2. 5 点滑动平均
                     */
                    output = adc_filter(output);

//                      output = current_data;
                    /*
                     * 原来的 ±2 ADC 是 12 位量纲。
                     * MEGA 改到 14 位后，保持相同物理死区：
                     *
                     * ±2 * 4 = ±8
                     */
                    if (abs((int32_t)output -
                            (int32_t)iot_app_data_optical_current_adc_value) <= 8)
                    {
                        output = iot_app_data_optical_current_adc_value;
                    }

                    iot_app_data_optical_current_adc_value = output;
                }

                /*
                 * VDD 当前仍是原来的 12 位读数。
                 *
                 * 左移 2 位只是把它换算到 14 位量纲，
                 * 不是对 VDD 本身做真正的 14 位过采样。
                 */
                uint32_t vdd_adc_14bit;
                uint32_t delta_adc_14bit;
                uint16_t current_noise_value;

                vdd_adc_14bit =
                    ((uint32_t)iot_app_data_vdd_adc_value <<
                     2U);

                if (vdd_adc_14bit > IOT_APP_OPTICAL_ADC14_FULL_SCALE)
                {
                    vdd_adc_14bit =
                        IOT_APP_OPTICAL_ADC14_FULL_SCALE;
                }

                /*
                 * VDD - 光强 ADC。
                 *
                 * 两边现在都是 14 位量纲。
                 */
                if (vdd_adc_14bit >=
                    iot_app_data_optical_current_adc_value)
                {
                    delta_adc_14bit =
                        vdd_adc_14bit -
                        iot_app_data_optical_current_adc_value;
                }
                else
                {
                    delta_adc_14bit = 0U;
                }

                /*
                 * MEGA 噪声值已经在宏中乘过 4：
                 *
                 * 原来 15
                 * 现在 60
                 */
                current_noise_value =
                    iot_app_optical_adc_to_lux_table[
                        IOT_APP_OPTICAL_MODE_MEGA].noise_value;

                if (delta_adc_14bit >= current_noise_value)
                {
                    delta_adc_14bit -= current_noise_value;
                }
                else
                {
                    delta_adc_14bit = 0U;
                }

                /*
                 * 保存 14 位 delta ADC。
                 *
                 * 0 ~ 16380，uint16_t 足够保存。
                 */
                iot_app_data_optical_delta_adc_value =
                    (uint16_t)delta_adc_14bit;

                /*
                 * 14 位 ADC 差值换算电压：
                 *
                 * 原来除以 4095；
                 * 现在除以 16380。
                 */
                iot_app_data_optical_delta_voltage_mv =
                    (uint16_t)(
                        (delta_adc_14bit * 3300UL +
                         (IOT_APP_OPTICAL_ADC14_FULL_SCALE / 2UL)) /
                        IOT_APP_OPTICAL_ADC14_FULL_SCALE);

                /*
                 * 输入 14 位 delta ADC。
                 *
                 * MEGA 映射函数和 MEGA adc_max/adc_min
                 * 已经同步改为 14 位量纲。
                 */
                optical_update_lux_from_delta_adc(delta_adc_14bit);

                /*
                 * 输出仍然使用 lux。
                 *
                 * lux 量纲没有改，所以这部分本身不用改。
                 */
                optical_output_control_update();
            }
        }
        else
        {
            if(iot_app_optical_timer3_period_count >= 2)
            {
                iot_app_optical_adc_data_index = 0;
                iot_app_optical_adc_read_vdd_count = 0;
                iot_app_optical_adc_interrupt_count = 0;

                  /*
                 * 1. 找一个合适的当前 ADC 值
                 */
                uint32_t current_data = (iot_app_optical_adc_data[0]+iot_app_optical_adc_data[1]+iot_app_optical_adc_data[2])/3;
                uint32_t output;


                /*
                 * 2. 一阶滤波
                 */
                 //== 一阶平均
                output =  current_data;

                output = (IOT_APP_OPTICAL_FIRST_ORDER_FILTER_ALPHA * current_data + (10 - IOT_APP_OPTICAL_FIRST_ORDER_FILTER_ALPHA) * iot_app_data_optical_current_adc_value)/10;

                //== 滑动平均
                output = adc_filter(output);

                 //== 噪声死区
                if (abs((int32_t)output - (int32_t)iot_app_data_optical_current_adc_value) <= 2)
                {
                    output = iot_app_data_optical_current_adc_value;
                }

                iot_app_data_optical_current_adc_value = output;


                /*
                 * 3. 数据转换：ADC 差值 -> 光强 lux
                 */
                if (iot_app_data_vdd_adc_value >= iot_app_data_optical_current_adc_value)
                {
                    uint16_t current_noise_value;

                    iot_app_data_optical_delta_adc_value = iot_app_data_vdd_adc_value - iot_app_data_optical_current_adc_value;

                    current_noise_value = iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].noise_value;

                    if (iot_app_data_optical_delta_adc_value >= current_noise_value)
                    {
                        iot_app_data_optical_delta_adc_value -= current_noise_value;
                    }
                    else
                    {
                        iot_app_data_optical_delta_adc_value = 0;
                    }

                    iot_app_data_optical_delta_voltage_mv = iot_app_data_optical_delta_adc_value;
                    iot_app_data_optical_delta_voltage_mv *= 3300;
                    iot_app_data_optical_delta_voltage_mv /= 4095;

                    optical_update_lux_from_delta_adc(iot_app_data_optical_delta_adc_value);
                }

                /*
                 * 4. 阈值判断 + 输出控制
                 *
                 * 注意：
                 * 输出判断使用 iot_app_optical_trigger_lux 快速值；
                 * 数码管显示仍然使用 iot_app_data_optical_current_lux 慢速值。
                 */
                optical_output_control_update();
            }
        }
   }

    
    
//    HAL_NPN_OUT_OFF();

    IOT_APP_OPTICAL_ADC_INTERRUPT_FLAG_CLEAR_ALL();
}

IOT_APP_OPTICAL_ATT_PWM_INTERRUPT_FUNC()
{
    if (IOT_APP_OPTICAL_TIMER_ATT_PWM_CHANNEL_1_INTERRUPT())
    {
        IOT_APP_OPTICAL_TIMER_ATT_PWM_CHANNEL_1_INTERRUPT_CLEAR();

        #ifdef APM32F051
        IOT_APP_OPTICAL_ATT_HI();
        #endif
    }

    if (IOT_APP_OPTICAL_TIMER_ATT_PWM_UPDATE_INTERRUPT())
    {
        IOT_APP_OPTICAL_TIMER_ATT_PWM_UPDATE_INTERRUPT_CLEAR();

        #ifdef APM32F051
        IOT_APP_OPTICAL_ATT_LOW();
        #endif
    }
}


IOT_APP_OPTICAL_ATT_PERIOD_INTERRUPT_FUNC()
{
    if (IOT_APP_OPTICAL_TIMER_ATT_PERIOD_UPDATE_INTERRUPT())
    {
        //-- channel 2和channel 3比较点输出高，周期点输出低，也就是一个周期里面前半段为低电平
        
        IOT_APP_OPTICAL_TIMER_ATT_PERIOD_UPDATE_INTERRUPT_CLEAR();
        
        iot_app_optical_timer3_period_count++;
        if (iot_app_optical_timer3_period_count == IOT_APP_OPTICAL_SHORT_PERIOD_START_COUNT)
        {
            /*
             * 这是时序状态机的一部分，不能搬出去。
             */
            IOT_APP_OPTICAL_TIMER_ATT_PERIOD_RELOAD(iot_app_optical_timer3_period_short);

            iot_app_optical_timer3_period_count = 0;    
        }
        else if (iot_app_optical_timer3_period_count == IOT_APP_OPTICAL_LONG_PERIOD_START_COUNT)
        {
            IOT_APP_OPTICAL_TIMER_ATT_PERIOD_RELOAD(iot_app_optical_timer3_period_long);
        }
    }
}

//== 定时器初始化
void iot_app_optical_timer_init_att_period(void)
{
    //-- 此定时器控制att的周期，也就是输出到发射头的周期，芯片经过PWM输出再经过RC过滤成一个电平值后
    //-- 会被这个定时器周期性开启，开启的信号加到发射电路上。

    #ifdef APM32F051
    {
        GPIO_Config_T  GPIO_ConfigStruct;
        TMR_TimeBase_T TMR_TimeBaseStruct;
        TMR_OCConfig_T OCcongigStruct;
        
        /* Enable Clock */
        RCM_EnableAHBPeriphClock(RCM_AHB_PERIPH_GPIOA);
        RCM_EnableAHBPeriphClock(RCM_AHB_PERIPH_GPIOB);
        RCM_EnableAPB2PeriphClock(RCM_APB2_PERIPH_SYSCFG);
        RCM_EnableAPB1PeriphClock(RCM_APB1_PERIPH_TMR3);

        /* Config PA7 for timer3 channel2 output PWM for connect adc to VDD*/
        GPIO_ConfigStruct.mode    = GPIO_MODE_AF;
        GPIO_ConfigStruct.outtype = GPIO_OUT_TYPE_PP;
        GPIO_ConfigStruct.pin     = GPIO_PIN_7;
        GPIO_ConfigStruct.pupd    = GPIO_PUPD_NO;
        GPIO_ConfigStruct.speed   = GPIO_SPEED_50MHz;
        GPIO_Config(GPIOA, &GPIO_ConfigStruct);
        GPIO_ConfigPinAF(GPIOA, GPIO_PIN_SOURCE_7, GPIO_AF_PIN1);

        /* Config PB0 for timer3 channel3 output PWM for open LED to transmit*/
        GPIO_ConfigStruct.mode    = GPIO_MODE_AF;
        GPIO_ConfigStruct.outtype = GPIO_OUT_TYPE_PP;
        GPIO_ConfigStruct.pin     = GPIO_PIN_0;
        GPIO_ConfigStruct.pupd    = GPIO_PUPD_NO;
        GPIO_ConfigStruct.speed   = GPIO_SPEED_50MHz;
        GPIO_Config(GPIOB, &GPIO_ConfigStruct);
        GPIO_ConfigPinAF(GPIOB, GPIO_PIN_SOURCE_0, GPIO_AF_PIN1);
        

        /* config TMR3 */
        TMR_TimeBaseStruct.clockDivision = TMR_CKD_DIV1;                    /* Set clockDivision = 1 */
        TMR_TimeBaseStruct.counterMode = TMR_COUNTER_MODE_UP;               /* Up-counter */
        TMR_TimeBaseStruct.div = 0;                                         /* Set divider = 0, So TMR1 clock freq = 48MHZ, count 1 means 0.02us */
        TMR_TimeBaseStruct.period = IOT_APP_OPTICAL_ATT_PERIOD_VALUE_25US;  /* Set period 100us, 100us / (1/48) = 4800 */
        TMR_TimeBaseStruct.repetitionCounter = 0;                           /* Repetition counter = 0x0 */
        TMR_ConfigTimeBase(TMR3, &TMR_TimeBaseStruct);

        /* Configure channel1 for read signal adc value*/
        OCcongigStruct.OC_Mode =  TMR_OC_MODE_PWM1;                     /* PWM1 mode */
        OCcongigStruct.OC_OutputState = TMR_OUTPUT_STATE_ENABLE;        /* Enable CH1 ouput */
        OCcongigStruct.OC_Polarity  = TMR_OC_POLARITY_LOW;              /* CH1  polarity is low */
        OCcongigStruct.Pulse = 30;                                      /* Set compare value, 120 -> 2.5us */
        TMR_OC1Config(TMR3, &OCcongigStruct);
        TMR_OC1PreloadConfig(TMR3, TMR_OC_PRELOAD_ENABLE);

        /* Config PA7 for timer3 channel2 output PWM for connect adc to VDD*/
        OCcongigStruct.OC_Mode =  TMR_OC_MODE_PWM1;                     /* PWM1 mode */
        OCcongigStruct.OC_OutputState = TMR_OUTPUT_STATE_ENABLE;        /* Enable CH2 ouput */
        OCcongigStruct.OC_Polarity  = TMR_OC_POLARITY_LOW;              /* CH2  polarity is high */
        OCcongigStruct.Pulse = 240;                                     /* Set compare value, 240 -> 5us */
        TMR_OC2Config(TMR3, &OCcongigStruct);
        TMR_OC2PreloadConfig(TMR3, TMR_OC_PRELOAD_ENABLE);

        /* Config PB0 for timer3 channel3 output PWM for open LED to transmit*/
        OCcongigStruct.OC_Mode =  TMR_OC_MODE_PWM1;                     /* PWM1 mode */
        //OCcongigStruct.OC_Idlestate  = TMR_OCIDLESTATE_RESET;         /* Idle State is reset */
        //OCcongigStruct.OC_NIdlestate = TMR_OCNIDLESTATE_RESET;        /* NIdle State is reset */
        //OCcongigStruct.OC_OutputNState = TMR_OUTPUT_NSTATE_DISABLE;   /* Enable CH3N ouput */
        OCcongigStruct.OC_OutputState = TMR_OUTPUT_STATE_ENABLE;        /* Enable CH3 ouput */
        OCcongigStruct.OC_Polarity  = TMR_OC_POLARITY_LOW;              /* CH3  polarity is low */
        //OCcongigStruct.OC_NPolarity = TMR_OC_NPOLARITY_HIGH;          /* CH3N polarity is high */
        OCcongigStruct.Pulse = 240;                                     /* Set compare value, 240 -> 5us */
        TMR_OC3Config(TMR3, &OCcongigStruct);
        TMR_OC3PreloadConfig(TMR3, TMR_OC_PRELOAD_ENABLE);

        /* Configure channel4 for read VDD adc value*/
        //OCcongigStruct.OC_Mode =  TMR_OC_MODE_PWM1;                     /* PWM1 mode */
        //OCcongigStruct.OC_OutputState = TMR_OUTPUT_STATE_ENABLE;        /* Enable CH4 ouput */
        //OCcongigStruct.OC_Polarity  = TMR_OC_POLARITY_LOW;              /* CH4  polarity is high */
        //OCcongigStruct.Pulse = 480;                                     /* Set compare value, 480 -> 10us */
        //TMR_OC4Config(TMR3, &OCcongigStruct);
        //TMR_OC4PreloadConfig(TMR3, TMR_OC_PRELOAD_ENABLE);

        TMR_EnableMasterSlaveMode(TMR3);
        TMR_SelectOutputTrigger(TMR3, TMR_TRGOSOURCE_OC1REF);

        /* Enable PWM output */
        TMR_EnablePWMOutputs(TMR3);

        /* Timer3 Commutation Interrupt */
        TMR_ClearStatusFlag(TMR3, TMR_INT_UPDATE|TMR_INT_CH1|TMR_INT_CH2|TMR_INT_CH3|TMR_INT_CH4);   //清除产生更新事件的标志位
//        TMR_EnableInterrupt(TMR3, TMR_INT_UPDATE|TMR_INT_CH1|TMR_INT_CH2|TMR_INT_CH3|TMR_INT_CH4);   //== 不再用那么多中断，影响时序
        TMR_EnableInterrupt(TMR3, TMR_INT_UPDATE);
        NVIC_EnableIRQ(TMR3_IRQn);
        NVIC_EnableIRQRequest(TMR3_IRQn, 0);                    //-- 设置中断优先级，数字越大优先级越低
        
        /* Enable TMR3 */
        TMR_Enable(TMR3);
    }
    #endif

    #ifdef CIU32L051
    {
        std_tim_basic_init_t basic_init_struct = {0};
        std_tim_output_compare_init_t oc_config_struct = {0};

        
        std_rcc_gpio_clk_enable(RCC_PERIPH_CLK_GPIOA);
        
        std_gpio_init_t gpio_init = {0};
        
        gpio_init.pin = GPIO_PIN_6|GPIO_PIN_7;
        gpio_init.mode = GPIO_MODE_ALTERNATE;
        gpio_init.pull = GPIO_NOPULL;
        gpio_init.output_type = GPIO_OUTPUT_PUSHPULL;
        gpio_init.alternate = GPIO_AF1_TIM3;
        std_gpio_init(GPIOA, &gpio_init);
        
        /* TIM3时钟使能 */
        std_rcc_apb1_clk_enable(RCC_PERIPH_CLK_TIM3);
        
        /* 配置TIM3计数器参数 */
        basic_init_struct.prescaler = 0;
        basic_init_struct.counter_mode = TIM_COUNTER_MODE_UP;
        basic_init_struct.period = IOT_APP_OPTICAL_ATT_PERIOD_VALUE_25US;
        basic_init_struct.clock_div = TIM_CLOCK_DTS_DIV1;
        basic_init_struct.auto_reload_preload = TIM_AUTORELOAD_PRE_ENABLE;
        std_tim_init(TIM3, &basic_init_struct);
        std_tim_enable(TIM3);
        
        /* 配置通道1输出模式为PWM1模式 */
        oc_config_struct.output_compare_mode = TIM_OUTPUT_MODE_PWM1;
        oc_config_struct.output_pol = TIM_OUTPUT_POL_HIGH;
        oc_config_struct.pulse = 240;
        std_tim_output_compare_init(TIM3, &oc_config_struct, TIM_CHANNEL_1);
        std_tim_ccx_channel_enable(TIM3, TIM_CHANNEL_1);

        /* 配置通道2输出模式为PWM1模式 */
        oc_config_struct.pulse = 240;
        std_tim_output_compare_init(TIM3, &oc_config_struct, TIM_CHANNEL_2);
        std_tim_ccx_channel_enable(TIM3, TIM_CHANNEL_2);
        
        /* 配置通道3输出模式为PWM1模式 */
        oc_config_struct.pulse = 30;
        std_tim_output_compare_init(TIM3, &oc_config_struct, TIM_CHANNEL_3);
        std_tim_ccx_channel_enable(TIM3, TIM_CHANNEL_3);
        
        /* 配置通道4输出模式为PWM1模式 */
        //oc_config_struct.pulse = 480;
        //std_tim_output_compare_init(TIM3, &oc_config_struct, TIM_CHANNEL_4);
        //std_tim_ccx_channel_enable(TIM3, TIM_CHANNEL_4);

        std_tim_interrupt_enable(TIM3, TIM_INTERRUPT_UPDATE|TIM_INTERRUPT_CC1|TIM_INTERRUPT_CC2|TIM_INTERRUPT_CC3|TIM_INTERRUPT_CC4);
        
        NVIC_SetPriority(TIM3_IRQn, NVIC_PRIO_1);
        NVIC_EnableIRQ(TIM3_IRQn);

        std_tim_trigout_mode_config(TIM3, TIM_TRIG_OUT_OC3REF);
    }
    #endif
}

void iot_app_optical_timer_init_att_pwm(void)
{
    //-- 此定时器控制att的PWM信号，也就是att的强度，此信号经过rc滤波后还有放大器跟随电路，最终整形成一个电平值，
    //-- 所以此PWM不需要很精确的定时周期
    #ifdef APM32F051
    {
        //-- for att io PA5 pwm output 
        //GPIO_Config_T  GPIO_ConfigStruct;
        TMR_TimeBase_T TMR_TimeBaseStruct;
        TMR_OCConfig_T OCcongigStruct;
        
        /* Enable Clock */
        //RCM_EnableAHBPeriphClock(RCM_AHB_PERIPH_GPIOB);
        //RCM_EnableAPB2PeriphClock(RCM_APB2_PERIPH_SYSCFG);
        RCM_EnableAPB1PeriphClock(RCM_APB1_PERIPH_TMR14);

        /* Config TMR3 GPIO for output PWM */
        //GPIO_ConfigPinAF(GPIOB, GPIO_PIN_SOURCE_0, GPIO_AF_PIN0);
        //GPIO_ConfigStruct.mode    = GPIO_MODE_AF;
        //GPIO_ConfigStruct.outtype = GPIO_OUT_TYPE_PP;
        //GPIO_ConfigStruct.pin     = GPIO_PIN_0;
        //GPIO_ConfigStruct.pupd    = GPIO_PUPD_NO;
        //GPIO_ConfigStruct.speed   = GPIO_SPEED_50MHz;
        //GPIO_Config(GPIOB, &GPIO_ConfigStruct);

        /* config TMR3 */
        TMR_TimeBaseStruct.clockDivision = TMR_CKD_DIV1;                    /* Set clockDivision = 1 */
        TMR_TimeBaseStruct.counterMode = TMR_COUNTER_MODE_UP;               /* Up-counter */
        TMR_TimeBaseStruct.div = 0;                                         /* Set divider = 0, So TMR1 clock freq = 48MHZ, count 1 means 0.02us */
        TMR_TimeBaseStruct.period = IOT_APP_OPTICAL_ATT_PWM_PERIOD_VALUE;   /* Set period 100us, 100us / (1/48) = 4800 */
        TMR_TimeBaseStruct.repetitionCounter = 0;                           /* Repetition counter = 0x0 */
        TMR_ConfigTimeBase(TMR14, &TMR_TimeBaseStruct);

        /* Configure channel3 */
        OCcongigStruct.OC_Mode =  TMR_OC_MODE_PWM1;                 /* PWM1 mode */
        OCcongigStruct.OC_Idlestate  = TMR_OCIDLESTATE_RESET;       /* Idle State is reset */
        OCcongigStruct.OC_NIdlestate = TMR_OCNIDLESTATE_RESET;      /* NIdle State is reset */
        OCcongigStruct.OC_OutputNState = TMR_OUTPUT_NSTATE_DISABLE; /* Enable CH3N ouput */
        OCcongigStruct.OC_OutputState = TMR_OUTPUT_STATE_ENABLE;    /* Enable CH3 ouput */
        OCcongigStruct.OC_Polarity  = TMR_OC_POLARITY_HIGH;         /* CH3  polarity is high */
        OCcongigStruct.OC_NPolarity = TMR_OC_NPOLARITY_HIGH;        /* CH3N polarity is high */
        OCcongigStruct.Pulse = IOT_APP_OPTICAL_ATT_PWM_CC1_VALUE_MIN;/* Set compare value, 960 -> 1/5 20us */
        TMR_OC1Config(TMR14, &OCcongigStruct);
        TMR_OC1PreloadConfig(TMR14, TMR_OC_PRELOAD_ENABLE);

        /* Enable PWM output */
        TMR_EnablePWMOutputs(TMR14);

        /* Timer14 Commutation Interrupt */
        TMR_ClearStatusFlag(TMR14,TMR_INT_UPDATE|TMR_INT_CH1);   //清除产生更新事件的标志位
        TMR_EnableInterrupt(TMR14, TMR_INT_UPDATE|TMR_INT_CH1);
        NVIC_EnableIRQ(TMR14_IRQn);
        NVIC_EnableIRQRequest(TMR14_IRQn, 0);                    //-- 设置中断优先级，数字越大优先级越低
        
        /* Enable TMR14 */
        TMR_Enable(TMR14);
    }
    #endif

    #ifdef CIU32L051
    {
        std_tim_basic_init_t basic_init_struct = {0};
        std_tim_output_compare_init_t oc_config_struct = {0};

        
        std_rcc_gpio_clk_enable(RCC_PERIPH_CLK_GPIOD);
        
        std_gpio_init_t gpio_init = {0};
        
        gpio_init.pin = GPIO_PIN_0;
        gpio_init.mode = GPIO_MODE_ALTERNATE;
        gpio_init.pull = GPIO_NOPULL;
        gpio_init.output_type = GPIO_OUTPUT_PUSHPULL;
        gpio_init.alternate = GPIO_AF2_TIM5;
        std_gpio_init(GPIOD, &gpio_init);
        
        /* TIM5时钟使能 */
        std_rcc_apb1_clk_enable(RCC_PERIPH_CLK_TIM5);
        
        /* 配置TIM5计数器参数 */
        basic_init_struct.prescaler = 0;
        basic_init_struct.counter_mode = TIM_COUNTER_MODE_UP;
        basic_init_struct.period = IOT_APP_OPTICAL_ATT_PWM_PERIOD_VALUE;
        basic_init_struct.clock_div = TIM_CLOCK_DTS_DIV1;
        basic_init_struct.auto_reload_preload = TIM_AUTORELOAD_PRE_ENABLE;
        std_tim_init(TIM5, &basic_init_struct);
        std_tim_enable(TIM5);

        
        /* 配置通道1输出模式为PWM1模式 */
        oc_config_struct.output_compare_mode = TIM_OUTPUT_MODE_PWM1;
        oc_config_struct.output_pol = TIM_OUTPUT_POL_HIGH;
        oc_config_struct.pulse = IOT_APP_OPTICAL_ATT_PWM_CC1_VALUE_MIN;
        std_tim_output_compare_init(TIM5, &oc_config_struct, TIM_CHANNEL_1);
        std_tim_ccx_channel_enable(TIM5, TIM_CHANNEL_1);

        //-- TIM5的PWM模式直接驱动IO，所以不需要中断都可以
        //std_tim_interrupt_enable(TIM5, TIM_INTERRUPT_UPDATE|TIM_INTERRUPT_CC1);
        //NVIC_SetPriority(TIM5_IRQn, NVIC_PRIO_0);
        //NVIC_EnableIRQ(TIM5_IRQn);

        
        /* 配置通道2输出模式为PWM1模式 */
        //oc_config_struct.pulse = TIM_PULSE2_VALUE;
        //std_tim_output_compare_init(TIM3, &oc_config_struct, TIM_CHANNEL_2);

        /* 配置通道3输出模式为PWM1模式 */
        //oc_config_struct.pulse = TIM_PULSE3_VALUE;
        //std_tim_output_compare_init(TIM3, &oc_config_struct, TIM_CHANNEL_3);

        /* 配置通道4输出模式为PWM1模式 */
        //oc_config_struct.pulse = TIM_PULSE4_VALUE;
        //std_tim_output_compare_init(TIM3, &oc_config_struct, TIM_CHANNEL_4);
    }
    #endif
}


void iot_app_optical_set_att(uint8_t mode, int8 value) //== 设定ATT映射，PWM比较值越大光强越弱
{
    if (value >= 0)
    {
        if (mode == IOT_APP_OPTICAL_MODE_HIGH_SPEED)
        {
            //== PWM_CC = 基准比较值 - ATT × 步进值
            iot_app_optical_timer14_pwm_cc_value = IOT_APP_OPTICAL_HSP_ATT_PWM_CC1_VALUE_MAX - value * IOT_APP_OPTICAL_HSP_ATT_PWM_CC1_VALUE_STEP;
        }
        else
        {
            iot_app_optical_timer14_pwm_cc_value = IOT_APP_OPTICAL_ATT_PWM_CC1_VALUE_MAX - value * IOT_APP_OPTICAL_ATT_PWM_CC1_VALUE_STEP;
        }
    }
    else
    {
        //-- 用于自动调节时可以调更低的pwm波形，实际在各个模式里手动调节不能进这里，手动调节限制于0-100

        value = 0 - value;

        if (mode == IOT_APP_OPTICAL_MODE_HIGH_SPEED)
        {
            
            iot_app_optical_timer14_pwm_cc_value = IOT_APP_OPTICAL_HSP_ATT_PWM_CC1_VALUE_MAX;  //== ATT = 0 时的基准比较值
            iot_app_optical_timer14_pwm_cc_value += value * (IOT_APP_OPTICAL_ATT_PWM_CC_VALUE_MAX - IOT_APP_OPTICAL_HSP_ATT_PWM_CC1_VALUE_MAX)/100;
        }
        else
        {
            iot_app_optical_timer14_pwm_cc_value = IOT_APP_OPTICAL_ATT_PWM_CC1_VALUE_MAX;
            iot_app_optical_timer14_pwm_cc_value += value * (IOT_APP_OPTICAL_ATT_PWM_CC_VALUE_MAX - IOT_APP_OPTICAL_ATT_PWM_CC1_VALUE_MAX)/100;
        }
    }

    #ifdef APM32F051
    {
        TMR_SetCompare1(TMR14, iot_app_optical_timer14_pwm_cc_value);
    }
    #endif

    #ifdef CIU32L051
    {
        
    }
    #endif
}

void iot_app_optical_set_mode(uint8_t auto_next, uint8_t mode)
{
    /*
    MEGA       : 200us + 100us + 100us + 100us, pulse 5us low
    SUPER      : 100us + 50us  + 50us  + 50us,  pulse 5us low
    FINE       : 100us + 50us  + 50us  + 50us,  pulse 5us low
    HSP        : 50us  + 25us  + 25us  + 25us,  pulse 5us low
    */

    int8 current_att = iot_app_data_optical_current_att;

    if (auto_next)
    {
        mode = ++iot_app_data_optical_current_mode % IOT_APP_OPTICAL_MODE_MAX;
    }
    
    switch (mode)
    {
    case IOT_APP_OPTICAL_MODE_HIGH_SPEED:
        {
            iot_app_optical_timer3_period_short = IOT_APP_OPTICAL_ATT_PERIOD_VALUE_25US;
            iot_app_optical_timer3_period_long  = IOT_APP_OPTICAL_ATT_PERIOD_VALUE_50US;
        }
        break;

    case IOT_APP_OPTICAL_MODE_FINE:
        {
            iot_app_optical_timer3_period_short = IOT_APP_OPTICAL_ATT_PERIOD_VALUE_50US;
            iot_app_optical_timer3_period_long  = IOT_APP_OPTICAL_ATT_PERIOD_VALUE_100US;
        }
        break;

    case IOT_APP_OPTICAL_MODE_SUPER:
        {
            iot_app_optical_timer3_period_short = IOT_APP_OPTICAL_ATT_PERIOD_VALUE_50US;
            iot_app_optical_timer3_period_long  = IOT_APP_OPTICAL_ATT_PERIOD_VALUE_100US;
        }
        break;

    case IOT_APP_OPTICAL_MODE_MEGA:
        {
            iot_app_optical_timer3_period_short = IOT_APP_OPTICAL_ATT_PERIOD_VALUE_100US;
            iot_app_optical_timer3_period_long  = IOT_APP_OPTICAL_ATT_PERIOD_VALUE_200US;
        }
        break;
    }

    if (iot_app_data_optical_auto_adjust_att < 0)
    {
        current_att = iot_app_data_optical_auto_adjust_att;
    }

    iot_app_optical_set_att(mode, current_att);
}

void iot_app_optical_adc_dma_init(void)
{
    #ifdef APM32F051
    {
        /* DMA Configure */
        DMA_Config_T dmaConfig;

        /* Enable DMA clock */
        RCM_EnableAHBPeriphClock(RCM_AHB_PERIPH_DMA1);

        /* Set Peripheral Address */
        dmaConfig.peripheralAddress = (uint32_t)&ADC->DATA;//-- (uint32_t)ADC_BASE + 0x40;
        /* Set memory Address */
        dmaConfig.memoryAddress = (uint32_t)&iot_app_optical_adc_data;
        /* read from peripheral */
        dmaConfig.direction = DMA_DIR_PERIPHERAL;
        /* size of buffer*/
        dmaConfig.bufferSize = IOT_APP_OPTICAL_ADC_DATA_BUF_SIZE;
        /* Disable Peripheral Address increase */
        dmaConfig.peripheralInc = DMA_PERIPHERAL_INC_DISABLE;
        /* Enable Memory Address increase */
        dmaConfig.memoryInc = DMA_MEMORY_INC_ENABLE;
        /* Set peripheral Data Size */
        dmaConfig.peripheralDataSize = DMA_PERIPHERAL_DATASIZE_HALFWORD;
        /* set memory Data Size */
        dmaConfig.memoryDataSize = DMA_MEMORY_DATASIZE_HALFWORD;
        /* Reset Circular Mode */
        dmaConfig.circular = DMA_CIRCULAR_ENABLE;
        /* Disable M2M */
        dmaConfig.memoryTomemory = DMA_M2M_DISABLE;
        /* set priority */
        dmaConfig.priority = DMA_PRIORITY_LEVEL_LOW;

        DMA_Config(DMA1_CHANNEL_1, &dmaConfig);

        //DMA_EnableInterrupt(DMA1_CHANNEL_1, DMA_INT_HTIE);
        //NVIC_EnableIRQRequest(DMA1_CH1_IRQn, 3);            //-- 设置中断优先级，数字越大优先级越低

        DMA_Enable(DMA1_CHANNEL_1);
    }
    #endif

    #ifdef CIU32L051
    {
        std_dma_init_t dma_init_param = {0};
        
        /* DMA外设时钟使能 */
        std_rcc_ahb_clk_enable(RCC_PERIPH_CLK_DMA);
        
        /* dma_init 结构体初始化 */
        dma_init_param.dma_channel      = DMA_CHANNEL_0;
        dma_init_param.transfer_type    = DMA_BLOCK_TRANSFER;
        dma_init_param.dma_req_id       = DMA_REQUEST_ADC;
        dma_init_param.src_addr_inc     = DMA_SRC_INC_DISABLE;
        dma_init_param.dst_addr_inc     = DMA_DST_INC_ENABLE;
        dma_init_param.data_size        = DMA_DATA_SIZE_HALFWORD;
        dma_init_param.mode             = DMA_MODE_CIRCULAR;
        
        /* DMA初始化 */
        std_dma_init(&dma_init_param);
        
        /* 使能传输完成中断 */
        std_dma_interrupt_enable(DMA_CHANNEL_0, DMA_INTERRUPT_TF);
        
        /* NVIC初始化 */
        NVIC_SetPriority(DMA_Channel0_IRQn, NVIC_PRIO_1);    
        NVIC_EnableIRQ(DMA_Channel0_IRQn);

        
//        //void bsp_adc_dma_config(void)
//        {
//            std_dma_config_t dma_config = {0};
//            
//            dma_config.dma_channel = DMA_CHANNEL_0;
//            dma_config.src_addr = (uint32_t)&ADC->DR;
//            dma_config.dst_addr = (uint32_t)&g_dma_result;
//            dma_config.data_number = 1;
//            std_dma_start_transmit(&dma_config);
//        }
    }
    #endif
}

void iot_app_optical_adc_init(void)
{
    #ifdef APM32F051
    {
        GPIO_Config_T gpioConfig;
        ADC_Config_T  adcConfig;

        /* RCM Enable*/
        RCM_EnableAHBPeriphClock(RCM_AHB_PERIPH_GPIOB);
        RCM_EnableAPB2PeriphClock(RCM_APB2_PERIPH_ADC1);
        RCM_EnableAPB2PeriphClock(RCM_APB2_PERIPH_SYSCFG);
        
        /* GPIO Configuration */
        gpioConfig.pin = GPIO_PIN_1;
        gpioConfig.mode = GPIO_MODE_AN;
        gpioConfig.pupd = GPIO_PUPD_NO;
        GPIO_Config(GPIOB, &gpioConfig);
        
        /* ADC Configuration */
        ADC_Reset();
        ADC_ConfigStructInit(&adcConfig);
        
        adcConfig.resolution  = ADC_RESOLUTION_12B;         /* Set resolution*/
        adcConfig.dataAlign   = ADC_DATA_ALIGN_RIGHT;       /* Set dataAlign*/
        adcConfig.scanDir     = ADC_SCAN_DIR_UPWARD;        /* Set scanDir*/
        adcConfig.convMode    = ADC_CONVERSION_SINGLE;      /* Set convMode*/
        adcConfig.extTrigConv = ADC_EXT_TRIG_CONV_TRG3;     /* Set extTrigConv*/
        adcConfig.extTrigEdge = ADC_EXT_TRIG_EDGE_FALLING;  /* Set TrigEdge*/

        ADC_Config(&adcConfig);
        ADC_ConfigChannel(ADC_CHANNEL_9, ADC_SAMPLE_TIME_7_5); ·

        memset((uint8_t*)&iot_app_optical_adc_data, 0xff, sizeof(iot_app_optical_adc_data));

        #if 0
        iot_app_optical_adc_dma_init();
        ADC_EnableDMA();
        ADC_DMARequestMode(ADC_DMA_MODE_CIRCULAR);
        #else
        /* Enable Interrupt*/
        ADC_EnableInterrupt(ADC_INT_CC);
        NVIC_EnableIRQRequest(ADC1_COMP_IRQn, 2);           //-- 设置中断优先级，数字越大优先级越低
        #endif
        
        /* Calibration*/
        ADC_ReadCalibrationFactor();
        
        /* Enable ADC*/
        ADC_Enable();

        while (!ADC_ReadStatusFlag(ADC_FLAG_ADRDY));

        iot_app_optical_adc_init_flag = 1;

        //ADC_StartConversion();
        IOT_APP_OPTICAL_ADC_START();
    }
    #endif

    #ifdef CIU32L051
    {
        std_adc_init_t adc_config = {0};
        
        /* 使能ADC时钟 */
        std_rcc_apb2_clk_enable(RCC_PERIPH_CLK_ADC);
        std_rcc_gpio_clk_enable(RCC_PERIPH_CLK_GPIOA);
        
        /* 配置ADC的IO */
        std_gpio_init_t led_gpio_init = {0};
        led_gpio_init.pin = GPIO_PIN_5;
        led_gpio_init.mode = GPIO_MODE_ANALOG;
        led_gpio_init.pull = GPIO_NOPULL;
        led_gpio_init.output_type = GPIO_OUTPUT_PUSHPULL;
        std_gpio_init(GPIOA, &led_gpio_init);
        
        /* ADC初始化配置 */
        adc_config.clock_src      = ADC_SYNC_CLK_PCLK_DIV1;              /* 同步时钟PCLK，不分频 */
        adc_config.conver_mode    = ADC_SINGLE_CONVER_MODE;              /* 单次转换模式 */
        adc_config.overrun_mode   = ADC_OVRN_MODE_OVERWRITTEN;           /* 数据溢出模式: 数据覆盖 */
        adc_config.trigger_edge   = ADC_TRIG_HW_EDGE_RISING;             /* 上升沿触发 */
        adc_config.trigger_source = ADC_EXTRIG_TIM3_TRGO;                /* Timer触发 */
        adc_config.sampt1         = ADC_SAMPTIME_119CYCLES;              /* 采样时间设置为119CLK，组SAMPT1 */
        adc_config.sampt2         = ADC_SAMPTIME_119CYCLES;              /* 采样时间设置为119CLK，组SAMPT2 */
        adc_config.scan_dir       = ADC_SCAN_DIR_FORWARD;                /* 正向扫描 */
        std_adc_init(&adc_config);
        
        /* 选择通道4 */
        std_adc_fix_sequence_channel_enable(ADC_CHANNEL_4);
        
        /* 配置通道4采样时间选择组1 */
        std_adc_channel_sample_time_select(ADC_SAMPTIME_GROUP_1, ADC_CHANNEL_4);
        
        /* 使能ADC的DMA传输 */
        std_adc_dma_enable();
        
        /* 配置wait模式，避免数据未及时读取，转换溢出 */
        std_adc_wait_mode_enable();
        
        /* ADC参考电压源选择 */
        std_adc_set_reference_source(ADC_REFERENCE_VDDA);
        
        /* 使能ADC */
        std_adc_enable();
        
        /* 
           等待ADC使能状态稳定 
           当ADC_CK时钟大于等于6MHz，需等待2.5us稳定时间
           当ADC_CK时钟小于6MHz，需等待17个ADC时钟周期稳定时间  
        */
        //std_delayus(ADC_EN_DELAY);//-- 不能使用这个延时，会修改systick
        
        /* 使能校准 */
        std_adc_calibration_enable();
        
        /* 等待校准完成 */
        while(!std_adc_get_flag(ADC_FLAG_EOCAL));

        #if 0
        iot_app_optical_adc_dma_init();
        #else
        /* 清除ADC转换状态，确保之前状态不影响转换 */
        std_adc_clear_flag(ADC_FLAG_ALL);

        /* 通道转换完成中断使能 */
        std_adc_interrupt_enable(ADC_INTERRUPT_EOC);
        
        NVIC_SetPriority(ADC_COMP_IRQn, NVIC_PRIO_2);    
        NVIC_EnableIRQ(ADC_COMP_IRQn);
        #endif
        
        std_adc_start_conversion();
    }
    #endif
}

//== 按键
uint8_t iot_app_optical_key_callback(uint8_t cur_keys, uint8_t pre_keys, uint32_t poll_time_milliseconds)
{
    uint8_t  k;
    uint8_t  key_mask = HAL_KEY_1;
    uint8_t  scan_flag = 1;
    uint8_t  click_keys = 0;      // 单击的按键
    uint8_t  hold_keys = 0;       // 长按超过1秒的按键
    uint8_t  release_keys = 0;
	
    cur_keys &= IOT_APP_DISPLAY_APP_KEY_MASK;
    pre_keys &= IOT_APP_DISPLAY_APP_KEY_MASK;

    for (k = 0; k < 8; k++,key_mask<<=1)
    {
        IOT_WATCHDOG_RESET();

        if (!(key_mask & IOT_APP_DISPLAY_APP_KEY_MASK))
        {
            continue;
        }
        
        if (cur_keys & key_mask)//-- 按键按下
        {
            if (hal_key_press_time_count[k] == 2)
            {
                if (key_mask & HAL_KEY_SW6)
                {
                    //-- 拨动开关，不管打哪一边都需要有检测动作
                    click_keys |= key_mask;
                }
            }
            else if (hal_key_press_time_count[k] >= (1000/poll_time_milliseconds))	// 大于1s触发按键
            {
                hold_keys |= key_mask;
            }
        }
        else
        {
            if ((pre_keys & key_mask) && 
                (hal_key_press_time_count[k] > (100/poll_time_milliseconds)) &&
                (hal_key_press_time_count[k] < (1000/poll_time_milliseconds)))
            {
                //-- 松开时判断按键是否短按，100ms ~ 1s之间都算短按
                click_keys |= key_mask;
            }

            if ((pre_keys & key_mask) && (hal_key_press_time_count[k] >= 2))
            {
                release_keys |= key_mask;
            }
			
            if ((key_mask & HAL_KEY_SW6) && (hal_key_press_time_count[k] >= 2))
            {
                //-- 拨动开关，不管打哪一边都需要有检测动作
                click_keys |= key_mask;
            }
        }
    }


    if (!iot_app_menu_is_active())
    {
        //-- 非菜单模式
        
        // preset键处理
        if (click_keys & HAL_KEY_PRESET)
        {
            //== STA设定按钮按下沿用饱和消除的功能，按下STA就是按照STA设定值进行逼夹，按下饱和消除组合键就是按照饱和消除固定值进行饱和消除
            if (iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_NORMAL)
            {
                iot_app_data_peak_reduction_flag = 1;
                
                #ifdef _IOT_APP_OPTICAL_H
                iot_app_optical_sta_target_set_enable(iot_app_data_peak_reduction_flag);
                #endif
            }  
        }
    }
    
    return scan_flag;
}



/**************************************************************************************************
 * 
 *                                         饱和消除相关START
 * 
 **************************************************************************************************/
/**************************************************************************************************
 * 饱和消除后的统一映射增益
 *
 * 使用规则：
 * 1. 新一轮饱和消除开始时，先清除旧增益。
 * 2. ATT 能直接调入本模式容差时，增益保持 0。
 * 3. ATT 已经无法更接近目标，且 best_lux 仍有效时，
 *    计算 gain = target_lux / final_lux。
 * 4. 增益只在完整 ADC -> lux 映射后统一应用一次。
 *
 * 示例：
 * target_lux = 2000
 * final_lux  = 1800
 *
 * gain = 2000 / 1800 = 1.1111 = 111.11%
 * 保存值 = 11111
 *
 * 后续映射：
 * corrected_lux = raw_lux * 11111 / 10000
 **************************************************************************************************/
 

/*
 * 清除局部增益。
 *
 * 0 是唯一的“关闭补偿”状态；
 * 100.00% 不单独保存，构建函数会直接归零。
 */
static void iot_app_optical_peak_gain_clear(void)
{
    iot_app_optical_peak_gain_percent_x100 = 0U;
}


uint16_t iot_app_optical_peak_gain_get(void)
{
    return iot_app_optical_peak_gain_percent_x100;
}

void iot_app_optical_peak_gain_restore(uint16_t gain_percent_x100)
{
    if (gain_percent_x100 == 0U)
    {
        iot_app_optical_peak_gain_clear();
    }
    else
    {
        iot_app_optical_peak_gain_percent_x100 = gain_percent_x100;
    }
}
/*
 * 根据最终锁定 ATT 的实际光强，建立“直接相乘”的增益百分比。
 *
 * 参数：
 * target_lux：本轮饱和消除实际追踪的目标值。
 * final_lux ：最终 best_att 下采样得到的光强。
 *
 * 计算：
 * gain_percent_x100 = target_lux / final_lux * 10000
 *
 * 注意：
 * 这里保存的是直接乘到映射结果上的放大系数，
 * 不是“误差百分比”，也不是 final / target 的倒数形式。
 */
static void iot_app_optical_peak_gain_build(uint16_t target_lux,
                                             uint16_t final_lux)
{
#if (IOT_APP_OPTICAL_PEAK_GAIN_ENABLE == 0U)

    /*
     * 软件增益关闭：
     *
     * 饱和消除仍会锁定 best_att，
     * 但不保存任何增益系数。
     *
     * 同时先清除，避免之前开启增益时残留的旧系数继续生效。
     */
    iot_app_optical_peak_gain_clear();

    (void)target_lux;
    (void)final_lux;

    return;

#else

    uint32_t gain_percent_x100;

    /*
     * 每次计算前都清除旧增益。
     * 任意异常返回都保持关闭状态。
     */
    iot_app_optical_peak_gain_clear();

    /*
     * final_lux 为 0 时不能除法。
     * target_lux 为 0 时不建立补偿。
     */
    if ((target_lux == 0U) ||
        (final_lux == 0U))
    {
        return;
    }

    /*
     * gain = target_lux / final_lux
     *
     * 示例：
     *
     * target_lux = 2000
     * final_lux  = 1800
     *
     * gain_percent_x100 =
     * 2000 * 10000 / 1800
     * = 11111
     *
     * 即 111.11%。
     */
    gain_percent_x100 =
        (((uint32_t)target_lux *
          (uint32_t)IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_SCALE) +
         ((uint32_t)final_lux / 2U))
        / (uint32_t)final_lux;

    /*
     * 超出允许补偿范围时不建立增益。
     *
     * 例如当前 200、目标 2000：
     *
     * 2000 / 200 = 10 倍
     * gain_percent_x100 = 100000
     *
     * 大于当前最大允许值 20000，
     * 因而不会建立增益。
     */
    if ((gain_percent_x100 <
         IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_MIN) ||
        (gain_percent_x100 >
         IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_MAX))
    {
        return;
    }

    /*
     * 刚好等于 100% 时无需保存。
     * 0 统一表示“没有启用补偿”。
     */
    if (gain_percent_x100 ==
        IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_SCALE)
    {
        return;
    }

    iot_app_optical_peak_gain_percent_x100 =
        (uint16_t)gain_percent_x100;

#endif
}


/*
 * 在完整映射完成后应用局部增益。
 *
 * 输入 lux：
 * 已完成原始 ADC -> lux 映射、零点偏移和原始量程限幅。
 *
 * 输出 lux：
 * 所有后续功能统一读取的补偿后光强。
 */
static uint16_t optical_apply_peak_gain(uint16_t lux)
{
#if (IOT_APP_OPTICAL_PEAK_GAIN_ENABLE == 0U)

    /*
     * 软件增益总开关关闭时：
     *
     * 直接返回已经完成：
     * 1. ADC -> lux 映射；
     * 2. 零点偏移；
     * 3. 原始量程限幅；
     *
     * 的原始 lux。
     */
    return lux;

#else

    uint32_t corrected_lux;
    iot_app_optical_adc_to_lux_t *table;

    /*
     * 当前没有建立增益时，
     * 严格保持原版映射行为。
     */
    if (iot_app_optical_peak_gain_percent_x100 == 0U)
    {
        return lux;
    }

    table =
        &iot_app_optical_adc_to_lux_table[
            iot_app_data_optical_current_mode];

    /*
     * 已经过零点偏移后的有效 lux 再乘增益。
     *
     * 因此：
     *
     * 零点以下 = 0
     * 增益后仍然 = 0
     *
     * 不会把零点噪声放大成有效光强。
     */
    corrected_lux =
        (((uint32_t)lux *
          (uint32_t)iot_app_optical_peak_gain_percent_x100) +
         (IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_SCALE / 2U))
        / IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_SCALE;

    /*
     * 增益后的最终值仍不允许超过当前模式量程。
     */
    if (corrected_lux > table->lux_max)
    {
        corrected_lux = table->lux_max;
    }

    if (corrected_lux < table->lux_min)
    {
        corrected_lux = table->lux_min;
    }

    return (uint16_t)corrected_lux;

#endif
}

/**************************************************************************************************
 * 饱和消除：使用快速输出光强 iot_app_optical_trigger_lux
 *
 * 使用：iot_app_optical_trigger_lux
 **************************************************************************************************/
//== 绝对值
static uint16_t iot_app_optical_peak_abs_diff_u16(uint16_t a, uint16_t b)
{
    if (a >= b)
    {
        return a - b;
    }

    return b - a;
}

//== att上限
static int8_t iot_app_optical_peak_limit_att(int16_t att)
{
    if (att < IOT_APP_OPTICAL_PEAK_ATT_MIN)
    {
        att = IOT_APP_OPTICAL_PEAK_ATT_MIN;
    }
    else if (att > IOT_APP_OPTICAL_PEAK_ATT_MAX)
    {
        att = IOT_APP_OPTICAL_PEAK_ATT_MAX;
    }

    return (int8_t)att;
}


/*
 * 快速光强容差。
 *
 * 这不是显示容差，而是 ATT 闭环允许误差。
 * MEGA 的映射跨度最大，因此容差相对更大。
 */
static uint16_t iot_app_optical_peak_get_lux_tolerance(void)
{
    switch (iot_app_data_optical_current_mode)
    {
    case IOT_APP_OPTICAL_MODE_MEGA:
        return 120U;

    case IOT_APP_OPTICAL_MODE_SUPER:
        return 50U;

    case IOT_APP_OPTICAL_MODE_FINE:
        return 30U;

    case IOT_APP_OPTICAL_MODE_HIGH_SPEED:
        return 30U;

    default:
        return 50U;
    }
}


/*
 * 快速光强达到模式最大值附近时，
 * 原始映射已经接近封顶，无法继续做可靠逼近。
 *
 * 预留 5% 动态范围作为饱和余量。
 */
static uint16_t iot_app_optical_peak_get_saturation_lux(void)
{
    uint16_t lux_max;
    uint16_t margin;
    uint16_t tolerance;
    iot_app_optical_adc_to_lux_t *table;

    table = &iot_app_optical_adc_to_lux_table[
        iot_app_data_optical_current_mode];

    lux_max = table->lux_max;

    margin = lux_max / 20U;  //=== 百分之5的预留量
    
    tolerance = iot_app_optical_peak_get_lux_tolerance();

    if (margin < (uint16_t)(tolerance * 2U))     //== 预留量小于两倍容差太小，防止超出顶端映射
    {
        margin = tolerance * 2U;
    }

    if (margin >= lux_max)                       //== 大于上限改为四分之一，此时是参数配置异常，正常不会达到
    {
        margin = lux_max / 4U;
    }

    return lux_max - margin;
}


/*
 * 获得本轮目标快速光强。
 *
 * STA 太接近模式最大光强时，不允许继续追到映射顶端，
 * 否则会反复推入饱和区。
 */
static uint16_t iot_app_optical_peak_get_target_lux(void)
{
    uint16_t target_lux;
    uint16_t saturation_lux;
    uint16_t tolerance;
    iot_app_optical_adc_to_lux_t *table;

    table = &iot_app_optical_adc_to_lux_table[
        iot_app_data_optical_current_mode];

    /*
     * 这里沿用你当前 STA 设定值。
     * 若你的变量名不是 current_sta，只改这一行。
     */
    target_lux = iot_app_data_optical_current_sta;

    saturation_lux = iot_app_optical_peak_get_saturation_lux();
    tolerance = iot_app_optical_peak_get_lux_tolerance();

    if (target_lux < table->lux_min)
    {
        target_lux = table->lux_min;
    }

    /*
     * STA 若设到接近最大映射值，
     * 将实际闭环目标压到饱和边界下方。
     */
    if (target_lux >= saturation_lux)
    {
        if (saturation_lux > tolerance)
        {
            target_lux = saturation_lux - tolerance;
        }
        else
        {
            target_lux = table->lux_min;
        }
    }

    return target_lux;
}


/*
 * 三个快速光强取中值。
 *
 * 不是显示滤波；
 * 只在 ATT 调整期间用于抑制单次尖峰。
 */
static uint16_t iot_app_optical_peak_median3(uint16_t a,
                                             uint16_t b,
                                             uint16_t c)
{
    uint16_t temp;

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


/*
 * 返回三次样本的最大值 - 最小值。
 *
 * 用来判断当前 ATT 下的快速光强是否已经稳定。
 */
static uint16_t iot_app_optical_peak_span3(uint16_t a,
                                            uint16_t b,
                                            uint16_t c)
{
    uint16_t min_value;
    uint16_t max_value;

    min_value = a;
    max_value = a;

    if (b < min_value)
    {
        min_value = b;
    }

    if (b > max_value)
    {
        max_value = b;
    }

    if (c < min_value)
    {
        min_value = c;
    }

    if (c > max_value)
    {
        max_value = c;
    }

    return max_value - min_value;
}
/*
 * 统一 ATT 写入入口。
 */
static void iot_app_optical_peak_apply_att(int8_t att)
{
    att = iot_app_optical_peak_limit_att(att);        //== 上限

    iot_app_optical_peak_ctrl.current_att = att;

    //== 自动att和手动att同进退，负值借用自动att拓展
    iot_app_data_optical_auto_adjust_att = att;
    
    if (att < 0)
    {
        iot_app_data_optical_current_att = 0;
    }
    else
    {
        iot_app_data_optical_current_att = att;
    }

    iot_app_optical_set_att(
        iot_app_data_optical_current_mode,
        att);

    iot_app_optical_peak_ctrl.settle_tick = 0U;
    iot_app_optical_peak_ctrl.sample_count = 0U;
    iot_app_optical_peak_ctrl.match_count = 0U;

    iot_app_optical_peak_ctrl.state =               //== 可进入饱和消除状态
        IOT_APP_OPTICAL_PEAK_STATE_WAIT_SETTLE;
}


/*
 * 更新历史最优 ATT。
 *
 * 饱和区域的数据不参与最优点评价。
 * 就是看这个光强下误差是不是比上个更小，更小就认为更接近，此处是最优点
 * 也就是不管操作到哪里始终记录着当前距离最小的那个点
 */
static void iot_app_optical_peak_update_best(uint16_t fast_lux)
{
    uint16_t error;

    if (fast_lux >= iot_app_optical_peak_ctrl.saturation_lux)
    {
        return;
    }

    error = iot_app_optical_peak_abs_diff_u16(
        fast_lux,
        iot_app_optical_peak_ctrl.target_lux);

    if ((!iot_app_optical_peak_ctrl.best_valid) ||
        (error < iot_app_optical_peak_ctrl.best_error))
    {
        iot_app_optical_peak_ctrl.best_valid = 1U;     //== 找到最优点
        iot_app_optical_peak_ctrl.best_att =           //== 最优点att
            iot_app_optical_peak_ctrl.current_att;
        iot_app_optical_peak_ctrl.best_lux = fast_lux;  //== 最优点光强
        iot_app_optical_peak_ctrl.best_error = error;   //== 最优点差
    }
}


/*
 * 完成饱和消除。
 *
 * 不恢复进入前 ATT。
 * 始终锁定 best_att
 */
static void iot_app_optical_peak_finish(void)
{
    int8_t final_att;
    uint16_t finish_lux;
    uint16_t finish_error;

    /*
     * 本轮搜索期间，启动函数已保证增益为 0；
     * 因而 best_lux 一定是原始固定映射值，可直接用于计算新增益。
     */
    if (iot_app_optical_peak_ctrl.best_valid)
    {
        final_att = iot_app_optical_peak_ctrl.best_att;
        finish_lux = iot_app_optical_peak_ctrl.best_lux;
    }
    else
    {
        /*
         * 没有有效 best 点通常意味着始终处在映射饱和区，
         * 或采样一直异常。此时禁止建立软件增益。
         */
        final_att = iot_app_optical_peak_ctrl.current_att;
        finish_lux = iot_app_optical_trigger_lux;
    }

    /*
     * 始终锁定历史最优 ATT，而不是恢复进入前 ATT。
     */
    final_att = iot_app_optical_peak_limit_att(final_att);

    if (final_att != iot_app_data_optical_auto_adjust_att)
    {
    
         //== 自动att和手动att同进退，负值借用自动att拓展
        iot_app_data_optical_auto_adjust_att = final_att;
        
        if (final_att < 0)
        {
            iot_app_data_optical_current_att = 0;
        }
        else
        {
            iot_app_data_optical_current_att = final_att;
        }
        
        iot_app_optical_set_att(
            iot_app_data_optical_current_mode,
            final_att);
    }

    iot_app_optical_peak_ctrl.current_att = final_att;

    /*
     * 只有 ATT 本身无法调入本模式的闭环容差时，才开启补偿。
     *
     * 这里必须使用 peak_ctrl.lux_tolerance：
     * 它是当前模式的饱和消除容差；
     * 不能误用 AUTO_ADJUST_INTENSITY_TOLERANCE（固定 10 lux）。
     */
    if (iot_app_optical_peak_ctrl.best_valid)
    {
        finish_error = iot_app_optical_peak_abs_diff_u16(
            finish_lux,
            iot_app_optical_peak_ctrl.target_lux);

        if (finish_error <=
            iot_app_optical_peak_ctrl.lux_tolerance)
        {
            /*
             * ATT 已可直接完成目标，不引入映射增益。
             */
            iot_app_optical_peak_gain_clear();
        }
        else
        {
            /*
             * ATT 已到可达到的最优点，但仍未进入容差：
             * 建立 gain = target / final 的直接百分比增益。
             */
            iot_app_optical_peak_gain_build(
                iot_app_optical_peak_ctrl.target_lux,
                finish_lux);
        }
    }
    else
    {
        iot_app_optical_peak_gain_clear();
    }

    /*
     * 记录“最终映射后的”锁定光强，便于调试时直接看到
     * 补偿是否把 final_lux 拉回目标附近。
     * 应用一次局部增益
     */
    iot_app_optical_peak_reduction_lux =
        optical_apply_peak_gain(finish_lux);

    /* 恢复空闲状态，保留本次成功建立的增益。 */
    iot_app_optical_peak_ctrl.running = 0U;

    iot_app_optical_peak_ctrl.state =
        IOT_APP_OPTICAL_PEAK_STATE_IDLE;

    iot_app_data_peak_reduction_finish_flag = 1U;

    IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_STOP();
    
    iot_app_data_flash_store();
}


/*
 * 取消时保留已找到的 best_att。
 */
static void iot_app_optical_peak_cancel(void)
{
    int8_t final_att;

    if (iot_app_optical_peak_ctrl.best_valid)    //== 找到有效就设置有效
    {
        final_att = iot_app_optical_peak_ctrl.best_att;

        if (final_att != iot_app_data_optical_auto_adjust_att)  //== 确实是有效变化过的就设定att
        {
             //== 自动att和手动att同进退，负值借用自动att拓展
            iot_app_data_optical_auto_adjust_att = final_att;
            
            if (final_att < 0)
            {
                iot_app_data_optical_current_att = 0;
            }
            else
            {
                iot_app_data_optical_current_att = final_att;
            }

            iot_app_optical_set_att(
                iot_app_data_optical_current_mode,
                final_att);
        }
    }

    /*
     * 取消、功能关闭、模式切换或异常退出都不保留补偿。
     * 正常完成路径 iot_app_optical_peak_finish() 不会调用这里，
     * 因而正常完成后建立的增益可以继续生效。
     */
    iot_app_optical_peak_gain_clear();

    iot_app_optical_peak_ctrl.running = 0U;        //== 关闭运行

    iot_app_optical_peak_ctrl.state =              //== 状态机恢复
        IOT_APP_OPTICAL_PEAK_STATE_IDLE;

    iot_app_data_peak_reduction_flag = 0U;         //== 包和消除关闭

    iot_app_data_peak_reduction_finish_flag = 0U;  //== 完成flag清除

    IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_STOP();  //== 暂停事件
    
    iot_app_data_flash_store();
}


/*
 * 两点夹住目标后，预测下一 ATT。
 *
 * 条件：
 *     low_lux  < target_lux < high_lux
 *     low_att  < high_att
 *
 * 因 ATT 增加会增光，所以 ATT 与 fast_lux 在局部应同方向。
 */
static uint8_t iot_app_optical_peak_predict_att(int8_t *next_att)
{
    int32_t numerator;
    int32_t denominator;
    int32_t predict_att;
    int16_t move;

    if (next_att == NULL)
    {
        return 0U;
    }

    if ((!iot_app_optical_peak_ctrl.high_valid) ||
        (!iot_app_optical_peak_ctrl.low_valid))
    {
        return 0U;
    }

    /*
     * 说明本次采样中 ATT -> 快速光强关系不单调。
     * 不做插值，退回小步搜索。
     */
    if (iot_app_optical_peak_ctrl.high_att <=
        iot_app_optical_peak_ctrl.low_att)
    {
        return 0U;
    }

    if (iot_app_optical_peak_ctrl.high_lux <=
        iot_app_optical_peak_ctrl.low_lux)
    {
        return 0U;
    }

    denominator =
        (int32_t)iot_app_optical_peak_ctrl.high_lux -
        (int32_t)iot_app_optical_peak_ctrl.low_lux;

    numerator =
        ((int32_t)iot_app_optical_peak_ctrl.target_lux -
         (int32_t)iot_app_optical_peak_ctrl.low_lux) *
        ((int32_t)iot_app_optical_peak_ctrl.high_att -
         (int32_t)iot_app_optical_peak_ctrl.low_att);

    /*
     * 正数四舍五入。
     */
    predict_att =
        (int32_t)iot_app_optical_peak_ctrl.low_att +
        (numerator + denominator / 2) / denominator;

    /*
     * 限制单次移动范围。
     */
    move =
        (int16_t)predict_att -
        (int16_t)iot_app_optical_peak_ctrl.current_att;

    if (move > IOT_APP_OPTICAL_PEAK_MAX_PREDICT_STEP)
    {
        predict_att =
            (int16_t)iot_app_optical_peak_ctrl.current_att +
            IOT_APP_OPTICAL_PEAK_MAX_PREDICT_STEP;
    }
    else if (move < -IOT_APP_OPTICAL_PEAK_MAX_PREDICT_STEP)
    {
        predict_att =
            (int16_t)iot_app_optical_peak_ctrl.current_att -
            IOT_APP_OPTICAL_PEAK_MAX_PREDICT_STEP;
    }

    *next_att = iot_app_optical_peak_limit_att(predict_att);

    return 1U;
}


/*
 * 对当前 ATT 的稳定快速光强进行一次决策核心。
 */
static void iot_app_optical_peak_decide(uint16_t fast_lux)
{
    int32_t signed_error;
    uint16_t abs_error;
    uint16_t saved_side_error;
    uint16_t current_side_error;
    int16_t next_att;
    int16_t att_distance;
    int8_t predict_att;
    uint8_t predict_ok;

    //== 最大判断次数上限
    if (iot_app_optical_peak_ctrl.evaluate_count >=
        IOT_APP_OPTICAL_PEAK_MAX_EVALUATE_COUNT)
    {
        iot_app_optical_peak_finish();
        return;
    }

    iot_app_optical_peak_ctrl.evaluate_count++;

    /*
     * 第一优先级：快速脱离映射饱和区。
     *
     * ATT 增加 = 增光；
     * 因此快速光强过高时，ATT 必须减小。
     * 实在脱离不了直接完成
     */
    if (fast_lux >= iot_app_optical_peak_ctrl.saturation_lux)
    {
        next_att =
            (int16_t)iot_app_optical_peak_ctrl.current_att -
            IOT_APP_OPTICAL_PEAK_SATURATION_STEP;   //==快速减光步长

        next_att = iot_app_optical_peak_limit_att(next_att);   //== 限幅

        if (next_att ==                              //== 变不动了
            iot_app_optical_peak_ctrl.current_att)
        {
            iot_app_optical_peak_finish();   //== 直接完成饱和退出状态机
            return;
        }

        iot_app_optical_peak_apply_att((int8_t)next_att);     //== 变化后设置att
        return;
    }

    signed_error =
        (int32_t)fast_lux -
        (int32_t)iot_app_optical_peak_ctrl.target_lux;          //== 目标差

    abs_error = iot_app_optical_peak_abs_diff_u16(              //== 绝对差
        fast_lux,
        iot_app_optical_peak_ctrl.target_lux);

    iot_app_optical_peak_update_best(fast_lux);                 //== 更新最佳光强，更接近的光强点att更新

    /*
     * 已进入目标容差完成。
     * 当前 ATT 不动，再用下一组三点中值确认一次。
     * 进入需要消抖，这段就是为了消抖确认
     */
    if (abs_error <= iot_app_optical_peak_ctrl.lux_tolerance)
    {
        //== 落入容差确认
        if (iot_app_optical_peak_ctrl.match_count <
            IOT_APP_OPTICAL_PEAK_MATCH_CONFIRM_COUNT)
        {
            iot_app_optical_peak_ctrl.match_count++;
        }

        //== 落入就完成
        if (iot_app_optical_peak_ctrl.match_count >=
            IOT_APP_OPTICAL_PEAK_MATCH_CONFIRM_COUNT)
        {
            iot_app_optical_peak_finish();
            return;
        }

        iot_app_optical_peak_ctrl.sample_count = 0U;           //== 清除计数重新再采三个点

        iot_app_optical_peak_ctrl.state =
            IOT_APP_OPTICAL_PEAK_STATE_SAMPLE;

        return;
    }

    iot_app_optical_peak_ctrl.match_count = 0U;                 //== 有一次未落入容差清除计数重新计数

    /*
     * 保存目标两侧最接近的采样点。
     */
    if (signed_error > 0)   //== 高侧点
    {
        /*
         * fast_lux 高于目标：光偏强。
         */
        current_side_error = (uint16_t)signed_error;        //== 得到当前点高出目标多少

        if (iot_app_optical_peak_ctrl.high_valid)      //== 如果之前已经保存过一个偏强点
        {
            saved_side_error =
                iot_app_optical_peak_ctrl.high_lux -
                iot_app_optical_peak_ctrl.target_lux;        //== 之前这个点距离目标多少
        }
        else                                               //== 未保存就按最大计算
        {
            saved_side_error = 0xffffU;                  //== 未保存用最大值保证第一次当前点能被保存
        }

        if ((!iot_app_optical_peak_ctrl.high_valid) ||
            (current_side_error < saved_side_error))    //== 更接近的高侧点保存
        {
            iot_app_optical_peak_ctrl.high_valid = 1U;

            iot_app_optical_peak_ctrl.high_att =
                iot_app_optical_peak_ctrl.current_att;

            iot_app_optical_peak_ctrl.high_lux = fast_lux;
        }
    }
    else      //== 底侧点同理
    {
        /*
         * fast_lux 低于目标：光偏弱。
         */
        current_side_error = (uint16_t)(-signed_error);

        if (iot_app_optical_peak_ctrl.low_valid)
        {
            saved_side_error =
                iot_app_optical_peak_ctrl.target_lux -
                iot_app_optical_peak_ctrl.low_lux;
        }
        else
        {
            saved_side_error = 0xffffU;
        }

        if ((!iot_app_optical_peak_ctrl.low_valid) ||
            (current_side_error < saved_side_error))
        {
            iot_app_optical_peak_ctrl.low_valid = 1U;

            iot_app_optical_peak_ctrl.low_att =
                iot_app_optical_peak_ctrl.current_att;

            iot_app_optical_peak_ctrl.low_lux = fast_lux;
        }
    }

    /*
     * 已经夹住目标则不会进入后面的未夹住粗调，这里面就回退出
     *
     * low_att / low_lux   ：偏弱侧
     * high_att / high_lux ：偏强侧
     *
     * 进入局部插值预测。
     */
    if (iot_app_optical_peak_ctrl.high_valid &&
        iot_app_optical_peak_ctrl.low_valid)
    {
        //== 获取夹住差
        att_distance =
            (int16_t)iot_app_optical_peak_ctrl.high_att -
            (int16_t)iot_app_optical_peak_ctrl.low_att;

        if (att_distance < 0)
        {
            att_distance = -att_distance;
        }

        /*
         * 两个 ATT 相邻，目标落在硬件无法细分的两个点之间。
         * 停在 best_att，不再来回跳。
         */
        if (att_distance <= 1)
        {
            iot_app_optical_peak_finish();
            return;
        }

        predict_ok =
            iot_app_optical_peak_predict_att(&predict_att);

        if (predict_ok)     //== 预测成功按预测调差
        {
            next_att = predict_att;
        }
        else                 //== 失败就单步调
        {
            /*
             * 曲线局部不单调或采样异常时，
             * 退回 1 步搜索，避免插值方向错误。
             */
            if (signed_error > 0)
            {
                next_att =
                    (int16_t)iot_app_optical_peak_ctrl.current_att - 1;
            }
            else
            {
                next_att =
                    (int16_t)iot_app_optical_peak_ctrl.current_att + 1;
            }
        }

        /*
         * 插值整数化后可能预测回当前 ATT 也按单步调整
         */
        if (next_att ==
            iot_app_optical_peak_ctrl.current_att)
        {
            if (signed_error > 0)
            {
                /*
                 * 光偏强，减 ATT。
                 */
                next_att--;
            }
            else
            {
                /*
                 * 光偏弱，加 ATT。
                 */
                next_att++;
            }
        }


        //== 预测完重新设定att
        next_att = iot_app_optical_peak_limit_att(next_att);

        if (next_att ==
        iot_app_optical_peak_ctrl.current_att)     //== 预测上下限不动直接完成
        {
            iot_app_optical_peak_finish();
            return;
        }

        iot_app_optical_peak_apply_att((int8_t)next_att);      //== 设定att
        return;
    }

    /*
     * 还没有获得目标另一侧点，只能粗调。
     *
     * 光强偏强：ATT 减小。
     * 光强偏弱：ATT 增大。
     */
    if (signed_error > 0)
    {
        next_att =
            (int16_t)iot_app_optical_peak_ctrl.current_att -
            IOT_APP_OPTICAL_PEAK_COARSE_STEP;
    }
    else
    {
        next_att =
            (int16_t)iot_app_optical_peak_ctrl.current_att +
            IOT_APP_OPTICAL_PEAK_COARSE_STEP;
    }

    next_att = iot_app_optical_peak_limit_att(next_att);

    if (next_att ==
        iot_app_optical_peak_ctrl.current_att)
    {
        iot_app_optical_peak_finish();
        return;
    }

    iot_app_optical_peak_apply_att((int8_t)next_att);
}


/*
 * 饱和消除 10ms 事件处理。
 */
static void iot_app_optical_peak_reduction_process(void)
{
    uint16_t fast_lux;

    if (!iot_app_optical_peak_ctrl.running)       
    {
        IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_STOP();
        return;
    }

    /*
     * 调节期间切换模式，旧目标失效。
     */
    if (iot_app_optical_peak_ctrl.mode !=
        iot_app_data_optical_current_mode)
    {
        iot_app_optical_peak_cancel();
        return;
    }

    switch (iot_app_optical_peak_ctrl.state)
    {
    case IOT_APP_OPTICAL_PEAK_STATE_WAIT_SETTLE:

        //== 等待20ms稳定
        if (iot_app_optical_peak_ctrl.settle_tick <
            IOT_APP_OPTICAL_PEAK_SETTLE_TICK)
        {
            iot_app_optical_peak_ctrl.settle_tick++;
            return;
        }

        //== 清除采样次数
        iot_app_optical_peak_ctrl.sample_count = 0U;
            
        //== 进入采样阶段
        iot_app_optical_peak_ctrl.state =
            IOT_APP_OPTICAL_PEAK_STATE_SAMPLE;

        return;

    case IOT_APP_OPTICAL_PEAK_STATE_SAMPLE:

        //== 按次数采样
        if (iot_app_optical_peak_ctrl.sample_count <
            IOT_APP_OPTICAL_PEAK_LUX_SAMPLE_COUNT)
        {
            /*
             * 直接读快速输出光强。
             */
            iot_app_optical_peak_ctrl.sample[
                iot_app_optical_peak_ctrl.sample_count] =
                iot_app_optical_trigger_lux;

            iot_app_optical_peak_ctrl.sample_count++;
        }

        //== 未达到次数返回
        if (iot_app_optical_peak_ctrl.sample_count <
            IOT_APP_OPTICAL_PEAK_LUX_SAMPLE_COUNT)
        {
            return;
        }

        uint16_t sample_span;

        fast_lux = iot_app_optical_peak_median3(
            iot_app_optical_peak_ctrl.sample[0],
            iot_app_optical_peak_ctrl.sample[1],
            iot_app_optical_peak_ctrl.sample[2]);

        /*
         * 三次样本波动过大，说明当前 ATT 改动后的 ADC 链路
         * 还没有稳定。
         */
        sample_span = iot_app_optical_peak_span3(
            iot_app_optical_peak_ctrl.sample[0],
            iot_app_optical_peak_ctrl.sample[1],
            iot_app_optical_peak_ctrl.sample[2]);

        if (sample_span > IOT_APP_OPTICAL_PEAK_SAMPLE_STABLE_SPAN_MAX)
        {
            /*
             * ATT 不变，只重新等待后再采样。
             *
             * 不调用 decide()，
             * 因而不会污染 best_lux、best_att、high_lux、low_lux。
             */
            iot_app_optical_peak_ctrl.sample_count = 0U;
            iot_app_optical_peak_ctrl.settle_tick = 0U;
            iot_app_optical_peak_ctrl.state = IOT_APP_OPTICAL_PEAK_STATE_WAIT_SETTLE;

            return;
        }

        /*
         * 三点稳定后，才允许进入 best/high/low 更新与 ATT 决策。
         */
        iot_app_optical_peak_decide(fast_lux);
        return;
    default:
        iot_app_optical_peak_cancel();      //== 未知情况取消包和消除
        return;
    }
}

/*
 *获取饱和消除目标值，饱和消除功能的目标值
 */
static uint16_t iot_app_optical_get_peak_reduction_target(void)
{
    switch(iot_app_data_optical_current_mode)
    {
        case IOT_APP_OPTICAL_MODE_FINE:
        case IOT_APP_OPTICAL_MODE_HIGH_SPEED:
            return 2000;                        // 目标值2000
        case IOT_APP_OPTICAL_MODE_SUPER:
            return 4000;                        // 目标值4000
        case IOT_APP_OPTICAL_MODE_MEGA:
            return 5000;                        // 目标值5000
        default:
            return 4000;
    }
}
/*
 * 进入退出饱和消除
 */
void iot_app_optical_peak_reduction_enable(bool enable)
{
    if (!enable)
    {
        /*
         * 取消、功能关闭、模式切换或异常退出都不保留补偿。
         * 正常完成路径 iot_app_optical_peak_finish() 不会调用这里，
         * 因而正常完成后建立的增益可以继续生效。
         */
        if (iot_app_optical_peak_ctrl.pre_att < 0)
        {
            iot_app_data_optical_current_att = 0;
        }
        else
        {
            iot_app_data_optical_current_att = iot_app_optical_peak_ctrl.pre_att;
        }

        iot_app_optical_set_att(
            iot_app_data_optical_current_mode,
            iot_app_data_optical_current_att);
         
        iot_app_optical_peak_gain_clear();

        iot_app_optical_peak_ctrl.running = 0U;        //== 关闭运行

        iot_app_optical_peak_ctrl.state =              //== 状态机恢复
            IOT_APP_OPTICAL_PEAK_STATE_IDLE;

        iot_app_data_peak_reduction_flag = 0U;         //== 包和消除关闭

        iot_app_data_peak_reduction_finish_flag = 0U;  //== 完成flag清除

        IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_STOP();  //== 暂停事件
        
        iot_app_data_flash_store();
        return;
    }

    /*
     * 新一轮饱和消除必须从原始固定映射开始。
     * 否则上一轮残留的增益会参与本轮 fast_lux 闭环，
     * 使 target / final 的新系数计算失真。
     */
    iot_app_optical_peak_gain_clear();

     /*
     * 饱和消除功能的对象初始化
     */
    memset((uint8_t *)&iot_app_optical_peak_ctrl,
           0,
           sizeof(iot_app_optical_peak_ctrl));

    iot_app_optical_peak_ctrl.running = 1U;   //== 运行中

    iot_app_optical_peak_ctrl.mode =
        iot_app_data_optical_current_mode;    //== 记录当前功率模式
        
    iot_app_optical_peak_ctrl.pre_att =         //== 当前att记录，iot_app_data_optical_auto_adjust_att
        iot_app_optical_peak_limit_att(
            iot_app_data_optical_auto_adjust_att);

    iot_app_optical_peak_ctrl.current_att =   //== 当前att记录，iot_app_data_optical_auto_adjust_att
        iot_app_optical_peak_limit_att(
            iot_app_data_optical_auto_adjust_att);

    iot_app_optical_peak_ctrl.best_att =      //== 最佳att记录为当前att
        iot_app_optical_peak_ctrl.current_att;

    iot_app_optical_peak_ctrl.best_error = 0xffffU;   //== 错误

    iot_app_optical_peak_ctrl.lux_tolerance =
        iot_app_optical_peak_get_lux_tolerance();     //== 达到目标容差获取

    iot_app_optical_peak_ctrl.saturation_lux =        //== 饱和余量
        iot_app_optical_peak_get_saturation_lux();

    iot_app_optical_peak_ctrl.target_lux =            //== 目标光强
        iot_app_optical_get_peak_reduction_target();

    iot_app_data_peak_reduction_last_att = iot_app_optical_peak_ctrl.current_att;   //== 记录进入前的当前att，单纯记录，测试用，不参与实际工作过程

    iot_app_data_peak_reduction_flag = 1U;             //== 运行饱和，在按键按下的地方也会打开一次，此处可以去掉
                                                            
    iot_app_data_peak_reduction_finish_flag = 0U;      //== 清除完成flag，初始化

    /*
     * 先重新设置一次当前 ATT，
     * 再等待快速光强链路稳定。
     */
    iot_app_optical_peak_apply_att(
        iot_app_optical_peak_ctrl.current_att);

    IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_START();    //== 打开工作事件
}
/*
 * 进入退出STA设定目标值
 */
void iot_app_optical_sta_target_set_enable(bool enable)
{
    if (!enable)
    {
        /*
         * 取消、功能关闭、模式切换或异常退出都不保留补偿。
         * 正常完成路径 iot_app_optical_peak_finish() 不会调用这里，
         * 因而正常完成后建立的增益可以继续生效。
         */
         if (iot_app_optical_peak_ctrl.pre_att < 0)
        {
            iot_app_data_optical_current_att = 0;
        }
        else
        {
            iot_app_data_optical_current_att = iot_app_optical_peak_ctrl.pre_att;
        }

        iot_app_optical_set_att(
            iot_app_data_optical_current_mode,
            iot_app_data_optical_current_att);
         
        iot_app_optical_peak_gain_clear();

        iot_app_optical_peak_ctrl.running = 0U;        //== 关闭运行

        iot_app_optical_peak_ctrl.state =              //== 状态机恢复
            IOT_APP_OPTICAL_PEAK_STATE_IDLE;

        iot_app_data_peak_reduction_flag = 0U;         //== 包和消除关闭

        iot_app_data_peak_reduction_finish_flag = 0U;  //== 完成flag清除

        IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_STOP();  //== 暂停事件
        
        iot_app_data_flash_store();
        return;
    }

    /*
     * 新一轮饱和消除必须从原始固定映射开始。
     * 否则上一轮残留的增益会参与本轮 fast_lux 闭环，
     * 使 target / final 的新系数计算失真。
     */
    iot_app_optical_peak_gain_clear();

     /*
     * 饱和消除功能的对象初始化
     */
    memset((uint8_t *)&iot_app_optical_peak_ctrl,
           0,
           sizeof(iot_app_optical_peak_ctrl));

    iot_app_optical_peak_ctrl.running = 1U;   //== 运行中

    iot_app_optical_peak_ctrl.mode =
        iot_app_data_optical_current_mode;    //== 记录当前功率模式
        
    iot_app_optical_peak_ctrl.pre_att =         //== 当前att记录，iot_app_data_optical_auto_adjust_att
        iot_app_optical_peak_limit_att(
            iot_app_data_optical_auto_adjust_att);

    iot_app_optical_peak_ctrl.current_att =   //== 当前att记录，iot_app_data_optical_auto_adjust_att
        iot_app_optical_peak_limit_att(
            iot_app_data_optical_auto_adjust_att);

    iot_app_optical_peak_ctrl.best_att =      //== 最佳att记录为当前att
        iot_app_optical_peak_ctrl.current_att;

    iot_app_optical_peak_ctrl.best_error = 0xffffU;   //== 错误

    iot_app_optical_peak_ctrl.lux_tolerance =
        iot_app_optical_peak_get_lux_tolerance();     //== 达到目标容差获取

    iot_app_optical_peak_ctrl.saturation_lux =        //== 饱和余量
        iot_app_optical_peak_get_saturation_lux();

    iot_app_optical_peak_ctrl.target_lux =            //== 目标光强
        iot_app_optical_peak_get_target_lux();

    iot_app_data_peak_reduction_last_att = iot_app_optical_peak_ctrl.current_att;   //== 记录进入前的当前att，单纯记录，测试用，不参与实际工作过程

    iot_app_data_peak_reduction_flag = 1U;             //== 运行饱和，在按键按下的地方也会打开一次，此处可以去掉
                                                            
    iot_app_data_peak_reduction_finish_flag = 0U;      //== 清除完成flag，初始化

    /*
     * 先重新设置一次当前 ATT，
     * 再等待快速光强链路稳定。
     */
    iot_app_optical_peak_apply_att(iot_app_optical_peak_ctrl.current_att);

    IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_START();    //== 打开工作事件
}



/**************************************************************************************************
 * 
 *                                         饱和消除相关END
 * 
 **************************************************************************************************/ 
uint16_t iot_app_optical_process_event(uint8_t task_id, uint16_t events)
{
    (void)task_id; // 显式忽略未引用参数（避免编译器警告）

    // 处理系统消息事件
    if ( events & SYS_EVENT_MSG )
    {
        // 接收消息队列中的消息
        uint8_t* msg_packet = (uint8_t *)osal_msg_receive(iot_app_optical_task_id);
        while ( msg_packet )
        {

            // 释放消息内存
            osal_msg_deallocate((uint8_t *)msg_packet);

            // 接收下一条消息
            msg_packet = (uint8_t *)osal_msg_receive(iot_app_optical_task_id);
        }

        // 返回未处理的事件（清除已处理的SYS_EVENT_MSG）
        return (events ^ SYS_EVENT_MSG);
    }

    
      // 饱和消除调整
    if(events & IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_EVT)
    {
        iot_app_optical_peak_reduction_process();     
        
        return (events ^ IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_EVT);
    }
    // 丢弃未知事件
    return 0;
}

void iot_app_optical_poll(void)
{
    if (iot_app_data_optical_current_att_backup != iot_app_data_optical_auto_adjust_att)
    {
        iot_app_data_optical_current_att_backup = iot_app_data_optical_auto_adjust_att;
        iot_app_optical_set_att(iot_app_data_optical_current_mode, iot_app_data_optical_auto_adjust_att);
    }
}

void iot_app_optical_init(uint8_t task_id)
{
    iot_app_optical_task_id = task_id;

    //-- 定时器通道控制IO时需要再次初始化
    IOT_APP_OPTICAL_TRANMIT_INIT();
    IOT_APP_OPTICAL_TRANMIT_HI_OFF();
    IOT_APP_OPTICAL_TRANMIT_LOW_ON();
    
    //-- 定时器通道控制IO时需要再次初始化
    IOT_APP_OPTICAL_INPUT_SWITCH_TO_VDD_INIT();
    IOT_APP_OPTICAL_INPUT_SWITCH_TO_VDD_OFF();
    IOT_APP_OPTICAL_INPUT_SWITCH_TO_VDD_ON();
    
    //-- 定时器通道控制IO时需要再次初始化
    IOT_APP_OPTICAL_ATT_INIT();
    IOT_APP_OPTICAL_ATT_HI();
    IOT_APP_OPTICAL_ATT_LOW();

    HAL_NPN_OUT_INIT();

    iot_app_optical_adc_init();
    iot_app_optical_timer_init_att_pwm();

    #if 1
    iot_app_optical_timer_init_att_period();
    #else
    iot_app_optical_timer1_pwm_init();
    #endif

    #ifdef _IOT_APP_COMMON_DATA_H
    iot_app_data_flash_restore();                               // 初始化存储内容
    #endif
    iot_app_optical_set_mode(0, iot_app_data_optical_current_mode);

    //-- only for test
    #ifdef IOT_APP_OPTICAL_TEST_IO_PIN
    IOT_APP_OPTICAL_TEST_IO_INIT();
    IOT_APP_OPTICAL_TEST_IO_OFF();
    #endif
    
    HalKeyCallbackRegister(iot_app_optical_key_callback);

//    // 初始化环境光结构体
//    ambient_info.period_T = 0;
//    ambient_info.ref_level_Vdc = 0;
//    ambient_info.interfered = 0;
//    anti_int_state = ANTI_INT_STATE_IDLE;

//    IOT_APP_OPTICAL_EVENT_ANTI_INTERFERENCE_PERIOD_START();     // 启动周期性抗干扰检测
}


/*************************************************-*************************************************
*                                                END
**************************************************-*****************^******************************/
#ifdef __cplusplus
}
#endif
#endif 

