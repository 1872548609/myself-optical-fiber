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

// MEGA模式的零点值
#define IOT_APP_OPTICAL_MEGA_ATT_LUX_VALUE_ZERO                     0
//#define IOT_APP_OPTICAL_MEGA_ATT_LUX_VALUE_ZERO                     1000
//#define IOT_APP_OPTICAL_MEGA_ATT_LUX_VALUE_ZERO                     2000

#define IOT_APP_OPTICAL_MEGA_ATT_ADC_VALUE_MIN                      7
#define IOT_APP_OPTICAL_MEGA_ATT_ADC_VALUE_MAX                      300      //==100
#define IOT_APP_OPTICAL_MEGA_ATT_LUX_VALUE_MIN                      0
//#define IOT_APP_OPTICAL_MEGA_ATT_LUX_VALUE_MAX                      9999
// 不同零点值对应的MEGA模式的最大光强值
#define IOT_APP_OPTICAL_MEGA_ATT_LUX_VALUE_MAX                      9999 + IOT_APP_OPTICAL_MEGA_ATT_LUX_VALUE_ZERO
#define IOT_APP_OPTICAL_MEGA_ATT_ADC_NOISE_VALUE                    15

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
#define IOT_APP_OPTICAL_HSP_ATT_ADC_VALUE_MAX                       950  //== 950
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

#define IOT_APP_OPTICAL_FIRST_ORDER_FILTER_ALPHA                    5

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
uint16_t iot_app_optical_adc_read_vdd_count = 0;
uint16_t iot_app_optical_adc_interrupt_count = 0;
int16_t  iot_app_optical_adc_delta_min_data[IOT_APP_OPTICAL_ADC_DELTA_MIN_DATA_BUF_SIZE] = {0};
uint8_t  iot_app_optical_adc_delta_min_data_index = 0;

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


uint8_t  adjust_match_count = 0;
uint8_t  adjust_total_count = 0;

uint32_t iot_app_optical_peak_reduction_lux = 0;            // 记录iot_app_optical_peak_reduction_att下的光强值

/*************************************************
 * 滤波+光强转换
 *************************************************/
uint32_t Optical_ADC_To_Lux(uint32_t adc)
{
    uint32_t lux = 0;

    switch(iot_app_data_optical_current_mode)
    {
        case IOT_APP_OPTICAL_MODE_MEGA:
        {
            //== adc有效范围大约 7~300
            if (adc <= 30)                 lux = adc * 8;                           // 0~240
            else if (adc <= 80)           lux = 30 * 8 + (adc - 30) * 16;          // 240~1040
            else if (adc <= 160)          lux = 30 * 8 + 50 * 16 + (adc - 80) * 32;// 1040~3600
            else if (adc <= 230)          lux = 30 * 8 + 50 * 16 + 80 * 32 + (adc - 160) * 42;
            else                          lux = 30 * 8 + 50 * 16 + 80 * 32 + 70 * 42 + (adc - 230) * 58;

            if (lux > 9999) lux = 9999;
        } break;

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
#define WINDOW_SIZE 10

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
 * 设计目的：
 * 1. iot_app_optical_trigger_lux：快速光强，用于输出判断，不走慢显示滤波
 * 2. iot_app_data_optical_current_lux：显示光强，走显示用慢跟随，避免1 ADC抖动导致数码管大跳动
 * 3. ADC映射上下限不变，仍然保持原来的 0~9999 / 0~8000 / 0~4000 范围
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
 * 快速光强：输出判断使用它。
 * 注意：不要拿它直接显示，否则显示仍会跳。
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
     * MEGA 零点偏移，保留你原来的逻辑。
     */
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

//== 平滑消抖
static uint32_t optical_display_adc_smooth(uint32_t new_adc)
{
    int32_t diff;
    uint32_t abs_diff;
    uint32_t step;
    iot_app_optical_adc_to_lux_t *table;

    table = &iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode];

    /*
     * 第一次进入，或者模式切换，直接同步。
     * 避免上一个模式的滤波值污染当前模式。
     */
    if ((!optical_display_adc_init) ||
        (optical_display_mode_backup != iot_app_data_optical_current_mode))
    {
        optical_display_adc_init = 1;
        optical_display_mode_backup = iot_app_data_optical_current_mode;
        optical_display_delta_adc = new_adc;
        return optical_display_delta_adc;
    }

    /*
     * 端点直接跟随，保证显示范围仍然能到 min/max。
     */
    if ((new_adc == 0U) || (new_adc >= table->adc_max))
    {
        optical_display_delta_adc = new_adc;
        return optical_display_delta_adc;
    }

    diff = (int32_t)new_adc - (int32_t)optical_display_delta_adc;
    abs_diff = optical_abs_diff_u32(new_adc, optical_display_delta_adc);

    /*
     * 小抖动直接吃掉。
     */
    if (abs_diff <= OPTICAL_DISPLAY_ADC_DEADBAND)
    {
        return optical_display_delta_adc;
    }

    /*
     * 大变化快速跟随，小变化慢速跟随。
     */
    if (abs_diff >= OPTICAL_DISPLAY_ADC_FAST_BAND)
    {
        step = (abs_diff + 1U) >> 1;       // 大变化每次跟随 1/2
    }
    else
    {
        abs_diff -= OPTICAL_DISPLAY_ADC_DEADBAND;
        step = (abs_diff + OPTICAL_DISPLAY_ADC_SLOW_DIV - 1U) / OPTICAL_DISPLAY_ADC_SLOW_DIV;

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

static void optical_update_lux_from_delta_adc(uint32_t delta_adc)
{
    uint32_t display_adc;
    uint16_t fast_lux;
    uint16_t display_lux;

    /*
     * 快速光强：用于输出判断。
     */
    fast_lux = optical_delta_adc_to_lux_raw(delta_adc);
    iot_app_optical_trigger_lux = optical_lux_limit_and_offset(fast_lux);

    /*
     * 慢速光强：用于数码管显示。
     */
    display_adc = optical_display_adc_smooth(delta_adc);
    display_lux = optical_delta_adc_to_lux_raw(display_adc);
    iot_app_data_optical_current_lux = optical_lux_limit_and_offset(display_lux);
}

//== io输出控制
static void optical_output_set(uint8_t output_on)
{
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

//== 阈值判断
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

    if (!iot_app_data_animation)
    {
        threshold_on_count = 0;
        threshold_off_count = 0;
        return;
    }

    judge_lux = iot_app_optical_trigger_lux;
    hys = optical_get_output_hys_lux();

    /*
     * 第一次进入时，同步当前状态，避免刚上电误计数。
     */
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
 

//// 非信号期参数，调整以避免残光误差和闪烁
//#define ANTI_INT_RESIDUAL_DELAY_MS      3       // 残光衰减等待时间 (ms)，避免关闭发射后残留光影响采样
//#define NON_SIGNAL_SAMPLE_COUNT         32      // 非信号期采样点数，用于解算周期T和参考电平V_dc
//#define NON_SIGNAL_SAMPLE_INTERVAL_MS   1       // 每个采样点间隔 (ms)，控制采样频率，避免总时长过长导致闪烁

//// 信号修正和比对参数
//#define IOT_APP_OPTICAL_SAMPLE_COUNT    3       // 信号期采样点数，多个电压比对
//#define IOT_APP_OPTICAL_V_TH            2500    // 预设阈值 V_th (mV)
//#define IOT_APP_OPTICAL_N_OFFSET        1       // 偏移周期数 N ,正整数，默认1

//// 环境光结构，存储环境光参数的结构体
//typedef struct {
//    uint16_t period_T;       // 环境光周期 (us)
//    uint16_t ref_level_Vdc;  // 参考电平 (mV)
//    uint8_t  interfered;     // 是否干扰 (1=是)
//} iot_app_optical_ambient_t;

//// 状态机枚举，用于管理抗干扰检测的异步状态机
//typedef enum {
//    ANTI_INT_STATE_IDLE,              // 空闲状态，检测未开始
//    ANTI_INT_STATE_WAIT_RESIDUAL,     // 等残光衰减状态，关闭发射后等待残光消失
//    ANTI_INT_STATE_SAMPLING_NON_SIG,  // 非信号期采样状态，正在采集环境光数据
//    ANTI_INT_STATE_FINISHED_NON_SIG,  // 非信号期完成，恢复发射状态
//    ANTI_INT_STATE_CORRECT_SIGNAL     // 信号修正阶段
//} anti_interference_state_t;

//iot_app_optical_ambient_t ambient_info = {0};                       // 环境光信息结构体
//uint16_t corrected_adc[IOT_APP_OPTICAL_SAMPLE_COUNT] = {0};         // 修正后信号数组，存储V_r值
//uint8_t iot_app_data_optical_detection_result = 0;                  // 检测结果 (1=物体存在)
//anti_interference_state_t anti_int_state = ANTI_INT_STATE_IDLE;     // 状态机初始化为空闲状态
//int8_t saved_att_before_anti_int = 0;                               // 保存进入检测前ATT值
//uint8_t non_sig_sample_index = 0;                                   // 非信号期采样索引
//uint16_t non_signal_adc[NON_SIGNAL_SAMPLE_COUNT] = {0};             // 非信号期采样缓冲数组

//uint8_t signal_sample_index = 0;                                    // 信号修正阶段采样索引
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
            uint32_t current_data = IOT_APP_OPTICAL_ADC_VALUE();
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

                if (iot_app_data_optical_delta_adc_value > iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].adc_max)
                {
                    iot_app_data_optical_current_lux = iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].lux_max;
                }
                else if (iot_app_data_optical_delta_adc_value < iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].adc_min)
                {
                    iot_app_data_optical_current_lux = iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].lux_min;
                }
                else
                {
                    //== 线性映射
                    uint32_t raw_lux = Optical_ADC_To_Lux(iot_app_data_optical_delta_adc_value);

                     //== 噪声死区
                    if (abs((int32_t)raw_lux - (int32_t)iot_app_data_optical_current_lux) >= 10)
                    {
                        iot_app_data_optical_current_lux = raw_lux;
                    }
                }

                if (iot_app_data_optical_current_lux > iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].lux_max)
                {
                    iot_app_data_optical_current_lux = iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].lux_max;
                }
                else if (iot_app_data_optical_current_lux < iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].lux_min)
                {
                    iot_app_data_optical_current_lux = iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].lux_min;
                }

                /*
                 * MEGA 模式零点偏移，沿用原逻辑。
                 */
                if (iot_app_data_optical_current_mode == IOT_APP_OPTICAL_MODE_MEGA && IOT_APP_OPTICAL_MEGA_ATT_LUX_VALUE_ZERO)
                {
                    int32_t adjusted_lux;

                    adjusted_lux = (int32_t)iot_app_data_optical_current_lux - IOT_APP_OPTICAL_MEGA_ATT_LUX_VALUE_ZERO;

                    if (adjusted_lux < iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].lux_min)
                    {
                        adjusted_lux = iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].lux_min;
                    }
                    else if (adjusted_lux > iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].lux_max)
                    {
                        adjusted_lux = iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].lux_max;
                    }

                    iot_app_data_optical_current_lux = (uint16_t)adjusted_lux;
                }
            }


            /*
             * 4. 阈值判断 + 输出控制
             */
            const uint8_t threshold_count = 5;

            static uint8_t threshold_on_count = 0;
            static uint8_t threshold_off_count = 0;
            static bool threshold_last_flag = false;

            if (iot_app_data_animation)
            {
                static uint8_t first_check_flag = 1;

                if (first_check_flag)
                {
                    first_check_flag = 0;

                    if (iot_app_display_stg_fun_dtec_flag)
                    {
                        if ((iot_app_data_optical_current_lux > iot_app_display_area_detection_low_value) &&
                            (iot_app_data_optical_current_lux < iot_app_display_area_detection_high_value))
                        {
                            threshold_last_flag = true;
                        }
                    }
                    else
                    {
                        if (iot_app_data_optical_current_lux > iot_app_data_optical_lux_threshold_value)
                        {
                            threshold_last_flag = true;
                        }
                    }
                }

                if (iot_app_display_stg_fun_dtec_flag)
                {
                    /*
                     * 区间检测模式：在 low 和 high 之间算 ON。
                     */
                    if ((iot_app_data_optical_current_lux > iot_app_display_area_detection_low_value) &&
                        (iot_app_data_optical_current_lux < iot_app_display_area_detection_high_value))
                    {
                        threshold_off_count = 0;

                        if (threshold_on_count < 255)
                        {
                            threshold_on_count++;
                        }

                        if (threshold_on_count > threshold_count)
                        {
                            if (!threshold_last_flag && iot_app_data_stg_disp_acct_flag)
                            {
                                if (!(++iot_app_data_optical_stg_disp_acct_count % 10000))
                                {
                                    iot_app_data_optical_stg_disp_acct_count = 1;
                                }
                            }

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

                            threshold_last_flag = true;
                        }
                    }
                    else
                    {
                        threshold_on_count = 0;

                        if (threshold_off_count < 255)
                        {
                            threshold_off_count++;
                        }

                        if (threshold_off_count > threshold_count)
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

                            threshold_last_flag = false;
                        }
                    }
                }
                else
                {
                    /*
                     * 单阈值模式：大于设定阈值算 ON。
                     */
                    if (iot_app_data_optical_current_lux > iot_app_data_optical_lux_threshold_value)
                    {
                        threshold_off_count = 0;

                        if (threshold_on_count < 255)
                        {
                            threshold_on_count++;
                        }

                        if (threshold_on_count > threshold_count)
                        {
                            if (!threshold_last_flag && iot_app_data_stg_disp_acct_flag)
                            {
                                if (!(++iot_app_data_optical_stg_disp_acct_count % 10000))
                                {
                                    iot_app_data_optical_stg_disp_acct_count = 1;
                                }
                            }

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

                            threshold_last_flag = true;
                        }
                    }
                    else
                    {
                        threshold_on_count = 0;

                        if (threshold_off_count < 255)
                        {
                            threshold_off_count++;
                        }

                        if (threshold_off_count > threshold_count)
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

                            threshold_last_flag = false;
                        }
                    }
                }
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

                    if (iot_app_data_optical_delta_adc_value > iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].adc_max)
                    {
                        iot_app_data_optical_current_lux = iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].lux_max;
                    }
                    else if (iot_app_data_optical_delta_adc_value < iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].adc_min)
                    {
                        iot_app_data_optical_current_lux = iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].lux_min;
                    }
                    else
                    {
                        //== 线性映射
                        uint32_t raw_lux = Optical_ADC_To_Lux(iot_app_data_optical_delta_adc_value);

                         //== 噪声死区
                        if (abs((int32_t)raw_lux - (int32_t)iot_app_data_optical_current_lux) >= 10)
                        {
                            iot_app_data_optical_current_lux = raw_lux;
                        }
                    }

                    if (iot_app_data_optical_current_lux > iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].lux_max)
                    {
                        iot_app_data_optical_current_lux = iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].lux_max;
                    }
                    else if (iot_app_data_optical_current_lux < iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].lux_min)
                    {
                        iot_app_data_optical_current_lux = iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].lux_min;
                    }
                 }

                /*
                 * MEGA 模式零点偏移，沿用原逻辑。
                 */
                if (iot_app_data_optical_current_mode == IOT_APP_OPTICAL_MODE_MEGA && IOT_APP_OPTICAL_MEGA_ATT_LUX_VALUE_ZERO)
                {
                    int32_t adjusted_lux;

                    adjusted_lux = (int32_t)iot_app_data_optical_current_lux - IOT_APP_OPTICAL_MEGA_ATT_LUX_VALUE_ZERO;

                    if (adjusted_lux < iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].lux_min)
                    {
                        adjusted_lux = iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].lux_min;
                    }
                    else if (adjusted_lux > iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].lux_max)
                    {
                        adjusted_lux = iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].lux_max;
                    }

                    iot_app_data_optical_current_lux = (uint16_t)adjusted_lux;
                }

                /*
                 * 4. 阈值判断 + 输出控制
                 */
                const uint8_t threshold_count = 5;

                static uint8_t threshold_on_count = 0;
                static uint8_t threshold_off_count = 0;
                static bool threshold_last_flag = false;

                if (iot_app_data_animation)
                {
                    static uint8_t first_check_flag = 1;

                    if (first_check_flag)
                    {
                        first_check_flag = 0;

                        if (iot_app_display_stg_fun_dtec_flag)
                        {
                            if ((iot_app_data_optical_current_lux > iot_app_display_area_detection_low_value) &&
                                (iot_app_data_optical_current_lux < iot_app_display_area_detection_high_value))
                            {
                                threshold_last_flag = true;
                            }
                        }
                        else
                        {
                            if (iot_app_data_optical_current_lux > iot_app_data_optical_lux_threshold_value)
                            {
                                threshold_last_flag = true;
                            }
                        }
                    }

                    if (iot_app_display_stg_fun_dtec_flag)
                    {
                        /*
                         * 区间检测模式：在 low 和 high 之间算 ON。
                         */
                        if ((iot_app_data_optical_current_lux > iot_app_display_area_detection_low_value) &&
                            (iot_app_data_optical_current_lux < iot_app_display_area_detection_high_value))
                        {
                            threshold_off_count = 0;

                            if (threshold_on_count < 255)
                            {
                                threshold_on_count++;
                            }

                            if (threshold_on_count > threshold_count)
                            {
                                if (!threshold_last_flag && iot_app_data_stg_disp_acct_flag)
                                {
                                    if (!(++iot_app_data_optical_stg_disp_acct_count % 10000))
                                    {
                                        iot_app_data_optical_stg_disp_acct_count = 1;
                                    }
                                }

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

                                threshold_last_flag = true;
                            }
                        }
                        else
                        {
                            threshold_on_count = 0;

                            if (threshold_off_count < 255)
                            {
                                threshold_off_count++;
                            }

                            if (threshold_off_count > threshold_count)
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

                                threshold_last_flag = false;
                            }
                        }
                    }
                    else
                    {
                        /*
                         * 单阈值模式：大于设定阈值算 ON。
                         */
                        if (iot_app_data_optical_current_lux > iot_app_data_optical_lux_threshold_value)
                        {
                            threshold_off_count = 0;

                            if (threshold_on_count < 255)
                            {
                                threshold_on_count++;
                            }

                            if (threshold_on_count > threshold_count)
                            {
                                if (!threshold_last_flag && iot_app_data_stg_disp_acct_flag)
                                {
                                    if (!(++iot_app_data_optical_stg_disp_acct_count % 10000))
                                    {
                                        iot_app_data_optical_stg_disp_acct_count = 1;
                                    }
                                }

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

                                threshold_last_flag = true;
                            }
                        }
                        else
                        {
                            threshold_on_count = 0;

                            if (threshold_off_count < 255)
                            {
                                threshold_off_count++;
                            }

                            if (threshold_off_count > threshold_count)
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

                                threshold_last_flag = false;
                            }
                        }
                    }
                }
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
//    //-- channel 1设置的时间为channel 3前面一点，就是LED发光后的一定的时间去读取ADC的值，仅作为触发ADC，没实际控制IO
//    if (IOT_APP_OPTICAL_TIMER_ATT_PERIOD_CHANNEL_1_INTERRUPT())
//    {
//        IOT_APP_OPTICAL_TIMER_ATT_PERIOD_CHANNEL_1_INTERRUPT_CLEAR();
//        
//        //memset((uint8_t*)&iot_app_optical_adc_data, 0xff, sizeof(iot_app_optical_adc_data));
//        //IOT_APP_OPTICAL_TEST_IO_OFF();
//        //IOT_APP_OPTICAL_ADC_START();
//    }

    if (IOT_APP_OPTICAL_TIMER_ATT_PERIOD_UPDATE_INTERRUPT())
    {
        //-- channel 2和channel 3比较点输出高，周期点输出低，也就是一个周期里面前半段为低电平
        
        IOT_APP_OPTICAL_TIMER_ATT_PERIOD_UPDATE_INTERRUPT_CLEAR();
        
        iot_app_optical_timer3_period_count++;
        if (iot_app_optical_timer3_period_count == IOT_APP_OPTICAL_SHORT_PERIOD_START_COUNT)
        {
//            if (iot_app_optical_adc_data_index == 3 &&
//                iot_app_optical_adc_interrupt_count == 3 &&
//                iot_app_optical_adc_read_vdd_count == 1)
//            {
//                
//            }  
            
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

//    //-- PA7 channel 2 for switch ADC to connect VDD, compare to output HI
//    if (IOT_APP_OPTICAL_TIMER_ATT_PERIOD_CHANNEL_2_INTERRUPT())
//    {
//        IOT_APP_OPTICAL_TIMER_ATT_PERIOD_CHANNEL_2_INTERRUPT_CLEAR();
//        
//    }

//    //-- PB0 channel 3 for open LED transmit, compare to output HI
//    if (IOT_APP_OPTICAL_TIMER_ATT_PERIOD_CHANNEL_3_INTERRUPT())
//    {
//        IOT_APP_OPTICAL_TIMER_ATT_PERIOD_CHANNEL_3_INTERRUPT_CLEAR();
//        
//       
//    }

//    //-- channel 4设置的时间为channel 3后面一点，就是当PA7控制ADC连接到VDD后一定的时间去读取VDD的ADC的值，仅作为触发ADC，没实际控制IO
//    if (IOT_APP_OPTICAL_TIMER_ATT_PERIOD_CHANNEL_4_INTERRUPT())
//    {
//        IOT_APP_OPTICAL_TIMER_ATT_PERIOD_CHANNEL_4_INTERRUPT_CLEAR();

//        if (iot_app_optical_timer3_period_count == IOT_APP_OPTICAL_LONG_PERIOD_START_COUNT)
//        {
//            iot_app_optical_adc_read_vdd_count++;
//        }
//    }
}




//void iot_app_optical_timer1_pwm_init(void)
//{
//    GPIO_Config_T  GPIO_ConfigStruct;
//    TMR_TimeBase_T TMR_TimeBaseStruct;
//    TMR_OCConfig_T OCcongigStruct;
//    
//    /* Enable Clock */
//    RCM_EnableAHBPeriphClock(RCM_AHB_PERIPH_GPIOA);
//    RCM_EnableAHBPeriphClock(RCM_AHB_PERIPH_GPIOB);
//    RCM_EnableAPB2PeriphClock(RCM_APB2_PERIPH_SYSCFG);
//    RCM_EnableAPB2PeriphClock(RCM_APB2_PERIPH_TMR1);

//    /* Config PA7 for timer1 channel1 output PWM for connect adc to VDD*/
//    GPIO_ConfigPinAF(GPIOA, GPIO_PIN_SOURCE_7, GPIO_AF_PIN1);
//    GPIO_ConfigStruct.mode    = GPIO_MODE_AF;
//    GPIO_ConfigStruct.outtype = GPIO_OUT_TYPE_PP;
//    GPIO_ConfigStruct.pin     = GPIO_PIN_7;
//    GPIO_ConfigStruct.pupd    = GPIO_PUPD_NO;
//    GPIO_ConfigStruct.speed   = GPIO_SPEED_50MHz;
//    GPIO_Config(GPIOA, &GPIO_ConfigStruct);

//    /* Config PB0 for timer1 channel2 output PWM for open LED to transmit*/
//    GPIO_ConfigPinAF(GPIOB, GPIO_PIN_SOURCE_0, GPIO_AF_PIN2);
//    GPIO_ConfigStruct.mode    = GPIO_MODE_AF;
//    GPIO_ConfigStruct.outtype = GPIO_OUT_TYPE_PP;
//    GPIO_ConfigStruct.pin     = GPIO_PIN_0;
//    GPIO_ConfigStruct.pupd    = GPIO_PUPD_NO;
//    GPIO_ConfigStruct.speed   = GPIO_SPEED_50MHz;
//    GPIO_Config(GPIOB, &GPIO_ConfigStruct);

//    

//    /* config TMR3 */
//    TMR_TimeBaseStruct.clockDivision = TMR_CKD_DIV1;                            /* Set clockDivision = 1 */
//    TMR_TimeBaseStruct.counterMode = TMR_COUNTER_MODE_UP;                       /* Up-counter */
//    TMR_TimeBaseStruct.div = 0;                                                 /* Set divider = 0, So TMR1 clock freq = 48MHZ, count 1 means 0.02us */
//    TMR_TimeBaseStruct.period = IOT_APP_OPTICAL_ATT_PERIOD_VALUE_25US;          /* Set period 100us, 100us / (1/48) = 4800 */
//    TMR_TimeBaseStruct.repetitionCounter = 0;                                   /* Repetition counter = 0x0 */
//    TMR_ConfigTimeBase(TMR1, &TMR_TimeBaseStruct);

//    
//    /* Config PA7 for timer1 channel1 output PWM for connect adc to VDD*/
//    OCcongigStruct.OC_Mode =  TMR_OC_MODE_PWM1;                     /* PWM1 mode */
//    OCcongigStruct.OC_OutputState = TMR_OUTPUT_STATE_ENABLE;        /* Enable CH1 ouput */
//    OCcongigStruct.OC_Polarity  = TMR_OC_POLARITY_LOW;              /* CH1 polarity is high */
//    //OCcongigStruct.OC_NPolarity = TMR_OC_POLARITY_LOW;
//    OCcongigStruct.Pulse = 240;                                     /* Set compare value, 240 -> 5us */
//    TMR_OC1Config(TMR1, &OCcongigStruct);
//    TMR_OC1PreloadConfig(TMR1, TMR_OC_PRELOAD_DISABLE);


//    /* Config PB0 for timer1 channel2 output PWM for open LED to transmit*/
//    OCcongigStruct.OC_Mode =  TMR_OC_MODE_PWM1;                     /* PWM1 mode */

//    //OCcongigStruct.OC_OutputState = TMR_OUTPUT_STATE_ENABLE;      /* Enable CH2 ouput */
//    //OCcongigStruct.OC_Idlestate  = TMR_OCIDLESTATE_RESET;         /* Idle State is reset */
//    //OCcongigStruct.OC_Polarity  = TMR_OC_POLARITY_LOW;            /* CH2  polarity is low */

//    OCcongigStruct.OC_OutputNState = TMR_OUTPUT_NSTATE_ENABLE;      /* Enable CH2N ouput */
//    OCcongigStruct.OC_NIdlestate = TMR_OCNIDLESTATE_SET;            /* CH2N NIdle State is set */
//    OCcongigStruct.OC_NPolarity = TMR_OC_NPOLARITY_HIGH;            /* CH2N polarity is low */
//    OCcongigStruct.Pulse = 240;                                     /* Set compare value, 240 -> 5us */
//    TMR_OC2Config(TMR1, &OCcongigStruct);
//    TMR_OC2PreloadConfig(TMR1, TMR_OC_PRELOAD_DISABLE);


//    /* Configure timer1 channel3 for read signal adc value*/
//    OCcongigStruct.OC_Mode =  TMR_OC_MODE_PWM1;                     /* PWM1 mode */
//    OCcongigStruct.OC_OutputState = TMR_OUTPUT_STATE_ENABLE;        /* Enable CH3 ouput */
//    OCcongigStruct.OC_Polarity  = TMR_OC_POLARITY_LOW;              /* CH1  polarity is high */
//    OCcongigStruct.Pulse = 480;                                     /* Set compare value, 120 -> 2.5us */
//    TMR_OC3Config(TMR1, &OCcongigStruct);
//    TMR_OC3PreloadConfig(TMR1, TMR_OC_PRELOAD_DISABLE);



//    /* Configure channel4 for read VDD adc value*/
//    OCcongigStruct.OC_Mode =  TMR_OC_MODE_PWM1;                     /* PWM1 mode */
//    OCcongigStruct.OC_OutputState = TMR_OUTPUT_STATE_ENABLE;        /* Enable CH3 ouput */
//    OCcongigStruct.OC_Polarity  = TMR_OC_POLARITY_LOW;              /* CH4  polarity is high */
//    OCcongigStruct.Pulse = 20;                                     /* Set compare value, 480 -> 10us */
//    TMR_OC4Config(TMR1, &OCcongigStruct);
//    TMR_OC4PreloadConfig(TMR1, TMR_OC_PRELOAD_DISABLE);

//    TMR_EnableMasterSlaveMode(TMR1);
//    TMR_SelectOutputTrigger(TMR1, TMR_TRGOSOURCE_UPDATE);

//    /* Enable PWM output */
//    TMR_EnablePWMOutputs(TMR1);

//    /* Timer1 Commutation Interrupt */
//    TMR_ClearStatusFlag(TMR1, TMR_INT_UPDATE|TMR_INT_CH1|TMR_INT_CH2|TMR_INT_CH3|TMR_INT_CH4);   //清除产生更新事件的标志位
//    TMR_EnableInterrupt(TMR1, TMR_INT_UPDATE|TMR_INT_CH1|TMR_INT_CH2|TMR_INT_CH3|TMR_INT_CH4);
//    NVIC_EnableIRQ(TMR1_CC_IRQn);
//    NVIC_EnableIRQRequest(TMR1_CC_IRQn, 1);                    //-- 设置中断优先级，数字越大优先级越低
//    
//    /* Enable TMR1 */
//    TMR_Enable(TMR1);
//}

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
//        TMR_EnableInterrupt(TMR3, TMR_INT_UPDATE|TMR_INT_CH1|TMR_INT_CH2|TMR_INT_CH3|TMR_INT_CH4);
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


void iot_app_optical_set_att(uint8_t mode, int8 value)
{
    if (value >= 0)
    {
        if (mode == IOT_APP_OPTICAL_MODE_HIGH_SPEED)
        {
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
            iot_app_optical_timer14_pwm_cc_value = IOT_APP_OPTICAL_HSP_ATT_PWM_CC1_VALUE_MAX;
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
        ADC_ConfigChannel(ADC_CHANNEL_9, ADC_SAMPLE_TIME_55_5);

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
        
        // MEGA键处理
        if (click_keys & HAL_KEY_PRESET)
        {
            adjust_total_count = 0;
            IOT_APP_OPTICAL_EVENT_AUTO_ADJUST_RELOAD();
        }
    }
    
    return scan_flag;
}

//// 启动抗干扰检测过程
//void iot_app_optical_detect_interference(void)
//{
//    // 检查当前状态，如果不是空闲，则返回避免重复启动
//    if (anti_int_state != ANTI_INT_STATE_IDLE)
//    {
//        return;  // 正在检测中
//    }

//    saved_att_before_anti_int = iot_app_data_optical_auto_adjust_att;           // 保存原有ATT值
//    iot_app_optical_set_att(iot_app_data_optical_current_mode, -100);           // 设置ATT为-100，关闭发射

//    anti_int_state = ANTI_INT_STATE_WAIT_RESIDUAL;                              // 更新状态为等待残光衰减
//    non_sig_sample_index = 0;                                                   // 重置采样索引
//    memset(non_signal_adc, 0, sizeof(non_signal_adc));                          // 清空采样缓冲数组

//    // 启动残光衰减延时
//    IOT_APP_OPTICAL_EVENT_NON_SIGNAL_DELAY_START(ANTI_INT_RESIDUAL_DELAY_MS);
//}

//// 信号修正函数
//void iot_app_optical_correct_signal(void)
//{
//    // 从原有ADC缓冲取值作为V
//    for (signal_sample_index = 0; signal_sample_index < IOT_APP_OPTICAL_SAMPLE_COUNT; signal_sample_index++)
//    {
//        uint16_t V = iot_app_optical_adc_data[signal_sample_index];  // 当前 V (从原有缓冲取)

//        // 偏移 N=1 周期采样 V'（延时 T us）
//        IOT_APP_OPTICAL_EVENT_NON_SIGNAL_DELAY_START(ambient_info.period_T / 1000);
//    }
//}

// 获取饱和消除目标值
static uint16_t iot_app_optical_get_peak_reduction_target(void)
{
    switch(iot_app_data_optical_current_mode)
    {
        case IOT_APP_OPTICAL_MODE_FINE:
        case IOT_APP_OPTICAL_MODE_HIGH_SPEED:
            return 2000;                        // 目标值2000，范围1650-2350
        case IOT_APP_OPTICAL_MODE_SUPER:
            return 4000;                        // 目标值4000，范围3500-4500
        case IOT_APP_OPTICAL_MODE_MEGA:
            return 5000;                        // 目标值5000，范围4400-5600
        default:
            return 4000;
    }
}

// 获取饱和消除容差
static uint16_t iot_app_optical_get_peak_reduction_tolerance(void)
{
    switch(iot_app_data_optical_current_mode)
    {
        case IOT_APP_OPTICAL_MODE_FINE:
        case IOT_APP_OPTICAL_MODE_HIGH_SPEED:
            return 350;                         // ±350
        case IOT_APP_OPTICAL_MODE_SUPER:
            return 500;                         // ±500
        case IOT_APP_OPTICAL_MODE_MEGA:
            return 600;                         // ±600
        default:
            return 500;
    }
}

//// 饱和消除状态结构体
//typedef struct
//{
//    uint8_t enabled;                   // 饱和消除是否启用
//    uint16_t offset_value;          // 饱和消除偏移量
//    uint16_t stable_lux;            // 稳定时的光强值(用于检测移动)
//    uint16_t last_raw_lux;          // 上次原始光强值
//    uint8_t move_count;             // 移动计数器
//    uint16_t target_value;          // 目标值
//    uint16_t tolerance;             // 容差范围
//    uint8_t original_att;           // 進入飽和消除前的ATT值
//} iot_app_optical_peak_reduction_t;

//static iot_app_optical_peak_reduction_t peak_reduction =
//{
//    .enabled = 0,
//    .offset_value = 0,
//    .stable_lux = 0,
//    .last_raw_lux = 0,
//    .move_count = 0,
//    .target_value = 0,
//    .tolerance = 0,
//    .original_att = 0
//};

//// 初始化饱和消除机制
//void iot_app_optical_peak_reduction_init(bool enable)
//{
//    if (enable && !peak_reduction.enabled)
//    {
//        // 保存当前的ATT值
//        peak_reduction.original_att = iot_app_data_optical_current_att;
//        // 计算当前模式下的目标值和容差
//        peak_reduction.target_value = iot_app_optical_get_peak_reduction_target();
//        peak_reduction.tolerance = iot_app_optical_get_peak_reduction_tolerance();
        
//        // 设置偏移量，将当前光强值映射到目标值
//        peak_reduction.offset_value = iot_app_data_optical_current_lux - peak_reduction.target_value;
        
//        // 记录稳定光强值(原始值)
//        peak_reduction.stable_lux = iot_app_data_optical_current_lux;
        
//        // 重置移动计数器
//        peak_reduction.move_count = 0;
        
//        // 启用饱和消除
//        peak_reduction.enabled = 1;

//        IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_START();
//    } 
//    else if (!enable && peak_reduction.enabled)
//    {
//        // 禁用饱和消除
//        peak_reduction.enabled = 0;
//        peak_reduction.offset_value = 0;
//        iot_app_data_optical_current_att = peak_reduction.original_att;
//        iot_app_optical_set_att(iot_app_data_optical_current_mode, iot_app_data_optical_current_att);
//        IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_STOP();
//    }
    
//    // 更新全局标志
//    iot_app_data_peak_reduction_flag = peak_reduction.enabled;
//}

//// 检查饱和消除稳定性，判断是否需要重新校准
//uint8_t iot_app_optical_check_peak_reduction_stability(uint16_t raw_lux)
//{
//    if (!peak_reduction.enabled)
//    {
//        return 1;
//    }                                           
    
//    // 检查当前光强与稳定光强的差异
//    int32_t diff = (int32_t)raw_lux - (int32_t)peak_reduction.stable_lux;
//    if (diff < 0) diff = -diff; // 取绝对值
    
//    // 如果差异超过容差范围，增加移动计数
//    if (diff > peak_reduction.tolerance)
//    {
//        peak_reduction.move_count++;
        
//        // 如果移动计数超过阈值，认为物体已移动，需要重新校准
//        if (peak_reduction.move_count > 20)
//        {
//            // 重新计算偏移量
//            peak_reduction.offset_value = raw_lux - peak_reduction.target_value;
//            peak_reduction.stable_lux = raw_lux;
//            peak_reduction.move_count = 0;
            
//            return 0;
//        }
//    } 
//    else
//    {
//        // 差异在容差范围内，重置移动计数
//        peak_reduction.move_count = 0;
//    }
    
//    return 1;
//}

//// 应用饱和消除到原始光强值
//uint16_t iot_app_optical_apply_peak_reduction(uint16_t raw_lux)
//{
//    if (!peak_reduction.enabled)
//    {
//        return raw_lux;
//    }
    
//    int32_t adjusted_lux = (int32_t)raw_lux - (int32_t)peak_reduction.offset_value;
    
//    // 确保不会出现负值
//    if (adjusted_lux < 0)
//    {
//        adjusted_lux = 0;
//    }
    
//    // 检查是否需要重新校准
//    iot_app_optical_check_peak_reduction_stability(raw_lux);
    
//    return (uint16_t)adjusted_lux;
//}

//// 更新饱和消除状态(定时调用)
//void iot_app_optical_peak_reduction_update(void)
//{
//    if (!peak_reduction.enabled)
//    {
//        return;
//    }
    
//    // 定期检查稳定性
//    iot_app_optical_check_peak_reduction_stability(iot_app_data_optical_current_lux);
//}

//// 获取当前饱和消除偏移量
//uint16_t iot_app_optical_get_peak_reduction_offset(void)
//{
//    return peak_reduction.offset_value;
//}

//// 检查饱和消除是否启用
//uint8_t iot_app_optical_is_peak_reduction_enabled(void)
//{
//    return peak_reduction.enabled;
//}

void iot_app_optical_peak_reduction_enable(bool enable)
{
//    iot_app_optical_peak_reduction_init(enable);
    if (enable)
    {
        if (!iot_app_data_peak_reduction_finish_flag)                               // 如果没有完成饱和消除
        {
            // 未完成饱和消除，则记录进入前的ATT值
            iot_app_data_peak_reduction_last_att = iot_app_data_optical_auto_adjust_att;    // 记录当前ATT值
            iot_app_optical_peak_reduction_lux = iot_app_data_optical_current_lux;          // 记录当前光强值
            iot_app_data_optical_current_att = (iot_app_data_optical_auto_adjust_att < 0)?0:iot_app_data_optical_auto_adjust_att;
            iot_app_data_flash_store();
        }
        else
        {
            iot_app_optical_set_mode(0, iot_app_data_optical_current_mode);
        }
        adjust_match_count = 0;
        adjust_total_count = 0;
        IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_START();
    }
    else
    {
        iot_app_data_peak_reduction_finish_flag = 0;                                // 清除饱和消除完成标志
        IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_STOP();
        iot_app_data_optical_auto_adjust_att = iot_app_data_peak_reduction_last_att;    //返回开启前的ATT
        iot_app_data_optical_current_att = (iot_app_data_optical_auto_adjust_att < 0)?0:iot_app_data_optical_auto_adjust_att;
        iot_app_optical_set_mode(0, iot_app_data_optical_current_mode);
        iot_app_data_flash_store();
    }
}

// 自动调整
int iot_app_optical_auto_adjust_intensity(int current_intensity) 
{
    uint8_t  adjust_finish = 0;
    uint32_t target_sta;
    uint16_t tolerance = 0;

    if (iot_app_data_peak_reduction_flag)
    {
        target_sta = iot_app_optical_get_peak_reduction_target();
        tolerance = iot_app_optical_get_peak_reduction_tolerance();
        
        // 死区为容量的一半
        if (abs(current_intensity - (int32)target_sta) <=  (tolerance / 2))
        {
            if (++adjust_match_count > 10)
            {
                adjust_finish = 1;
            }
            return adjust_finish;
        }
        else
        {
            adjust_match_count = 0;
        }
        // 检查是否在允许的误差范围内
        if (abs(current_intensity - (int32)target_sta) <= tolerance)
        {
            if (++adjust_match_count > 10) // 10次匹配就认为完成
            {
                adjust_finish = 1;
            }
        }
        else
        {
            adjust_match_count = 0;
        }
    }
    else 
    {
        target_sta = IOT_APP_OPTICAL_AUTO_ADJUST_INTENSITY_TOLERANCE;
        if (iot_app_data_optical_current_sta > IOT_APP_OPTICAL_AUTO_ADJUST_INTENSITY_TOLERANCE)
        {
            target_sta = iot_app_data_optical_current_sta - IOT_APP_OPTICAL_AUTO_ADJUST_INTENSITY_TOLERANCE;
        }
        // 检查是否在允许的误差范围内
        if (abs(current_intensity - (int32)iot_app_data_optical_current_sta) <= IOT_APP_OPTICAL_AUTO_ADJUST_INTENSITY_TOLERANCE) 
        {
            if (++adjust_match_count > 10)
            {
                adjust_finish = 1;
            }
        }
        else
        {
            adjust_match_count = 0;
        }
    }

    // 调整光强
    if (current_intensity < target_sta)
    {
        // 光强不足，增加到sta
        if (iot_app_data_optical_auto_adjust_att == 100)
        {
            adjust_finish = 1;
        }
        iot_app_data_optical_auto_adjust_att += IOT_APP_OPTICAL_AUTO_ADJUST_INTENSITY_STEP;
        if (iot_app_data_optical_auto_adjust_att > 100)
        {
            iot_app_data_optical_auto_adjust_att = 100;
        }

        iot_app_optical_set_att(iot_app_data_optical_current_mode, iot_app_data_optical_auto_adjust_att);
    } 
    else if (current_intensity > target_sta)
    {
        // 光强过大，减少到sta
        if (iot_app_data_optical_auto_adjust_att == -100)
        {
            adjust_finish = 1;
        }
        iot_app_data_optical_auto_adjust_att -= IOT_APP_OPTICAL_AUTO_ADJUST_INTENSITY_STEP;
        if (iot_app_data_optical_auto_adjust_att < -100)
        {
            iot_app_data_optical_auto_adjust_att = -100;
        }
        iot_app_optical_set_att(iot_app_data_optical_current_mode, iot_app_data_optical_auto_adjust_att);
    }
    iot_app_data_optical_current_att = (iot_app_data_optical_auto_adjust_att < 0)?0:iot_app_data_optical_auto_adjust_att;

    if (++adjust_total_count >= 200)
    {
        adjust_finish = 1;
    }

    return adjust_finish;
}

// 饱和消除调整
void iot_app_optical_peak_reduction_adjust(void)
{
    uint16_t max_lux = iot_app_optical_adc_to_lux_table[iot_app_data_optical_current_mode].lux_max;
    uint16_t target = iot_app_optical_get_peak_reduction_target();
    uint16_t tolerance = iot_app_optical_get_peak_reduction_tolerance();
    

    // 未完成饱和消除
    if (!iot_app_data_peak_reduction_finish_flag)
    {
        if (
            // 当前光强值低于当前模式的光强最大值的一半，不进行饱和消除
            (iot_app_optical_peak_reduction_lux <= (max_lux / 2)) || 
            // 检查ATT是否已经达到极限但仍无法满足要求视为光强值过大，不进行饱和消除
            ((iot_app_data_optical_auto_adjust_att == 100) && (iot_app_data_optical_current_lux < (target - tolerance))) || 
            ((iot_app_data_optical_auto_adjust_att == -100) && (iot_app_data_optical_current_lux > (target + tolerance)))
            )
        {
            // 如果已经接近目标值，即使ATT达到极限也认为完成
            if (abs(iot_app_data_optical_current_lux - target) <= tolerance * 2) 
            {
                iot_app_data_peak_reduction_finish_flag = 1;
            }
            else
            {
                iot_app_data_optical_auto_adjust_att = iot_app_data_peak_reduction_last_att;                        //返回进入功能前的ATT
                iot_app_data_peak_reduction_finish_flag = 0;
            }
            iot_app_data_optical_current_att = (iot_app_data_optical_auto_adjust_att < 0)?0:iot_app_data_optical_auto_adjust_att;
            iot_app_optical_set_mode(0, iot_app_data_optical_current_mode);
            adjust_match_count = 0;
            adjust_total_count = 0;
            iot_app_data_flash_store();
            return ;
        }
        if (iot_app_optical_auto_adjust_intensity(iot_app_data_optical_current_lux))        // 进行饱和消除
        {
            // 完成饱和消除
            iot_app_data_peak_reduction_finish_flag = 1;
            adjust_match_count = 0;
            adjust_total_count = 0;
            iot_app_data_optical_current_att = (iot_app_data_optical_auto_adjust_att < 0)?0:iot_app_data_optical_auto_adjust_att;
            iot_app_data_flash_store();
        }
    }

    //完成饱和消除
    else
    {
//        iot_app_data_optical_current_att = (iot_app_data_optical_auto_adjust_att < 0)?0:iot_app_data_optical_auto_adjust_att;
//        // 动态消除
//        //当饱和消除时刻的光强值与当前的光强值的差值超过一定值时，视为物体发生了移动，此时将重新进行饱和消除
//        if (abs(iot_app_data_optical_current_lux - iot_app_data_peak_reduction_att) > tolerance)
//        {
//            iot_app_optical_peak_reduction_move_count ++;
//            //当计数超过一定值时视为移动，重新进行饱和消除
//            if (iot_app_optical_peak_reduction_move_count > 20)
//            {
//                iot_app_data_optical_current_att = iot_app_optical_peak_reduction_att;      //返回进入时刻的ATT
//                iot_app_optical_set_att(iot_app_data_optical_current_mode, iot_app_data_optical_current_att);
//                iot_app_optical_peak_reduction_lux = iot_app_data_optical_current_lux;
//                iot_app_data_peak_reduction_finish_flag = 0;
//                iot_app_optical_peak_reduction_move_count = 0;
//                adjust_match_count = 0;
//                adjust_total_count = 0;
//             }
//        }
//        else    //如果物体没有发生移动，则重置计数值
//        {
//            iot_app_optical_peak_reduction_move_count = 0;
//        }
//        // 避免进入动画显示过程中显示光强值
//        if (!IOT_APP_DISPLAY_EVENT_FUNCTION_IS_ACTIVE())
//        {
//            // 当前光强值超过消除后最大光强值范围后显示0
//            if (iot_app_data_optical_current_lux > (target + tolerance))
//            {
//                iot_app_data_display_lux_value_flag = 0;
//                hal_nixietube_digit_right(0);
//            }
//            else
//            {
//                iot_app_data_display_lux_value_flag = 1;
//            }
//        }
    }
}

    //int iot_app_optical_auto_adjust_intensity(int current_intensity) 
    //{
    //    uint8_t  adjust_finish = 0;
    //    uint32_t target_sta = IOT_APP_OPTICAL_AUTO_ADJUST_INTENSITY_TOLERANCE;

    //    if (iot_app_data_optical_current_sta > IOT_APP_OPTICAL_AUTO_ADJUST_INTENSITY_TOLERANCE)
    //    {
    //        target_sta = iot_app_data_optical_current_sta - IOT_APP_OPTICAL_AUTO_ADJUST_INTENSITY_TOLERANCE;
    //    }

    //    // 调整光强
    //    if (current_intensity < target_sta)
    //    {
    //        // 光强不足，增加到sta

    //        if (iot_app_data_optical_auto_adjust_att == 100)
    //        {
    //            adjust_finish = 1;
    //        }

    //        iot_app_data_optical_auto_adjust_att += IOT_APP_OPTICAL_AUTO_ADJUST_INTENSITY_STEP;
    //        if (iot_app_data_optical_auto_adjust_att > 100)
    //        {
    //            iot_app_data_optical_auto_adjust_att = 100;
    //        }

    //        iot_app_optical_set_att(iot_app_data_optical_current_mode, iot_app_data_optical_auto_adjust_att);
    //    } 
    //    else if (current_intensity > target_sta)
    //    {
    //        // 光强过大，减少到sta

    //        if (iot_app_data_optical_auto_adjust_att == -100)
    //        {
    //            adjust_finish = 1;
    //        }

    //        iot_app_data_optical_auto_adjust_att -= IOT_APP_OPTICAL_AUTO_ADJUST_INTENSITY_STEP;
    //        if (iot_app_data_optical_auto_adjust_att < -100)
    //        {
    //            iot_app_data_optical_auto_adjust_att = -100;
    //        }

    //        iot_app_optical_set_att(iot_app_data_optical_current_mode, iot_app_data_optical_auto_adjust_att);
    //    }

    //    // 检查是否在允许的误差范围内
    //    if (abs(current_intensity - (int32)iot_app_data_optical_current_sta) <= IOT_APP_OPTICAL_AUTO_ADJUST_INTENSITY_TOLERANCE) 
    //    {
    //        if (++adjust_match_count > 10)
    //        {
    //            adjust_finish = 1;
    //        }
    //    }
    //    else
    //    {
    //        adjust_match_count = 0;
    //    }

    //    if (++adjust_total_count >= 150)
    //    {
    //        adjust_finish = 1;
    //    }

    //    return adjust_finish;
    //}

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

    // 自动调整光强
    if(events & IOT_APP_OPTICAL_EVENT_AUTO_ADJUST_EVT)
    {
        if (iot_app_optical_auto_adjust_intensity(iot_app_data_optical_current_lux))
        {
            IOT_APP_OPTICAL_EVENT_AUTO_ADJUST_STOP();
            iot_app_data_optical_current_att = (iot_app_data_optical_auto_adjust_att < 0)?0:iot_app_data_optical_auto_adjust_att;
            iot_app_data_flash_store();
        }

        return (events ^ IOT_APP_OPTICAL_EVENT_AUTO_ADJUST_EVT);
    }

    // 饱和消除调整
    if(events & IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_EVT)
    {
        iot_app_optical_peak_reduction_adjust();
    //        iot_app_optical_peak_reduction_update();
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

