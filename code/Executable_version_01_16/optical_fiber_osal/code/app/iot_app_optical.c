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
#define IOT_APP_OPTICAL_MEGA_ATT_ADC_VALUE_MIN                      7
#define IOT_APP_OPTICAL_MEGA_ATT_ADC_VALUE_MAX                      900      //==300
#define IOT_APP_OPTICAL_MEGA_ATT_LUX_VALUE_MIN                      0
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

#define IOT_APP_OPTICAL_FIRST_ORDER_FILTER_ALPHA                    5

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
  /*
 * 1：NPN输出引脚用于测试ADC中断执行时间
 * 0：恢复正常传感器输出
 */
#define OPTICAL_ADC_ISR_TIME_TEST_ENABLE    0U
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

//== RTT ===================================================================

void RTT_PrintAdcArray(const uint8_t bufferindex, const uint16_t *adc, uint8_t count)
{
    uint8_t i;
    
    SEGGER_RTT_WriteString(bufferindex, "======================\r\n");

    SEGGER_RTT_WriteString(bufferindex, "ADC:{\r\n ");

    for (i = 0U; i < count; i++)
    {
        SEGGER_RTT_printf(bufferindex, "%u", adc[i]);

        if (i < (count - 1U))
        {
            SEGGER_RTT_WriteString(bufferindex, ", ");
        }
        
        if (((i + 1U) % 12U) == 0U)
        {
            SEGGER_RTT_WriteString(bufferindex, "\r\n");
        }
    }

    SEGGER_RTT_WriteString(bufferindex, "\r\n}\r\n");
    SEGGER_RTT_WriteString(bufferindex, "======================\r\n");
}

//== RTT ===================================================================

/*************************************************-*************************************************
*                                          STA MODE DEFINE
**************************************************-*****************^******************************/
/*
 * STA 单点映射比例
 *
 * 保存单位：百分比 x100（保留 0.01% 精度）。
 * 该比例只属于 STA，不再用于饱和消除：
 * - STA 完成后按 requested_lux / reference_lux 建立比例；
 * - 饱和消除只调整并锁定硬件 ATT；
 * - 饱和消除运行期间暂停 STA 映射，但不删除 STA 记录。
 */
#define IOT_APP_OPTICAL_PEAK_GAIN_ENABLE              1U
#define IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_SCALE      10000UL

/*
 * 软件比例现在只用于 STA 单点映射。
 * 1 = 0.01%，65535 = 655.35%。
 * 放宽旧版 50%~200% 限制，避免 STA 无法把参考点拉到目标值。
 */
#define IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_MIN         1667UL
#define IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_MAX        60000UL

#define IOT_APP_OPTICAL_PEAK_HISTORY_NV_MAGIC        0xA5UL
#define IOT_APP_OPTICAL_PEAK_HISTORY_NV_MAGIC_SHIFT  24U
#define IOT_APP_OPTICAL_PEAK_HISTORY_NV_GAIN_SHIFT    8U


#define IOT_APP_OPTICAL_ADJUST_SOURCE_NONE            0U
#define IOT_APP_OPTICAL_ADJUST_SOURCE_PEAK            1U
#define IOT_APP_OPTICAL_ADJUST_SOURCE_STA             2U

/*
 * STA 单点记录使用独立 NV 项，不改变原 data[0]~data[19] 的布局。
 * 每个模式占两个 uint32_t，共 9 个 uint32_t：
 * data[0]：版本标记；
 * data[1+2*n]：valid + reference_adc + reference_att；
 * data[2+2*n]：gain + target_lux。
 */
#define IOT_APP_OPTICAL_STA_NV_ID                     0x0002U
#define IOT_APP_OPTICAL_STA_NV_MAGIC                  0x53544131UL  /* "STA1" */
#define IOT_APP_OPTICAL_STA_NV_WORD_COUNT             (1U + IOT_APP_OPTICAL_MODE_MAX * 2U)
#define IOT_APP_OPTICAL_STA_NV_LEN                    (IOT_APP_OPTICAL_STA_NV_WORD_COUNT * 4U)

#define IOT_APP_OPTICAL_STA_ANCHOR_DEADBAND_MEGA      6U
#define IOT_APP_OPTICAL_STA_ANCHOR_DEADBAND_OTHER     5U

/*
 * STA参考光强有效范围。
 *
 * 这些限制检查的是“ATT搜索结束并稳定后的原始光强”，
 * 不是限制用户在菜单中输入的STA目标值。
 *
 * 每个模式的映射量程不同，因此分别设置约10%～90%的可信区间：
 *   MEGA : 0～9999  -> 有效区间 1000～9000（边界不允许）
 *   SUPER: 0～8000  -> 有效区间  800～7200（边界不允许）
 *   FINE : 0～4000  -> 有效区间  400～3600（边界不允许）
 *   HSP  : 0～4000  -> 有效区间  400～3600（边界不允许）
 */
#define IOT_APP_OPTICAL_STA_REFERENCE_LUX_MIN_MEGA     1000U
#define IOT_APP_OPTICAL_STA_REFERENCE_LUX_MAX_MEGA     9000U
#define IOT_APP_OPTICAL_STA_REFERENCE_LUX_MIN_SUPER     800U
#define IOT_APP_OPTICAL_STA_REFERENCE_LUX_MAX_SUPER    7200U
#define IOT_APP_OPTICAL_STA_REFERENCE_LUX_MIN_FINE      400U
#define IOT_APP_OPTICAL_STA_REFERENCE_LUX_MAX_FINE     3600U
#define IOT_APP_OPTICAL_STA_REFERENCE_LUX_MIN_HSP       400U
#define IOT_APP_OPTICAL_STA_REFERENCE_LUX_MAX_HSP      3600U

/*
 * 软件比例允许范围：1/6倍～6倍。
 * 10000=1倍；1667约等于1/6倍；60000=6倍。
 * 两个边界都可由uint16_t安全保存。
 */
#define IOT_APP_OPTICAL_STA_GAIN_PERCENT_MIN            1667UL
#define IOT_APP_OPTICAL_STA_GAIN_PERCENT_MAX           60000UL

/*
 * STA 总开关使用独立 NV 项，不扩大原 data[0]~data[19]，
 * 也不修改上面的分模式 STA 标定记录布局。
 *
 * data[0]：版本标记 "STF1"；
 * data[1]：bit0=总开关，bit1=等待恢复启用前 ATT；
 * data[2+n]：bit31=该模式启用前 ATT 有效，低 8 位=有符号 ATT。
 */
#define IOT_APP_OPTICAL_STA_FUNCTION_NV_ID            0x0003U
#define IOT_APP_OPTICAL_STA_FUNCTION_NV_MAGIC         0x53544631UL  /* "STF1" */
#define IOT_APP_OPTICAL_STA_FUNCTION_NV_WORD_COUNT    (2U + IOT_APP_OPTICAL_MODE_MAX)
#define IOT_APP_OPTICAL_STA_FUNCTION_NV_LEN           (IOT_APP_OPTICAL_STA_FUNCTION_NV_WORD_COUNT * 4U)

/* 0：上电默认关闭，必须在菜单中打开后 PRESET 才有效。 */
#define IOT_APP_OPTICAL_STA_FUNCTION_DEFAULT_ENABLE   0U

/*
 * 自动调节允许低于手动 ATT=0。
 *
 * 现有 iot_app_optical_set_att() 的负数分支本来就是给自动调节
 * 使用更低 PWM 光强准备的，因此饱和时允许继续往负 ATT 降光。
 
 * ATT 增大 = 增光 = iot_app_optical_trigger_lux 增大
 * ATT 减小 = 减光 = iot_app_optical_trigger_lux 减小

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

/*
 * STA 最终锁定确认参数。
 *
 * 搜索阶段找到 best_att 后，不能直接使用历史 best_lux/best_adc 保存：
 * 必须重新锁定 best_att、等待滤波链稳定，再连续确认两组三点中值。
 */
#define IOT_APP_OPTICAL_STA_FINAL_SETTLE_TICK          8U
#define IOT_APP_OPTICAL_STA_FINAL_CONFIRM_COUNT        2U
#define IOT_APP_OPTICAL_STA_FINAL_OUTPUT_TOLERANCE     0U

 /*
 * 用于管理STA（Single Target Adjustment）功能开关状态、
 * STA关闭后的ATT恢复流程，以及STA启动前各光功率模式的
 * 原始ATT备份。
 *
 * 该结构体不保存一次STA调节过程中的计算结果，
 * 仅负责STA功能生命周期管理。
 *
 * 工作流程：
 *
 * 1. 开启STA功能：
 *    - enabled置1；
 *    - 保存当前各模式进入STA前的ATT值；
 *    - 作为后续关闭STA后的恢复基准。
 *
 * 2. STA运行：
 *    - ATT搜索过程产生的临时结果保存于
 *      iot_app_optical_sta_pending_t；
 *    - 不修改本结构体中的baseline数据。
 *
 * 3. 关闭STA功能：
 *    - enabled置0；
 *    - 设置restore_pending；
 *    - 等待后台流程恢复进入STA前的ATT状态。
 *
 * 4. 模式独立保存：
 *    - baseline_valid[]表示对应模式是否存在有效备份；
 *    - baseline_att[]保存对应模式STA开启前的ATT值；
 *    - 防止不同功率模式之间ATT恢复相互覆盖。
 
   5. restore_pending是否要延后保存sta模式
 *
 * 注意：
 * - baseline_att使用int8_t，支持负ATT值；
 * - baseline保存的是STA开启前状态，
 *   不是STA优化后的最终ATT；
 * - STA最终标定结果由
 *   iot_app_optical_sta_mode结构保存。
 */
typedef struct
{
    uint8_t enabled;
    uint8_t restore_pending;
    uint8_t baseline_valid[IOT_APP_OPTICAL_MODE_MAX];
    int8_t  baseline_att[IOT_APP_OPTICAL_MODE_MAX];
} iot_app_optical_sta_function_t;

/* STA 总开关及各模式“开启前 ATT”备份。 */
static iot_app_optical_sta_function_t iot_app_optical_sta_function;

/**
 * @brief STA模式标定结果结构体
 *
 * 保存每个光功率模式完成STA校准后的最终参数。
 *
 * 与iot_app_optical_sta_pending_t区别：
 *
 * pending:
 *  - STA调节过程中产生的临时结果；
 *  - 需要经过最终显示验证；
 *  - 验证失败可以丢弃。
 *
 * sta_mode:
 *  - STA验证成功后的正式结果；
 *  - 用于后续上电恢复和正常显示映射；
 *  - 需要保存到Flash。
 *
 * 数据流程：
 *
 * STA搜索
 *    |
 *    v
 * sta_pending
 *    |
 *    | 显示验证成功
 *    v
 * sta_mode
 *    |
 *    v
 * Flash保存
 *
 */
typedef struct
{
    uint8_t  valid;
    int8_t   reference_att;
    uint16_t reference_adc;
    uint16_t target_lux;
    uint16_t gain_percent_x100;   
} iot_app_optical_sta_mode_t;


/* STA 各模式数据结构 */
static iot_app_optical_sta_mode_t iot_app_optical_sta_mode[IOT_APP_OPTICAL_MODE_MAX];

/*
 * STA算法完成后先进入“待动画结束确认”，暂不覆盖原标定记录。
 * 动画结束时只有实际显示光强仍等于目标值，才正式写入NV。
 * 变量	作用一次 STA 调节过程产生的临时结果
 * valid这组候选 STA 数据是否有效
 * mode本次 STA 属于哪个光功率模式
 * reference_attSTA 最终选定的参考 ATT
 * reference_adc在参考 ATT 下测得的稳定 ADC
 * target_lux用户要求 STA 最终显示的目标光强
 * gain_percent_x100为了让实际值映射到目标值而计算出的比例系数
 * finish_luxSTA 搜索结束时实际测得的光强值
 */
typedef struct
{
    uint8_t  valid;
    uint8_t  mode;
    int8_t   reference_att;
    uint16_t reference_adc;
    uint16_t target_lux;
    uint16_t gain_percent_x100;
    uint16_t finish_lux;
} iot_app_optical_sta_pending_t;

/* 尚未通过动画结束实际显示值检查的新STA候选记录。 */
static iot_app_optical_sta_pending_t iot_app_optical_sta_pending;

typedef enum
{
    IOT_APP_OPTICAL_PEAK_STATE_IDLE = 0,
    IOT_APP_OPTICAL_PEAK_STATE_WAIT_SETTLE,
    IOT_APP_OPTICAL_PEAK_STATE_SAMPLE,
    IOT_APP_OPTICAL_PEAK_STATE_STA_FINAL_WAIT_SETTLE,
    IOT_APP_OPTICAL_PEAK_STATE_STA_FINAL_SAMPLE,
} iot_app_optical_peak_state_t;

/**
 * @brief STA / 饱和消除公共ATT调节控制结构体
 *
 * 用于管理光纤放大器自动ATT调节过程中的运行状态。
 *
 * 本结构体由STA功能和饱和消除功能共同使用，
 * 负责：
 *
 * 1. ATT调节状态机管理；
 * 2. 当前ATT及历史ATT保存；
 * 3. 最优工作点搜索；
 * 4. 高低边界点记录；
 * 5. 稳定采样数据缓存；
 * 6. STA最终参考点确认。
 *
 *
 * 调节流程：
 *
 *      启动STA/饱和消除
 *              |
 *              v
 *          running=1
 *              |
 *              v
 *        修改当前ATT
 *              |
 *              v
 *        WAIT_SETTLE等待稳定
 *              |
 *              v
 *        多次采样Lux/ADC
 *              |
 *              v
 *     更新best/high/low数据
 *              |
 *              v
 *       计算下一次ATT
 *              |
 *              v
 *          循环搜索
 *              |
 *              v
 *          调节完成
 *
 *
 * 数据关系：
 *
 * 1. 本结构体：
 *    保存调节过程中的实时状态。
 *
 * 2. iot_app_optical_sta_pending_t：
 *    保存STA完成后的临时结果，
 *    等待最终显示验证。
 *
 * 3. iot_app_optical_sta_mode_t：
 *    保存STA验证成功后的永久参数，
 *    用于掉电恢复和后续运行。
 *
 *
 * source字段用于区分调节来源：
 *
 * NONE：
 *     无自动调节。
 *
 * PEAK：
 *     饱和消除模式，
 *     目标是退出饱和区域。
 *
 * STA：
 *     单点目标校准模式，
 *     目标是最终显示用户设定Lux。
 *
 *
 * 注意：
 *
 * - current_att为当前正在使用的ATT；
 * - pre_att为进入调节前的ATT，用于失败恢复；
 * - best_att为搜索过程中误差最小的ATT；
 * - reference_att为STA成功后最终保存的ATT；
 *
 * 三者用途不同，不可混用。
 */
typedef struct
{
    /*
     * 自动调节运行状态
     *
     * 0:
     *     当前无STA/饱和消除运行
     *
     * 1:
     *     自动ATT调节进行中
     */
    uint8_t running;


    /*
     * 当前调节所属光功率模式
     *
     * 例如：
     * MEGA / SUPER / FINE / HSP
     */
    uint8_t mode;


    /*
     * 自动调节来源
     *
     * NONE:
     *     无调节
     *
     * PEAK:
     *     饱和消除
     *
     * STA:
     *     STA目标校准
     */
    uint8_t source;


    /*
     * ATT自动调节状态机当前状态
     */
    iot_app_optical_peak_state_t state;



    /*
     * 当前实际应用的ATT值
     *
     * 调节过程中实时变化。
     */
    int8_t current_att;



    /*
     * 进入自动调节前保存的ATT
     *
     * 用于调节失败或取消后的恢复。
     */
    int8_t pre_att;


    /*
     * 进入自动调节前保存的增益比例
     *
     * 用于恢复原始ADC-Lux映射。
     */
    uint16_t pre_gain_percent_x100;


    /*
     * 历史ATT/增益数据是否有效
     */
    uint8_t history_valid;


    /*
     * 是否允许历史数据持久化保存
     */
    uint8_t history_persist_enable;



    /*
     * 当前是否已经找到有效最佳点
     */
    uint8_t best_valid;


    /*
     * 搜索过程中误差最小的ATT
     */
    int8_t best_att;


    /*
     * best_att对应的Lux值
     */
    uint16_t best_lux;


    /*
     * best_lux对应的ADC值
     *
     * STA建立单点ADC-Lux映射时使用。
     */
    uint16_t best_adc;


    /*
     * best_lux距离目标值的误差
     */
    uint16_t best_error;



    /*
     * ATT硬件搜索目标Lux
     *
     * 用于控制ATT搜索过程。
     *
     * 在饱和消除时可能低于用户目标，
     * 只用于保证退出饱和区域。
     */
    uint16_t target_lux;


    /*
     * 用户真正要求STA最终显示的Lux值
     *
     * STA完成后必须满足：
     *
     * 显示Lux = requested_lux
     */
    uint16_t requested_lux;



    /*
     * 饱和保护阈值
     *
     * 超过该值认为进入饱和风险区域。
     */
    uint16_t saturation_lux;


    /*
     * Lux目标允许误差范围
     */
    uint16_t lux_tolerance;



    /*
     * 高侧搜索点
     *
     * 保存：
     * ATT
     * Lux
     *
     * 用于插值预测下一ATT。
     */
    uint8_t high_valid;
    int8_t high_att;
    uint16_t high_lux;



    /*
     * 低侧搜索点
     *
     * 保存：
     * ATT
     * Lux
     *
     * 与high点共同用于目标ATT计算。
     */
    uint8_t low_valid;
    int8_t low_att;
    uint16_t low_lux;



    /*
     * ATT修改后的稳定等待计数
     *
     * 防止刚修改ATT立即采样。
     */
    uint8_t settle_tick;


    /*
     * 当前采样数量
     */
    uint8_t sample_count;


    /*
     * Lux采样缓存
     */
    uint16_t sample[IOT_APP_OPTICAL_PEAK_LUX_SAMPLE_COUNT];


    /*
     * ADC采样缓存
     *
     * 与sample[]一一对应。
     */
    uint16_t sample_adc[IOT_APP_OPTICAL_PEAK_LUX_SAMPLE_COUNT];



    /*
     * 连续满足目标条件次数
     *
     * 用于稳定确认。
     */
    uint8_t match_count;


    /*
     * 搜索评估次数
     *
     * 用于限制搜索时间。
     */
    uint8_t evaluate_count;



    /*
     * STA最终锁定后的确认次数
     *
     * 防止偶然采样导致错误保存。
     */
    uint8_t sta_final_confirm_count;


    /*
     * STA最终锁定ATT后的稳定Lux
     */
    uint16_t sta_final_lux;


    /*
     * STA最终锁定ATT后的稳定ADC
     *
     * 用于生成：
     *
     * reference_adc
     */
    uint16_t sta_final_adc;

} iot_app_optical_peak_ctrl_t;

/* 算法控制结构 */
static iot_app_optical_peak_ctrl_t iot_app_optical_peak_ctrl;

/* 当前未经过 STA 比例的快速光强，闭环搜索始终读取它。 */
static uint16_t iot_app_optical_raw_trigger_lux = 0U;

/* 当前模式正在生效的 STA 比例；0 表示原始映射。 */
uint16_t iot_app_optical_peak_gain_percent_x100 = 0U;

/* 记录最终锁定 ATT 下、经过映射增益后的光强值 */
uint32_t iot_app_optical_peak_reduction_lux = 0;            
/*************************************************-*************************************************
*                                          STA FUNCTION
**************************************************-*****************^******************************/

/* 前向声明。 */
static void iot_app_optical_peak_cancel(void);
static void iot_app_optical_sta_finish_failed(void);
static void iot_app_optical_sta_pending_clear(void);
static int8_t iot_app_optical_peak_limit_att(int16_t att);
static void iot_app_optical_sta_nv_store(void);
static void iot_app_optical_sta_nv_restore(void);
static void iot_app_optical_sta_clear_all(void);
static void iot_app_optical_sta_apply_mode(uint8_t mode);
static uint16_t iot_app_optical_sta_anchor_apply(uint8_t mode,uint16_t adc,uint16_t mapped_lux);
                                                  
static void iot_app_optical_sta_function_nv_store(void);
static void iot_app_optical_sta_function_nv_restore(void);
static void iot_app_optical_sta_function_capture_mode(uint8_t mode);
static void iot_app_optical_sta_function_restore_now(void);
static void iot_app_optical_sta_function_restore_pending_process(void);

static void iot_app_optical_peak_gain_clear(void);
static void iot_app_optical_peak_gain_build(uint16_t target_lux,uint16_t final_lux);
static uint16_t optical_apply_peak_gain(uint16_t lux);


static uint32_t optical_abs_diff_u32(uint32_t a, uint32_t b);
/*************************************************-*************************************************
*                                          STA FUNCTION
**************************************************-*****************^******************************/
/* 
 * 清除PENDING结构体内存
 */
static void iot_app_optical_sta_pending_clear(void)
{
    memset((uint8_t *)&iot_app_optical_sta_pending,
           0,
           sizeof(iot_app_optical_sta_pending));
}

/*
 * 获取光强的有效性上限,由每个模式定义限制0-9999
 */
static uint16_t iot_app_optical_get_mode_lux_max(uint8_t mode)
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
/*************************************************-*************************************************
*                                          STA SAVE FLASH
*******************************************************************^******************************/
/*
 * 保存 STA 总开关以及每个模式启用前的 ATT。独立 NV 的目的，是避免升级固件时改变原 20 个系统参数的长度。         
 */
static void iot_app_optical_sta_function_nv_store(void)
{
    uint32_t data[IOT_APP_OPTICAL_STA_FUNCTION_NV_WORD_COUNT];
    uint8_t mode;

    memset((uint8_t *)data, 0, sizeof(data));
    data[0] = IOT_APP_OPTICAL_STA_FUNCTION_NV_MAGIC;
    data[1] =
        (iot_app_optical_sta_function.enabled ? 0x01UL : 0UL) |
        (iot_app_optical_sta_function.restore_pending ? 0x02UL : 0UL);

    for (mode = 0U; mode < IOT_APP_OPTICAL_MODE_MAX; mode++)
    {
        data[2U + mode] =
            ((uint32_t)(iot_app_optical_sta_function.baseline_valid[mode] ? 1UL : 0UL) << 31U) |
            (uint32_t)(uint8_t)iot_app_optical_sta_function.baseline_att[mode];
    }

    if (SUCCESS != osal_nv_write(IOT_APP_OPTICAL_STA_FUNCTION_NV_ID,
                                 0U,
                                 IOT_APP_OPTICAL_STA_FUNCTION_NV_LEN,
                                 (uint8_t *)data))
    {
        osal_nv_item_init(IOT_APP_OPTICAL_STA_FUNCTION_NV_ID,
                          IOT_APP_OPTICAL_STA_FUNCTION_NV_LEN,
                          (uint8_t *)data);
        osal_nv_write(IOT_APP_OPTICAL_STA_FUNCTION_NV_ID,
                      0U,
                      IOT_APP_OPTICAL_STA_FUNCTION_NV_LEN,
                      (uint8_t *)data);
    }
}

/*
 * 恢复 STA 总开关。新固件第一次运行、NV 不存在或内容损坏时，默认关闭 STA 功能。
 */
static void iot_app_optical_sta_function_nv_restore(void)
{
    uint32_t data[IOT_APP_OPTICAL_STA_FUNCTION_NV_WORD_COUNT];
    uint8_t mode;
    int8_t att;

    memset((uint8_t *)&iot_app_optical_sta_function,
           0,
           sizeof(iot_app_optical_sta_function));
    memset((uint8_t *)data, 0, sizeof(data));

    if ((SUCCESS != osal_nv_read(IOT_APP_OPTICAL_STA_FUNCTION_NV_ID,
                                 0U,
                                 IOT_APP_OPTICAL_STA_FUNCTION_NV_LEN,
                                 (uint8_t *)data)) ||
        (data[0] != IOT_APP_OPTICAL_STA_FUNCTION_NV_MAGIC))
    {
        iot_app_optical_sta_function.enabled =
            IOT_APP_OPTICAL_STA_FUNCTION_DEFAULT_ENABLE;
        iot_app_optical_sta_function.restore_pending = 0U;
        iot_app_optical_sta_function_nv_store();
        iot_app_optical_peak_gain_restore(0U);
        return;
    }

    iot_app_optical_sta_function.enabled =
        (uint8_t)((data[1] & 0x01UL) ? 1U : 0U);
    iot_app_optical_sta_function.restore_pending =
        (uint8_t)((data[1] & 0x02UL) ? 1U : 0U);

    for (mode = 0U; mode < IOT_APP_OPTICAL_MODE_MAX; mode++)
    {
        att = (int8_t)(uint8_t)(data[2U + mode] & 0xffUL);

        if (((data[2U + mode] >> 31U) & 0x01UL) &&
            (att >= IOT_APP_OPTICAL_PEAK_ATT_MIN) &&
            (att <= IOT_APP_OPTICAL_PEAK_ATT_MAX))
        {
            iot_app_optical_sta_function.baseline_valid[mode] = 1U;
            iot_app_optical_sta_function.baseline_att[mode] = att;
        }
    }

    /* 总开关关闭时，任何旧版本全局 gain 都不能继续参与映射。 */
    if (!iot_app_optical_sta_function.enabled)
    {
        iot_app_optical_peak_gain_restore(0U);
    }
}

/*
 * 保存每个模式的 STA 参数
 */
static void iot_app_optical_sta_nv_store(void)
{
    uint32_t data[IOT_APP_OPTICAL_STA_NV_WORD_COUNT];
    uint8_t mode;
    uint8_t index;

    memset((uint8_t *)data, 0, sizeof(data));
    data[0] = IOT_APP_OPTICAL_STA_NV_MAGIC;

    for (mode = 0U; mode < IOT_APP_OPTICAL_MODE_MAX; mode++)
    {
        index = (uint8_t)(1U + mode * 2U);

        data[index] =
            ((uint32_t)(iot_app_optical_sta_mode[mode].valid ? 1UL : 0UL) << 31U) |
            ((uint32_t)iot_app_optical_sta_mode[mode].reference_adc << 8U) |
            (uint32_t)(uint8_t)iot_app_optical_sta_mode[mode].reference_att;

        data[index + 1U] =
            ((uint32_t)iot_app_optical_sta_mode[mode].gain_percent_x100 << 16U) |
            (uint32_t)iot_app_optical_sta_mode[mode].target_lux;
    }

    if (SUCCESS != osal_nv_write(IOT_APP_OPTICAL_STA_NV_ID,
                                 0U,
                                 IOT_APP_OPTICAL_STA_NV_LEN,
                                 (uint8_t *)data))
    {
        /* 恢复出厂擦除全部 NV 后，先重新创建独立 STA 项。 */
        osal_nv_item_init(IOT_APP_OPTICAL_STA_NV_ID,
                          IOT_APP_OPTICAL_STA_NV_LEN,
                          (uint8_t *)data);
        osal_nv_write(IOT_APP_OPTICAL_STA_NV_ID,
                      0U,
                      IOT_APP_OPTICAL_STA_NV_LEN,
                      (uint8_t *)data);
    }
}

/*
 * 恢复每个模式的 STA 参数
 */
static void iot_app_optical_sta_nv_restore(void)
{
    uint32_t data[IOT_APP_OPTICAL_STA_NV_WORD_COUNT];
    uint32_t packed0;
    uint32_t packed1;
    uint8_t mode;
    uint8_t index;
    uint8_t valid;
    int8_t reference_att;
    uint16_t reference_adc;
    uint16_t target_lux;
    uint16_t gain_percent_x100;

    /* data[18] 的旧全局增益不再直接参与映射。 */
    iot_app_optical_peak_gain_restore(0U);

    memset((uint8_t *)data, 0, sizeof(data));

    if ((SUCCESS != osal_nv_read(IOT_APP_OPTICAL_STA_NV_ID,
                                 0U,
                                 IOT_APP_OPTICAL_STA_NV_LEN,
                                 (uint8_t *)data)) ||
        (data[0] != IOT_APP_OPTICAL_STA_NV_MAGIC))
    {
        memset((uint8_t *)iot_app_optical_sta_mode,
               0,
               sizeof(iot_app_optical_sta_mode));

        memset((uint8_t *)data, 0, sizeof(data));
        data[0] = IOT_APP_OPTICAL_STA_NV_MAGIC;

        osal_nv_item_init(IOT_APP_OPTICAL_STA_NV_ID,
                          IOT_APP_OPTICAL_STA_NV_LEN,
                          (uint8_t *)data);
        osal_nv_write(IOT_APP_OPTICAL_STA_NV_ID,
                      0U,
                      IOT_APP_OPTICAL_STA_NV_LEN,
                      (uint8_t *)data);

        /* 清除旧版本 data[18] 可能恢复出来的饱和消除 gain。 */
        iot_app_optical_peak_gain_restore(0U);
        return;
    }

    for (mode = 0U; mode < IOT_APP_OPTICAL_MODE_MAX; mode++)
    {
        index = (uint8_t)(1U + mode * 2U);
        packed0 = data[index];
        packed1 = data[index + 1U];

        valid = (uint8_t)((packed0 >> 31U) & 0x01UL);
        reference_att = (int8_t)(uint8_t)(packed0 & 0xffUL);
        reference_adc = (uint16_t)((packed0 >> 8U) & 0xffffUL);
        target_lux = (uint16_t)(packed1 & 0xffffUL);
        gain_percent_x100 = (uint16_t)(packed1 >> 16U);

        if ((!valid) ||
            (reference_att < IOT_APP_OPTICAL_PEAK_ATT_MIN) ||
            (reference_att > IOT_APP_OPTICAL_PEAK_ATT_MAX) ||
            (reference_adc > 4095U) ||
            (target_lux > iot_app_optical_get_mode_lux_max(mode)) ||
            ((gain_percent_x100 != 0U) &&
             ((gain_percent_x100 < IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_MIN) ||
              (gain_percent_x100 > IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_MAX))))
        {
            memset((uint8_t *)&iot_app_optical_sta_mode[mode],
                   0,
                   sizeof(iot_app_optical_sta_mode[mode]));
        }
        else
        {
            iot_app_optical_sta_mode[mode].valid = 1U;
            iot_app_optical_sta_mode[mode].reference_att = reference_att;
            iot_app_optical_sta_mode[mode].reference_adc = reference_adc;
            iot_app_optical_sta_mode[mode].target_lux = target_lux;
            iot_app_optical_sta_mode[mode].gain_percent_x100 =
                gain_percent_x100;
        }
    }
}



/*************************************************-*************************************************
*                                          STA SAVE ORIGIN 
**************************************************-*****************^******************************/
/*
 * STA 功能总开关
 */
void iot_app_optical_sta_function_enable(bool enable)
{
    uint8_t mode;
    int8_t att;

    /* 使能，初始化数据结构，记录进入前状态，若饱和消除占用就退出，保存一次flash*/
    if (enable)
    {
        if (iot_app_optical_sta_function.enabled)
        {
            return;
        }

        /* 上一次延迟恢复尚未执行时，优先完成旧恢复。 */
        iot_app_optical_sta_function_restore_pending_process();

        /* 初始化STAfunction数据结构 */
        iot_app_optical_sta_function.enabled = 1U;
        iot_app_optical_sta_function.restore_pending = 0U;
        memset((uint8_t *)iot_app_optical_sta_function.baseline_valid,
               0,
               sizeof(iot_app_optical_sta_function.baseline_valid));
        memset((uint8_t *)iot_app_optical_sta_function.baseline_att,
               0,
               sizeof(iot_app_optical_sta_function.baseline_att));
        mode = iot_app_data_optical_current_mode; 
        
        /*= 记录进入att前的状态 */
        iot_app_optical_sta_function_capture_mode(mode);

        /* 饱和消除期间只打开权限，等饱和消除退出后再恢复 STA 映射。 */
        if ((!iot_app_data_peak_reduction_flag) &&
            (mode < IOT_APP_OPTICAL_MODE_MAX))
        {
            /* 应用STA结果 */
            iot_app_optical_sta_apply_mode(mode);

            if (iot_app_optical_sta_mode[mode].valid)
            {
                att = iot_app_optical_sta_mode[mode].reference_att;
                iot_app_optical_set_att(mode, att);
            }
        }

        iot_app_optical_sta_function_nv_store();
        iot_app_data_flash_store();
        return;
    }

    /* 没使能的情况下清除增益关闭算法,中断算法进程*/
    if (!iot_app_optical_sta_function.enabled)
    {
        iot_app_optical_peak_gain_restore(0U);
        iot_app_optical_sta_function_restore_pending_process();
        return;
    }

    /* 关闭总开关后，新的映射和 PRESET 入口立即失效。 */
    iot_app_optical_sta_function.enabled = 0U;
    iot_app_optical_peak_gain_restore(0U);

    /*
     * 关闭STA时显示层可能立即恢复主页。
     * 必须先把上一帧STA结果限制到当前模式量程，
     * 防止SUPER/FINE/HSP短暂显示旧的9999。
     * 下一次ADC结果到来后会按原始映射重新计算真实光强。
     */
    mode = iot_app_data_optical_current_mode;
    if (mode < IOT_APP_OPTICAL_MODE_MAX)
    {
        uint16_t mode_lux_max;

        mode_lux_max = iot_app_optical_get_mode_lux_max(mode);

        if (iot_app_data_optical_current_lux > mode_lux_max)
        {
            iot_app_data_optical_current_lux = mode_lux_max;
        }
    }

    /* 只取消 STA，不破坏正在执行的饱和消除。 */
    if (((iot_app_optical_peak_ctrl.running) &&
         (iot_app_optical_peak_ctrl.source ==
          IOT_APP_OPTICAL_ADJUST_SOURCE_STA)) ||
        iot_app_optical_sta_pending.valid)
    {
        iot_app_optical_peak_cancel();
    }

    /* 只取消 STA，不破坏正在执行的饱和消除，若饱和消除正在执行就不做什么保存退出。 */
    if (iot_app_data_peak_reduction_flag ||
        ((iot_app_optical_peak_ctrl.running) &&
         (iot_app_optical_peak_ctrl.source ==
          IOT_APP_OPTICAL_ADJUST_SOURCE_PEAK)))
    {
        /* ATT 正由饱和消除控制，延后恢复，避免互相覆盖。 */
        iot_app_optical_sta_function.restore_pending = 1U;
        iot_app_optical_sta_function_nv_store();
        iot_app_data_flash_store();
        return;
    }

    /* 关闭sta后的恢复动作，在这里进行sta前状态的恢复*/
    iot_app_optical_sta_function_restore_now();
}


/*
 * 返回是否sta正在工作
 */
bool iot_app_optical_sta_function_is_enabled(void)
{
    return iot_app_optical_sta_function.enabled ? true : false;
}

/*
 * STA 总开关关闭后的真正恢复动作。只恢复当前模式在本轮开启 STA 前的 ATT；模式本身不强制跳回，从而避免用户在其他功率模式关闭 STA 时发生意外模式切换。
 */
static void iot_app_optical_sta_function_restore_now(void)
{
    uint8_t mode;
    int8_t restore_att;

    mode = iot_app_data_optical_current_mode;

    /*
     * 关闭立刻动画结束
     */
#ifdef _IOT_APP_DISPLAY_H
    if (((iot_app_optical_peak_ctrl.running) &&
         (iot_app_optical_peak_ctrl.source ==
          IOT_APP_OPTICAL_ADJUST_SOURCE_STA)) ||
        iot_app_optical_sta_pending.valid)
    {
        iot_app_display_sta_running_finish();
    }
#endif

    iot_app_optical_sta_pending_clear();
    IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_STOP();
    memset((uint8_t *)&iot_app_optical_peak_ctrl,
           0,
           sizeof(iot_app_optical_peak_ctrl));
    iot_app_optical_peak_ctrl.state = IOT_APP_OPTICAL_PEAK_STATE_IDLE;
    iot_app_optical_peak_ctrl.source = IOT_APP_OPTICAL_ADJUST_SOURCE_NONE;

    /* 关闭所有 STA 映射和参考点锚定的实际作用。 */
    iot_app_optical_peak_gain_restore(0U);

    if ((mode < IOT_APP_OPTICAL_MODE_MAX) &&
        iot_app_optical_sta_function.baseline_valid[mode])
    {
        restore_att = iot_app_optical_sta_function.baseline_att[mode];

        iot_app_data_optical_auto_adjust_att = restore_att;
        iot_app_data_optical_current_att =
            (restore_att < 0) ? 0 : restore_att;
        iot_app_data_optical_current_att_backup = restore_att;

        /* 总开关已经关闭，set_att() 不会把保留的 STA 标定记录误删。 */
        iot_app_optical_set_att(mode, restore_att);
    }

    memset((uint8_t *)iot_app_optical_sta_function.baseline_valid,
           0,
           sizeof(iot_app_optical_sta_function.baseline_valid));
    memset((uint8_t *)iot_app_optical_sta_function.baseline_att,
           0,
           sizeof(iot_app_optical_sta_function.baseline_att));

    iot_app_optical_sta_function.restore_pending = 0U;
    iot_app_optical_sta_function_nv_store();
    iot_app_data_flash_store();
}

/*
 * 若关闭 STA 时饱和消除正在占用 ATT，则先等待饱和消除退出，防止两套功能同时改写硬件 ATT。饱和消除结束后再执行恢复。
 */
static void iot_app_optical_sta_function_restore_pending_process(void)
{
    if ((!iot_app_optical_sta_function.enabled) &&
        iot_app_optical_sta_function.restore_pending &&
        (!iot_app_data_peak_reduction_flag) &&
        ((!iot_app_optical_peak_ctrl.running) ||
         (iot_app_optical_peak_ctrl.source !=
          IOT_APP_OPTICAL_ADJUST_SOURCE_PEAK)))
    {
        iot_app_optical_sta_function_restore_now();
    }
}

/*
 * 第一次进入某个模式时，记录“不使用 STA 时”的 ATT。统一用的iot_app_data_optical_auto_adjust_att做att记录,会写一次flash
 */
static void iot_app_optical_sta_function_capture_mode(uint8_t mode)
{
    /* = 模式参数有效性 */
    if ((!iot_app_optical_sta_function.enabled) ||
        (mode >= IOT_APP_OPTICAL_MODE_MAX) ||
        (iot_app_optical_sta_function.baseline_valid[mode]))
    {
        return;
    }

    iot_app_optical_sta_function.baseline_att[mode] = iot_app_optical_peak_limit_att(iot_app_data_optical_auto_adjust_att);
    iot_app_optical_sta_function.baseline_valid[mode] = 1U;
    iot_app_optical_sta_function_nv_store();
}
/*************************************************-*************************************************
*                                          STA Effective or expired
**************************************************-*****************^******************************/
/* 清除所有模式应用 STA 映射参数。*/
static void iot_app_optical_sta_clear_all(void)
{
    memset((uint8_t *)iot_app_optical_sta_mode,
           0,
           sizeof(iot_app_optical_sta_mode));

    iot_app_optical_sta_pending_clear();
    iot_app_optical_peak_gain_restore(0U);
    iot_app_optical_sta_nv_store();
}

/* 根据当前模式清除应用 STA 映射参数。*/
void iot_app_optical_sta_clear_current_mode(void)
{
    uint8_t mode;

    mode = iot_app_data_optical_current_mode;

    if (mode >= IOT_APP_OPTICAL_MODE_MAX)
    {
        return;
    }

    if ((!iot_app_optical_sta_mode[mode].valid) &&
        (iot_app_optical_peak_gain_get() == 0U))
    {
        return;
    }

    memset((uint8_t *)&iot_app_optical_sta_mode[mode],
           0,
           sizeof(iot_app_optical_sta_mode[mode]));

    /* 饱和消除开启期间，当前 gain 本来就应保持关闭。 */
    if (!iot_app_data_peak_reduction_flag)
    {
        iot_app_optical_peak_gain_restore(0U);
    }

    iot_app_optical_sta_nv_store();
}

/* 根据当前模式装载应用 STA 映射参数。*/
static void iot_app_optical_sta_apply_mode(uint8_t mode)
{
    int8_t att;

    if (mode >= IOT_APP_OPTICAL_MODE_MAX)
    {
        iot_app_optical_peak_gain_restore(0U);
        return;
    }

    /* 总开关关闭：保留记录，但当前模式完全不使用 STA。 */
    if (!iot_app_optical_sta_function.enabled)
    {
        iot_app_optical_peak_gain_restore(0U);
        return;
    }

    /*
     * 饱和消除生效期间暂停 STA 映射，但不删除保存的数据。
     * 关闭饱和消除后，历史 ATT/gain 会恢复。
     */
    if (iot_app_data_peak_reduction_flag)
    {
        iot_app_optical_peak_gain_restore(0U);
        return;
    }

    if (!iot_app_optical_sta_mode[mode].valid)
    {
        iot_app_optical_peak_gain_restore(0U);
        return;
    }

    att = iot_app_optical_sta_mode[mode].reference_att;

    iot_app_data_optical_auto_adjust_att = att;
    iot_app_data_optical_current_att = (att < 0) ? 0 : att;
    iot_app_data_optical_current_att_backup = att;

    iot_app_optical_peak_gain_restore(
        iot_app_optical_sta_mode[mode].gain_percent_x100);
}

/* 根据 STA 保存的参考 ADC 点和目标 Lux，对当前 ADC→Lux 映射结果进行二次修正，使 STA 标定点精确落到目标光强。 */
static uint16_t iot_app_optical_sta_anchor_apply(uint8_t mode,uint16_t adc,uint16_t mapped_lux)
{
    uint16_t deadband;
    uint16_t reference_adc;
    uint16_t target_lux;
    uint16_t diff;

    if ((mode >= IOT_APP_OPTICAL_MODE_MAX) ||
        (!iot_app_optical_sta_function.enabled) ||
        (iot_app_data_peak_reduction_flag) ||
        (iot_app_optical_peak_ctrl.running))
    {
        return mapped_lux;
    }

    deadband = (mode == IOT_APP_OPTICAL_MODE_MEGA) ?
        IOT_APP_OPTICAL_STA_ANCHOR_DEADBAND_MEGA :
        IOT_APP_OPTICAL_STA_ANCHOR_DEADBAND_OTHER;

    /*
     * 新STA候选已经完成算法、但动画尚未结束时，
     * 先用候选参考点模拟最终显示效果。
     * 这样动画结束检查到的就是正式保存后会显示的实际光强。
     */
    if (iot_app_optical_sta_pending.valid &&
        (iot_app_optical_sta_pending.mode == mode))
    {
        reference_adc = iot_app_optical_sta_pending.reference_adc;
        target_lux = iot_app_optical_sta_pending.target_lux;
    }
    else
    {
        if (!iot_app_optical_sta_mode[mode].valid)
        {
            return mapped_lux;
        }

        reference_adc = iot_app_optical_sta_mode[mode].reference_adc;
        target_lux = iot_app_optical_sta_mode[mode].target_lux;
    }

    diff = (adc >= reference_adc) ?
        (uint16_t)(adc - reference_adc) :
        (uint16_t)(reference_adc - adc);

    /*
     * 只在参考点附近钉住目标值。
     * 不对整条曲线增加大死区，避免小变化长期不响应后突然跳变。
     */
    if (target_lux > iot_app_optical_get_mode_lux_max(mode))
    {
        target_lux = iot_app_optical_get_mode_lux_max(mode);
    }

    if (mapped_lux > iot_app_optical_get_mode_lux_max(mode))
    {
        mapped_lux = iot_app_optical_get_mode_lux_max(mode);
    }

    if (diff <= deadband)
    {
        return target_lux;
    }

    return mapped_lux;
}


/**************************************************************************************************    
 *
 * 光强映射转换
 *
 **************************************************************************************************/
uint32_t Optical_ADC_To_Lux(uint32_t adc)
{
    uint32_t lux = 0;

    switch(iot_app_data_optical_current_mode)
    {
        case IOT_APP_OPTICAL_MODE_MEGA:
        {
            if (adc <= 90U){lux = adc * 240U / 90U;}
            else if (adc <= 250U){lux = 240U+ (adc - 90U) * 800U / 160U;}
            else if (adc <= 500U){lux = 1040U+ (adc - 250U) * 2560U / 250U;}
            else if (adc <= 715U){lux = 3600U+ (adc - 500U) * 2940U / 215U;}
            else{lux = 6540U+ (adc - 715U) * 3459U / 185U;}
            
            lux = lux *14 / 10;
            
            if (lux > 9999U){lux = 9999U;}
            break;
        }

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


 
 
/**************************************************************************************************    
 *
 * 原版滤波
 *

 * ADC 实际采样帧滤波
 *
 * 当前程序的真实采样结构不是“24 个周期 x 每周期 4 个同类点”。
 * 当前 ADC 是 TMR3 TRGO 触发的单通道转换，一个逻辑检测周期里
 * 主要使用 adc_data[0]、adc_data[1]、adc_data[2] 这 3 个点。
 *
 * 这 3 个点处于不同定时位置，不能把所有点混在一起做滑动平均。
 * 正确处理：
 * 1. slot0 只和历史 slot0 做滑动平均；
 * 2. slot1 只和历史 slot1 做滑动平均；
 * 3. slot2 只和历史 slot2 做滑动平均；
 * 4. 当前周期 3 个平滑点取中值，得到一个周期 ADC；
 * 5. 最近 24 个周期 ADC 排序，去掉最低 1/4 和最高 1/4，
 *    对中间 1/2 取平均。
 *
 * 不同模式周期不同，所以为了匹配周期时长不同模式的滤波是卡着周期长度来选择参数的
 ***************************************************************************************************/

#define IOT_APP_OPTICAL_FRAME_SLOT_COUNT              3U
#define IOT_APP_OPTICAL_SLOT_MOVING_AVG_WINDOW        5U
#define IOT_APP_OPTICAL_ROBUST_FRAME_COUNT            24U
#define IOT_APP_OPTICAL_ROBUST_TRIM_COUNT             (IOT_APP_OPTICAL_ROBUST_FRAME_COUNT / 4U)
#define IOT_APP_OPTICAL_ROBUST_VALID_COUNT            (IOT_APP_OPTICAL_ROBUST_FRAME_COUNT / 2U)

//= 不同模式的窗口大小和截取数量
#define IOT_APP_OPTICAL_OTHER_FILTER_WINDOW_SIZE    8U
#define IOT_APP_OPTICAL_OTHER_FILTER_TRIM_SIZE       2U
#define IOT_APP_OPTICAL_OTHER_FILTER_DEADBAND        3U

//= 其他模式滑动平均窗口
#define WINDOW_SIZE 5

/*
 * 1：每个周期内 3 个点取中值，抗单点毛刺能力更强。
 * 0：每个周期内 3 个点取平均，静态噪声会更低，但抗异常点弱一些。
 */
#define IOT_APP_OPTICAL_FRAME_REDUCE_USE_MEDIAN       1U

/*
 * 当前 ADC 最终结果死区。
 * 经过 24 周期截尾平均后，再吞掉 ±2 ADC 的细小显示/判断抖动。
 */
#define OPTICAL_ADC_RESULT_DEADBAND                   4U


typedef struct
{
    uint16_t data[IOT_APP_OPTICAL_SLOT_MOVING_AVG_WINDOW];
    uint32_t sum;
    uint8_t  index;
    uint8_t  count;
} optical_moving_avg_u16_t;

static optical_moving_avg_u16_t optical_slot_avg[IOT_APP_OPTICAL_FRAME_SLOT_COUNT];
static uint16_t optical_frame_adc_data[IOT_APP_OPTICAL_ROBUST_FRAME_COUNT];
static uint8_t  optical_frame_adc_index = 0U;
static uint8_t  optical_frame_adc_count = 0U;
static uint8_t  optical_adc_filter_mode_backup = 0xffU;

static uint32_t buffer[WINDOW_SIZE] = {0};
static uint32_t buffer_sum = 0;
static uint8_t  buffer_index = 0;
static uint8_t  buffer_init = 0;

/**************************************************************************************************    
 *
 * 多级k预测滤波补充（暂时没启用，时间太长超出mega周期，宏定义在单独文件里）
 *
 **************************************************************************************************/
static optical_composite_filter_t optical_composite_filter;

/*
 * 一级滤波 DeadBand 必须使用独立基准。
 * 不能再使用最终组合滤波输出作为下一次死区比较基准，
 * 否则二级低通会反过来改变原版一级死区行为。
 */
static uint32_t optical_adc_first_stage_deadband_value = 0U;
static uint8_t  optical_adc_first_stage_deadband_initialized = 0U;
/*
 * ATT 改变、模式改变时必须清空滤波历史。
 * 否则旧模式/旧 ATT 下的 ADC 会拖进新结果。
 */
 
static void optical_adc_robust_filter_reset(void)
{
    memset((uint8_t *)optical_slot_avg,
           0,
           sizeof(optical_slot_avg));

    memset((uint8_t *)optical_frame_adc_data,
           0,
           sizeof(optical_frame_adc_data));

    optical_frame_adc_index = 0U;
    optical_frame_adc_count = 0U;

    optical_adc_filter_mode_backup =
        iot_app_data_optical_current_mode;

    /*
     * 当前这一帧也丢弃，从下一个完整 3 点周期重新开始。
     */
    iot_app_optical_adc_data_index = 0U;
    iot_app_optical_adc_interrupt_count = 0U;
    
    optical_composite_filter_reset(&optical_composite_filter);
    optical_adc_first_stage_deadband_value = 0U;
    optical_adc_first_stage_deadband_initialized = 0U;
}


/*
 * 滑动平均
 */
static uint16_t optical_moving_avg_u16_push(optical_moving_avg_u16_t *avg,uint16_t new_sample)
{
    uint16_t div_count;

    if (avg == 0)
    {
        return new_sample;
    }

    if (avg->count < IOT_APP_OPTICAL_SLOT_MOVING_AVG_WINDOW)
    {
        avg->data[avg->index] = new_sample;
        avg->sum += new_sample;

        avg->index++;
        if (avg->index >= IOT_APP_OPTICAL_SLOT_MOVING_AVG_WINDOW)
        {
            avg->index = 0U;
        }

        avg->count++;
        div_count = avg->count;
    }
    else
    {
        avg->sum -= avg->data[avg->index];

        avg->data[avg->index] = new_sample;
        avg->sum += new_sample;

        avg->index++;
        if (avg->index >= IOT_APP_OPTICAL_SLOT_MOVING_AVG_WINDOW)
        {
            avg->index = 0U;
        }

        div_count = IOT_APP_OPTICAL_SLOT_MOVING_AVG_WINDOW;
    }

    return (uint16_t)((avg->sum + (div_count / 2U)) / div_count);
}


/*
 * 三点中值
 */
static uint16_t optical_median3_u16(uint16_t a,uint16_t b,uint16_t c)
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
 * 排序
 */
static void optical_sort_u16_ascending(uint16_t *data,uint8_t len)
{
    uint8_t i;
    uint8_t j;
    uint16_t key;

    if ((data == 0) || (len == 0U))
    {
        return;
    }

    for (i = 1U; i < len; i++)
    {
        key = data[i];
        j = i;

        while ((j > 0U) && (data[j - 1U] > key))
        {
            data[j] = data[j - 1U];
            j--;
        }

        data[j] = key;
    }
}


/*
 * 对最近 N 个周期 ADC 做24点截尾平均。
 */
static uint16_t optical_trimmed_mean_u16(const uint16_t *data,uint8_t count)
{
    uint16_t temp[IOT_APP_OPTICAL_ROBUST_FRAME_COUNT];
    uint8_t i;
    uint8_t trim_count;
    uint8_t start;
    uint8_t end;
    uint8_t valid_count;
    uint32_t sum;

    if ((data == 0) || (count == 0U))
    {
        return 0U;
    }

    if (count > IOT_APP_OPTICAL_ROBUST_FRAME_COUNT)
    {
        count = IOT_APP_OPTICAL_ROBUST_FRAME_COUNT;
    }

    for (i = 0U; i < count; i++)
    {
        temp[i] = data[i];
    }

    optical_sort_u16_ascending(temp, count);

    trim_count = count / 4U;

    start = trim_count;
    end = count - trim_count;

    if (end <= start)
    {
        start = 0U;
        end = count;
    }

    sum = 0U;
    valid_count = 0U;

    for (i = start; i < end; i++)
    {
        sum += temp[i];
        valid_count++;
    }

    if (valid_count == 0U)
    {
        return 0U;
    }

    return (uint16_t)((sum + (valid_count / 2U)) / valid_count);
}


/*
 * 输入：当前完整周期的 3 个 ADC 点。
 * 输出：经过“点位滑动平均 + 24 周期截尾平均”的 ADC。
 */
static uint16_t optical_adc_frame_filter_push(const uint16_t *slot_adc)
{
    uint8_t i;
    uint16_t slot_value[IOT_APP_OPTICAL_FRAME_SLOT_COUNT];
    uint16_t frame_adc;

    if (slot_adc == 0)
    {
        return (uint16_t)iot_app_data_optical_current_adc_value;
    }

    /*
     * 模式切换后，旧模式滤波数据必须丢弃。
     */
    if (optical_adc_filter_mode_backup !=
        iot_app_data_optical_current_mode)
    {
        optical_adc_robust_filter_reset();
    }

    /*
     * 每个采样点位独立滑动平均。
     */
    for (i = 0U; i < IOT_APP_OPTICAL_FRAME_SLOT_COUNT; i++)
    {
        slot_value[i] = optical_moving_avg_u16_push(&optical_slot_avg[i],slot_adc[i]);
    }

#if (IOT_APP_OPTICAL_FRAME_REDUCE_USE_MEDIAN != 0U)

    /*
     * 当前周期 3 个点取中值。
     */
    frame_adc = optical_median3_u16(slot_value[0],slot_value[1],slot_value[2]);

#else

    /*
     * 当前周期 3 个点取平均。
     */
    frame_adc = (uint16_t)(((uint32_t)slot_value[0] +(uint32_t)slot_value[1] +(uint32_t)slot_value[2] + 1U) / 3U);

#endif

    /*
     * 保存最近 24 个周期的 ADC。
     */
    optical_frame_adc_data[optical_frame_adc_index] = frame_adc;

    optical_frame_adc_index++;
    if (optical_frame_adc_index >= IOT_APP_OPTICAL_ROBUST_FRAME_COUNT)
    {
        optical_frame_adc_index = 0U;
    }

    if (optical_frame_adc_count < IOT_APP_OPTICAL_ROBUST_FRAME_COUNT)
    {
        optical_frame_adc_count++;
    }

    return optical_trimmed_mean_u16(optical_frame_adc_data,optical_frame_adc_count);
}


/*
 * 主截尾平均
 */
static uint16_t optical_adc_other_mode_trim_filter_push(uint16_t current_data)
{
    static uint16_t filter_data[
        IOT_APP_OPTICAL_OTHER_FILTER_WINDOW_SIZE];

    static uint8_t filter_index = 0U;
    static uint8_t filter_count = 0U;

    uint16_t sort_data[
        IOT_APP_OPTICAL_OTHER_FILTER_WINDOW_SIZE];

    uint32_t sum = 0U;
    uint16_t key;
    uint16_t output;

    uint8_t trim_count;
    uint8_t valid_count;
    uint8_t i;
    uint8_t j;

    /*
     * 新数据写入24点循环窗口。
     */
    filter_data[filter_index] = current_data;

    filter_index++;

    if (filter_index >=
        IOT_APP_OPTICAL_OTHER_FILTER_WINDOW_SIZE)
    {
        filter_index = 0U;
    }

    /*
     * 上电初期逐步填充窗口。
     */
    if (filter_count <
        IOT_APP_OPTICAL_OTHER_FILTER_WINDOW_SIZE)
    {
        filter_count++;
    }

    /*
     * 复制数据。
     * 排序副本，避免破坏原来的循环窗口顺序。
     */
    for (i = 0U; i < filter_count; i++)
    {
        sort_data[i] = filter_data[i];
    }

    /*
     * 插入排序：从小到大。
     */
    for (i = 1U; i < filter_count; i++)
    {
        key = sort_data[i];
        j = i;

        while ((j > 0U) &&
               (sort_data[j - 1U] > key))
        {
            sort_data[j] = sort_data[j - 1U];
            j--;
        }

        sort_data[j] = key;
    }

    /*
     * 按1/4比例截尾。
     *
     * 窗口满24点后：
     * trim_count = 24 / 4 = 6
     */
    trim_count = filter_count / 4U;

    valid_count =
        filter_count - (uint8_t)(trim_count * 2U);

    /*
     * 对中间有效数据求和。
     */
    for (i = trim_count;
         i < (uint8_t)(filter_count - trim_count);
         i++)
    {
        sum += sort_data[i];
    }

    if (valid_count > 0U)
    {
        /*
         * 四舍五入求平均。
         */
        output =
            (uint16_t)(
                (sum + (valid_count / 2U)) /
                valid_count);
    }
    else
    {
        output = current_data;
    }

    return output;
}
/*
 * 其他模式滑动平均
 */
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


/*
 * 其他模式截尾平均
 */
static uint16_t optical_adc_other_mode_filter_push(uint16_t current_data)
{
    uint32_t output;

    /*
     * 第一级：一阶平均。
     *
     * output =
     *     alpha × 当前值
     *   + (10 - alpha) × 上一次最终值
     */
    output =
        (uint32_t)IOT_APP_OPTICAL_FIRST_ORDER_FILTER_ALPHA *
        (uint32_t)current_data;

    output +=
        (uint32_t)(
            10U -
            IOT_APP_OPTICAL_FIRST_ORDER_FILTER_ALPHA) *
        (uint32_t)iot_app_data_optical_current_adc_value;

    /*
     * 除以10，并进行四舍五入。
     */
    output = (output + 5U) / 10U;

    /*
     * 第二级：原有滑动平均。
     */
    output = adc_filter((uint16_t)output);

    /*
     * 第三级：
     * 将滑动平均结果送入独立24点截尾平均。
     */
    output =
        optical_adc_other_mode_trim_filter_push(
            (uint16_t)output);

    /*
     * 第四级：最终ADC死区。
     *
     * 截尾结果与上一次最终ADC相差不超过2，
     * 则保持上一次的ADC值。
     */
    if (optical_abs_diff_u32(
            output,
            iot_app_data_optical_current_adc_value)
        <= IOT_APP_OPTICAL_OTHER_FILTER_DEADBAND)
    {
        output =
            iot_app_data_optical_current_adc_value;
    }

    /*
     * 这里只返回滤波结果。
     * 不在这里修改全局ADC值，
     * 后面仍由 optical_adc_result_apply() 统一更新。
     */
    return (uint16_t)output;
}

/**************************************************************************************************
 * 光强显示稳定 + 输出快速判断
 *
 * 1. iot_app_optical_trigger_lux：快速光强，用于输出判断，不走慢显示滤波
 * 2. iot_app_data_optical_current_lux：显示光强，走显示用慢跟随，避免1ADC抖动导致数码管大跳动
 * 3. ADC映射上下限不变，仍然保持原来的范围
 **************************************************************************************************/

#define OPTICAL_DISPLAY_ADC_DEADBAND      6U     // ±X ADC 内认为是抖动，不更新显示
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
        optical_display_adc_init = 1;                                           //== 是否初始化
        optical_display_mode_backup = iot_app_data_optical_current_mode;        //== 记录模式变化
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
        step = (abs_diff + 1U) >> 1;       //== 大变化每次跟随 1/2
    }
    else   //== 小变化
    {
        abs_diff -= OPTICAL_DISPLAY_ADC_DEADBAND;
        step = (abs_diff + OPTICAL_DISPLAY_ADC_SLOW_DIV - 1U) / OPTICAL_DISPLAY_ADC_SLOW_DIV;      //== adc差值+3/4

        if (step == 0U)
        {
            step = 1U;
        }
    }

    if (diff > 0)
    {
        optical_display_delta_adc += step;   //== 加上变化步长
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
    uint16_t mapped_lux;

    /* 快速原始光强：公共 ATT 闭环只读这个值。 */
    fast_lux = optical_delta_adc_to_lux_raw(delta_adc);
    fast_lux = optical_lux_limit_and_offset(fast_lux);
    iot_app_optical_raw_trigger_lux = fast_lux;

    /* 快速输出判断使用当前模式的 STA 映射。 */
    mapped_lux = optical_apply_peak_gain(fast_lux);
    iot_app_optical_trigger_lux =
        iot_app_optical_sta_anchor_apply(
            iot_app_data_optical_current_mode,
            (uint16_t)delta_adc,
            mapped_lux);

    /* 显示继续使用原来的 ADC 平滑。 */
    display_adc = optical_display_adc_smooth(delta_adc);
    display_lux = optical_delta_adc_to_lux_raw(display_adc);
    display_lux = optical_lux_limit_and_offset(display_lux);

    mapped_lux = optical_apply_peak_gain(display_lux);
    iot_app_data_optical_current_lux =
        iot_app_optical_sta_anchor_apply(
            iot_app_data_optical_current_mode,
            (uint16_t)display_adc,
            mapped_lux);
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

#if OPTICAL_ADC_ISR_TIME_TEST_ENABLE

    /*
     * 测试期间禁止正常程序操作NPN输出引脚。
     * NPN输出完全交给ADC中断测试代码控制。
     */
    return;

#else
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
#endif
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

/*************************************************
 * ADC 最终结果应用
 *
 * 输入：
 *   current_adc：已经滤波完成的接收 ADC 原值。
 *
 * 作用：
 *   1. 更新 iot_app_data_optical_current_adc_value；
 *   2. 计算 delta_adc；
 *   3. 转换 lux；
 *   4. 执行输出判断。
 *************************************************/
static void optical_adc_result_apply(uint32_t current_adc)
{
    uint16_t current_noise_value;
    uint32_t first_stage_adc;

    /*
     * current_adc 是原版一级滤波结果：
     * 点位滑动平均 + 周期中值 + 24 周期截尾平均。
     */
    first_stage_adc = current_adc;

    /*
     * 原版 DeadBand 仍然在一级滤波结果上生效。
     * 使用独立的一级基准，不能用最终组合滤波输出作为基准。
     */
    if (iot_app_data_optical_current_mode ==
    IOT_APP_OPTICAL_MODE_MEGA)
    {
        /*
         * MEGA 的 24 周期截尾结果在这里继续使用原来的死区。
         */
        if (optical_adc_first_stage_deadband_initialized == 0U)
        {
            optical_adc_first_stage_deadband_value =
                first_stage_adc;

            optical_adc_first_stage_deadband_initialized = 1U;
        }
        else if (optical_abs_diff_u32(
                     first_stage_adc,
                     optical_adc_first_stage_deadband_value)
                 <= OPTICAL_ADC_RESULT_DEADBAND)
        {
            first_stage_adc =
                optical_adc_first_stage_deadband_value;
        }
        else
        {
            optical_adc_first_stage_deadband_value =
                first_stage_adc;
        }
    }
    else
    {
        /*
         * SUPER/FINE/HSP 已经在公共函数中完成 ±2 死区，
         * 这里不再进行第二次死区处理。
         */
        optical_adc_first_stage_deadband_value =
            first_stage_adc;

        optical_adc_first_stage_deadband_initialized = 1U;
    }

    /*
     * 组合滤波输入是已经经过原版 DeadBand 的一级滤波值。
     * 窗口未满或处于快速状态时输出一级值；
     * 稳定状态输出 alpha=0.02 的二级低通值。
     */
    current_adc = optical_composite_filter_update(
        &optical_composite_filter,
        (uint16_t)first_stage_adc,
        iot_app_data_optical_current_mode);

    iot_app_data_optical_current_adc_value = current_adc;

    /* 数据转换：ADC 差值 -> 光强 lux。 */
    if (iot_app_data_vdd_adc_value >=
        iot_app_data_optical_current_adc_value)
    {
        iot_app_data_optical_delta_adc_value =
            iot_app_data_vdd_adc_value -
            iot_app_data_optical_current_adc_value;

        current_noise_value =
            iot_app_optical_adc_to_lux_table[
                iot_app_data_optical_current_mode].noise_value;

        if (iot_app_data_optical_delta_adc_value >=
            current_noise_value)
        {
            iot_app_data_optical_delta_adc_value -=
                current_noise_value;
        }
        else
        {
            iot_app_data_optical_delta_adc_value = 0U;
        }
    }
    else
    {
        iot_app_data_optical_delta_adc_value = 0U;
    }

    iot_app_data_optical_delta_voltage_mv =
        iot_app_data_optical_delta_adc_value;
    iot_app_data_optical_delta_voltage_mv *= 3300U;
    iot_app_data_optical_delta_voltage_mv /= 4095U;

    optical_update_lux_from_delta_adc(
        iot_app_data_optical_delta_adc_value);

    optical_output_control_update();
}





/*************************************************-*************************************************
*                                             FUNCTIONS
**************************************************-*****************^******************************/

#ifdef APM32F051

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
    uint16_t adc_value;
    uint32_t current_data;

#if OPTICAL_ADC_ISR_TIME_TEST_ENABLE
    /*
     * ADC 中断进入时拉高测试引脚。
     */
    HAL_NPN_OUT_ON();
#endif

    if (IOT_APP_OPTICAL_ADC_INTERRUPT_ACTIVE())
    {
        IOT_APP_OPTICAL_ADC_INTERRUPT_FLAG_CLEAR();

        iot_app_optical_adc_interrupt_count++;

        adc_value = IOT_APP_OPTICAL_ADC_VALUE();

        /*
         * 一个完整检测帧固定使用 3 个 ADC 点。
         *
         * 如果由于模式切换、ATT 改变或异常中断顺序
         * 导致索引越界，则从第 0 点重新开始。
         */
        if (iot_app_optical_adc_data_index >=
            IOT_APP_OPTICAL_FRAME_SLOT_COUNT)
        {
            iot_app_optical_adc_data_index = 0U;
        }

        /*
         * 保存当前 ADC 点。
         */
        iot_app_optical_adc_data[
            iot_app_optical_adc_data_index] = adc_value;

        iot_app_optical_adc_data_index++;

        /*
         * 收到完整的 3 个 ADC 点后才处理一帧。
         */
        if (iot_app_optical_adc_data_index >=
            IOT_APP_OPTICAL_FRAME_SLOT_COUNT)
        {
            uint16_t frame_adc;
        
            switch (iot_app_data_optical_current_mode)
            {
                case IOT_APP_OPTICAL_MODE_MEGA:
                {
                    /*
                     * MEGA：
                     * 3 个点位独立滑动平均
                     * + 周期中值
                     * + 24 周期截尾平均。
                     */
                    current_data =
                        optical_adc_frame_filter_push(
                            iot_app_optical_adc_data);

                    break;
                }

                case IOT_APP_OPTICAL_MODE_SUPER:
                case IOT_APP_OPTICAL_MODE_FINE:
                case IOT_APP_OPTICAL_MODE_HIGH_SPEED:
                {
                    /*
                     * 其他模式先对当前帧的 3 个 ADC 点求平均。
                     *
                     * 使用 uint32_t 累加，防止三个 ADC 相加时
                     * 使用 uint16_t 发生溢出。
                     */
                    frame_adc =
                        (uint16_t)(
                            ((uint32_t)iot_app_optical_adc_data[0] +
                             (uint32_t)iot_app_optical_adc_data[1] +
                             (uint32_t)iot_app_optical_adc_data[2] +
                             1U) /
                            3U);

                    /*
                     * 一阶平均
                     * + adc_filter() 滑动平均
                     * + ±2 ADC 死区。
                     */
                    current_data =
                        optical_adc_other_mode_filter_push(
                            frame_adc);

                    break;
                }

                default:
                {
                    /*
                     * 模式异常时采用当前帧三点平均，
                     * 避免 current_data 未初始化。
                     */
                    frame_adc =
                        (uint16_t)(
                            ((uint32_t)iot_app_optical_adc_data[0] +
                             (uint32_t)iot_app_optical_adc_data[1] +
                             (uint32_t)iot_app_optical_adc_data[2] +
                             1U) /
                            3U);

                    current_data = frame_adc;

                    break;
                }
            }

            /*
             * 当前周期处理完成。
             */
            iot_app_optical_adc_data_index = 0U;
            iot_app_optical_adc_read_vdd_count = 0U;
            iot_app_optical_adc_interrupt_count = 0U;

            /*
             * 应用 ADC 结果，进行差值、Lux 映射和输出判断。
             */
            optical_adc_result_apply(current_data);
        }
    }

    IOT_APP_OPTICAL_ADC_INTERRUPT_FLAG_CLEAR_ALL();

#if OPTICAL_ADC_ISR_TIME_TEST_ENABLE
    /*
     * ADC 中断退出时拉低测试引脚。
     */
    HAL_NPN_OUT_OFF();
#endif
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
        
        /* PA6: TMR3_CH1, used to observe ADC TRGO point */
//        GPIO_ConfigStruct.mode    = GPIO_MODE_AF;
//        GPIO_ConfigStruct.outtype = GPIO_OUT_TYPE_PP;
//        GPIO_ConfigStruct.pin     = GPIO_PIN_6;
//        GPIO_ConfigStruct.pupd    = GPIO_PUPD_NO;
//        GPIO_ConfigStruct.speed   = GPIO_SPEED_50MHz;
//        GPIO_Config(GPIOA, &GPIO_ConfigStruct);
//        GPIO_ConfigPinAF(GPIOA, GPIO_PIN_SOURCE_6, GPIO_AF_PIN1);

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
        OCcongigStruct.Pulse = 144;                                      /* Set compare value, 120 -> 2.5us */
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
        OCcongigStruct.OC_OutputState = TMR_OUTPUT_STATE_ENABLE;        /* Enable CH3 ouput */
        OCcongigStruct.OC_Polarity  = TMR_OC_POLARITY_LOW;              /* CH3  polarity is low */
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
    /*
     * 外部手动修改 ATT 时，只让当前模式的 STA 单点记录失效。
     * 公共逼近运行、饱和消除启用、模式恢复参考 ATT 时均不会误清除。
     */
    if ((mode < IOT_APP_OPTICAL_MODE_MAX) &&
        (iot_app_optical_sta_function.enabled) &&
        (!iot_app_optical_peak_ctrl.running) &&
        (!iot_app_data_peak_reduction_flag) &&
        (iot_app_optical_sta_mode[mode].valid) &&
        (value != iot_app_optical_sta_mode[mode].reference_att))
    {
        memset((uint8_t *)&iot_app_optical_sta_mode[mode],
               0,
               sizeof(iot_app_optical_sta_mode[mode]));
        iot_app_optical_peak_gain_restore(0U);
        iot_app_optical_sta_nv_store();
    }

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


    /*
     * ATT/PWM 实际改变后，接收 ADC 的滤波历史必须清空。
     * 否则 24 周期截尾平均里会混入旧光强，
     * 饱和消除和手动调 ATT 时都会出现响应拖尾。
     */
    {
        static uint16_t last_pwm_cc_value = 0xffffU;

        if (last_pwm_cc_value != iot_app_optical_timer14_pwm_cc_value)
        {
            last_pwm_cc_value = iot_app_optical_timer14_pwm_cc_value;
            optical_adc_robust_filter_reset();
        }
    }
}

void iot_app_optical_set_mode(uint8_t auto_next, uint8_t mode)
{
    static uint8_t applied_mode = 0xffU;
    uint8_t old_mode;
    int8_t current_att;

    old_mode = (applied_mode < IOT_APP_OPTICAL_MODE_MAX) ?
        applied_mode : iot_app_data_optical_current_mode;

    if (auto_next)
    {
        mode = (uint8_t)((old_mode + 1U) % IOT_APP_OPTICAL_MODE_MAX);
    }

    if (mode >= IOT_APP_OPTICAL_MODE_MAX)
    {
        mode = IOT_APP_DATA_DEFAULT_OPTICAL_MODE;
    }

    /* 模式改变前先按来源取消未完成的调整。 */
    if ((((iot_app_optical_peak_ctrl.running) &&
          (iot_app_optical_peak_ctrl.mode != mode))) ||
        (iot_app_optical_sta_pending.valid &&
         (iot_app_optical_sta_pending.mode != mode)))
    {
        iot_app_optical_peak_cancel();
    }

    /* 已完成但仍保持开启的饱和消除不跨模式继承。 */
    if ((old_mode != mode) && iot_app_data_peak_reduction_flag)
    {
        iot_app_optical_peak_reduction_enable(false);
    }

    iot_app_data_optical_current_mode = mode;

    switch (mode)
    {
        case IOT_APP_OPTICAL_MODE_HIGH_SPEED:
            iot_app_optical_timer3_period_short =
                IOT_APP_OPTICAL_ATT_PERIOD_VALUE_25US;
            iot_app_optical_timer3_period_long =
                IOT_APP_OPTICAL_ATT_PERIOD_VALUE_50US;
            break;

        case IOT_APP_OPTICAL_MODE_FINE:
        case IOT_APP_OPTICAL_MODE_SUPER:
            iot_app_optical_timer3_period_short =
                IOT_APP_OPTICAL_ATT_PERIOD_VALUE_50US;
            iot_app_optical_timer3_period_long =
                IOT_APP_OPTICAL_ATT_PERIOD_VALUE_100US;
            break;

        case IOT_APP_OPTICAL_MODE_MEGA:
            iot_app_optical_timer3_period_short =
                IOT_APP_OPTICAL_ATT_PERIOD_VALUE_100US;
            iot_app_optical_timer3_period_long =
                IOT_APP_OPTICAL_ATT_PERIOD_VALUE_200US;
            break;

        default:
            break;
    }

    /*
     * STA 总开关开启期间，第一次进入该模式时先保存原 ATT，
     * 再决定是否恢复该模式已有的 STA 标定。
     */
    iot_app_optical_sta_function_capture_mode(mode);

    /*
     * 模式切换不删除 STA：
     * 总开关开启且有记录时，恢复该模式自己的 ATT 和比例；
     * 总开关关闭或没有记录时，使用原始映射。
     */
    iot_app_optical_sta_apply_mode(mode);

    if (iot_app_optical_sta_function.enabled &&
        iot_app_optical_sta_mode[mode].valid &&
        (!iot_app_data_peak_reduction_flag))
    {
        current_att = iot_app_optical_sta_mode[mode].reference_att;
    }
    else
    {
        current_att = iot_app_data_optical_current_att;
        if (iot_app_data_optical_auto_adjust_att < 0)
        {
            current_att = iot_app_data_optical_auto_adjust_att;
        }
    }

    iot_app_optical_set_att(mode, current_att);
    applied_mode = mode;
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
        ADC_ConfigChannel(ADC_CHANNEL_9, ADC_SAMPLE_TIME_7_5);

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
            if ((iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_NORMAL) &&
                iot_app_optical_sta_function_is_enabled())
            {
                #ifdef _IOT_APP_OPTICAL_H
                iot_app_optical_sta_target_set_enable(true);
                #endif
            }
            /* STA 总开关关闭时，PRESET 按键直接忽略。 */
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
 * 恢复出厂设置时，彻底关闭 STA 和饱和消除对系统的影响。
 *
 * 清除内容：
 * 1. 停止逼近算法事件；
 * 2. 清除算法运行状态；
 * 3. 关闭饱和消除运行及完成标志；
 * 4. 清除 STA/饱和消除建立的软件增益；
 * 5. 恢复默认 ATT，取消自动 ATT 的调整结果。
 */
void iot_app_optical_peak_factory_reset(void)
{
#ifdef _IOT_APP_DISPLAY_H
    /* 恢复出厂时若STA动画仍在运行，先释放显示状态。 */
    iot_app_display_sta_running_finish();
#endif

    IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_STOP();

    memset((uint8_t *)&iot_app_optical_peak_ctrl,
           0,
           sizeof(iot_app_optical_peak_ctrl));

    iot_app_optical_peak_ctrl.state = IOT_APP_OPTICAL_PEAK_STATE_IDLE;
    iot_app_optical_peak_ctrl.source = IOT_APP_OPTICAL_ADJUST_SOURCE_NONE;

    iot_app_data_peak_reduction_flag =
        IOT_APP_DATA_DEFAULT_PEAK_REDUCTION_FLAG;
    iot_app_data_peak_reduction_finish_flag =
        IOT_APP_DATA_DEFAULT_PEAK_REDUCTION_FINISH_FLAG;
    iot_app_data_peak_reduction_last_att =
        IOT_APP_DATA_DEFAULT_PEAK_REDUCTION_LAST_ATT;

    memset((uint8_t *)&iot_app_optical_sta_function,
           0,
           sizeof(iot_app_optical_sta_function));
    iot_app_optical_sta_function.enabled =
        IOT_APP_OPTICAL_STA_FUNCTION_DEFAULT_ENABLE;
    iot_app_optical_sta_function_nv_store();

    iot_app_optical_sta_clear_all();

    iot_app_data_optical_auto_adjust_att =
        IOT_APP_DATA_DEFAULT_AUTO_ADJUST_ATT;
    iot_app_data_optical_current_att = IOT_APP_DATA_DEFAULT_ATT;
    iot_app_data_optical_current_att_backup =
        IOT_APP_DATA_DEFAULT_AUTO_ADJUST_ATT;

    iot_app_optical_set_att(
        iot_app_data_optical_current_mode,
        iot_app_data_optical_auto_adjust_att);

    iot_app_optical_peak_reduction_lux = 0U;
}


/**************************************************************************************************
 *                                         GIAN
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

/* 获取增益 */
uint16_t iot_app_optical_peak_gain_get(void)
{
    return iot_app_optical_peak_gain_percent_x100;
}

/* 把传入的值设定到增益变量，超出上限就清除*/
void iot_app_optical_peak_gain_restore(uint16_t gain_percent_x100)
{
    if (gain_percent_x100 == 0U)
    {
        iot_app_optical_peak_gain_clear();
    }
    else if (gain_percent_x100 <=
             (uint16_t)IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_MAX)
    {
        iot_app_optical_peak_gain_percent_x100 = gain_percent_x100;
    }
    else
    {
        /* 旧NV或异常数据超过6倍时，按关闭补偿处理。 */
        iot_app_optical_peak_gain_clear();
    }
}

/**************************************************************************************************
 *                                         PEAK FLASH SAVE
 **************************************************************************************************/
/*
 * 将“进入饱和消除前”的历史 ATT 和增益打包到一个 uint32_t，
 * 由 iot_app_common_data.c 放入现有 NV 数组的 data[19]。
 *
 * 只有真正由饱和消除入口建立的历史才允许保存；
 * STA 共用算法但 history_persist_enable 保持 0，不受此次修改影响。
 */
uint32_t iot_app_optical_peak_history_nv_get(void)
{
    uint32_t packed_history;

    if ((!iot_app_optical_peak_ctrl.history_valid) ||
        (!iot_app_optical_peak_ctrl.history_persist_enable) ||
        (!iot_app_data_peak_reduction_flag))
    {
        return 0U;
    }

    packed_history =
        ((uint32_t)(uint8_t)iot_app_optical_peak_ctrl.pre_att) |
        ((uint32_t)iot_app_optical_peak_ctrl.pre_gain_percent_x100 <<
            IOT_APP_OPTICAL_PEAK_HISTORY_NV_GAIN_SHIFT) |
        (IOT_APP_OPTICAL_PEAK_HISTORY_NV_MAGIC <<
            IOT_APP_OPTICAL_PEAK_HISTORY_NV_MAGIC_SHIFT);

    return packed_history;
}

/*
 * 上电后从 data[19] 恢复历史 ATT、历史增益和有效标志。
 *
 * 注意：这里只恢复“退出饱和消除时需要使用的历史备份”，
 * 当前正在生效的 ATT 和增益仍由 data[5]、data[18] 按原流程恢复。
 */
void iot_app_optical_peak_history_nv_restore(uint32_t packed_history)
{
    uint8_t magic;
    int8_t history_att;
    uint16_t history_gain_percent_x100;

    magic = (uint8_t)(
        packed_history >> IOT_APP_OPTICAL_PEAK_HISTORY_NV_MAGIC_SHIFT);

    history_att = (int8_t)(uint8_t)(packed_history & 0xffUL);

    history_gain_percent_x100 = (uint16_t)(
        (packed_history >> IOT_APP_OPTICAL_PEAK_HISTORY_NV_GAIN_SHIFT) &
        0xffffUL);

    if ((!iot_app_data_peak_reduction_flag) ||
        (magic != (uint8_t)IOT_APP_OPTICAL_PEAK_HISTORY_NV_MAGIC) ||
        (history_att < IOT_APP_OPTICAL_PEAK_ATT_MIN) ||
        (history_att > IOT_APP_OPTICAL_PEAK_ATT_MAX) ||
        ((history_gain_percent_x100 != 0U) &&
         ((history_gain_percent_x100 <
           IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_MIN) ||
          (history_gain_percent_x100 >
           IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_MAX))))
    {
        iot_app_optical_peak_ctrl.pre_att = 0;
        iot_app_optical_peak_ctrl.pre_gain_percent_x100 = 0U;
        iot_app_optical_peak_ctrl.history_valid = 0U;
        iot_app_optical_peak_ctrl.history_persist_enable = 0U;
        return;
    }

    iot_app_optical_peak_ctrl.pre_att = history_att;
    iot_app_optical_peak_ctrl.pre_gain_percent_x100 =
        history_gain_percent_x100;
    iot_app_optical_peak_ctrl.history_valid = 1U;
    iot_app_optical_peak_ctrl.history_persist_enable = 1U;

    /* data[3] 已先恢复当前功率模式，因此这里补回历史所属模式。 */
    iot_app_optical_peak_ctrl.mode = iot_app_data_optical_current_mode;
}


/*
 * 恢复进入本轮饱和消除/STA 前的历史 ATT 和历史增益。
 *
 * 注意：
 * 1. auto_adjust_att 保存完整 ATT，允许为负数；
 * 2. current_att 仍只保存菜单可显示的 0~100，负 ATT 时显示 0；
 * 3. 真正下发硬件时必须使用 restore_att，不能使用被钳位为 0 的 current_att；
 * 4. 增益恢复进入前的值，不再无条件清零。
 */
static void iot_app_optical_peak_restore_history(void)
{
    int8_t restore_att;
    uint8_t restore_mode;

    if (!iot_app_optical_peak_ctrl.history_valid)
    {
        return;
    }

    restore_att = iot_app_optical_peak_ctrl.pre_att;
    restore_mode = iot_app_optical_peak_ctrl.mode;

    if (restore_mode >= IOT_APP_OPTICAL_MODE_MAX)
    {
        restore_mode = iot_app_data_optical_current_mode;
    }

    iot_app_data_optical_auto_adjust_att = restore_att;
    iot_app_data_optical_current_att = (restore_att < 0) ? 0 : restore_att;
    iot_app_data_optical_current_att_backup = restore_att;

    /* 使用进入功能时记录的模式，避免模式切换时下发到错误模式。 */
    iot_app_optical_set_att(restore_mode, restore_att);
    iot_app_optical_peak_ctrl.current_att = restore_att;

    if (iot_app_optical_sta_function.enabled)
    {
        iot_app_optical_peak_gain_restore(
            iot_app_optical_peak_ctrl.pre_gain_percent_x100);
    }
    else
    {
        /* STA 总开关已关闭，禁止历史恢复重新激活 STA 映射。 */
        iot_app_optical_peak_gain_restore(0U);
    }

    iot_app_optical_peak_ctrl.history_valid = 0U;
    iot_app_optical_peak_ctrl.history_persist_enable = 0U;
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
static void iot_app_optical_peak_gain_build(uint16_t target_lux,uint16_t final_lux)
{
    uint32_t gain_percent_x100;

    iot_app_optical_peak_gain_clear();

    if ((target_lux == 0U) || (final_lux == 0U))
    {
        return;
    }

    gain_percent_x100 =
        (((uint32_t)target_lux *
          IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_SCALE) +
         ((uint32_t)final_lux / 2U)) /
        (uint32_t)final_lux;

    if (gain_percent_x100 < IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_MIN)
    {
        gain_percent_x100 = IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_MIN;
    }
    else if (gain_percent_x100 > IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_MAX)
    {
        gain_percent_x100 = IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_MAX;
    }

    /* 100.00% 不需要保存，0 表示原样映射。 */
    if (gain_percent_x100 == IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_SCALE)
    {
        return;
    }

    iot_app_optical_peak_gain_percent_x100 =
        (uint16_t)gain_percent_x100;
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
    uint8_t mode;
    uint16_t target_lux;
    uint16_t gain_percent_x100;
    uint16_t mode_lux_max;
    uint32_t corrected_lux;

    mode = iot_app_data_optical_current_mode;

    if ((mode >= IOT_APP_OPTICAL_MODE_MAX) ||
        (!iot_app_optical_sta_function.enabled) ||
        (iot_app_data_peak_reduction_flag) ||
        (iot_app_optical_peak_ctrl.running))
    {
        return lux;
    }

    mode_lux_max = iot_app_optical_get_mode_lux_max(mode);

    if (iot_app_optical_sta_pending.valid &&
        (iot_app_optical_sta_pending.mode == mode))
    {
        target_lux = iot_app_optical_sta_pending.target_lux;
        gain_percent_x100 =
            iot_app_optical_sta_pending.gain_percent_x100;
    }
    else
    {
        if (!iot_app_optical_sta_mode[mode].valid)
        {
            return lux;
        }

        target_lux = iot_app_optical_sta_mode[mode].target_lux;
        gain_percent_x100 =
            iot_app_optical_sta_mode[mode].gain_percent_x100;
    }

    if (target_lux == 0U)
    {
        return 0U;
    }

    if (gain_percent_x100 == 0U)
    {
        return lux;
    }

    corrected_lux =
        (((uint32_t)lux *
          (uint32_t)gain_percent_x100) +
         (IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_SCALE / 2U)) /
        IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_SCALE;

    /* 必须按当前功率模式量程截断。 */
    if (corrected_lux > mode_lux_max)
    {
        corrected_lux = mode_lux_max;
    }

    return (uint16_t)corrected_lux;
}


/**************************************************************************************************
 * 饱和消除：使用：iot_app_optical_trigger_lux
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
 * 获取指定模式STA参考光强的可信范围。
 *
 * 调用处使用 <=min 或 >=max 判失败，所以上下边界本身不允许。
 */
static uint8_t iot_app_optical_sta_get_reference_lux_range(uint8_t mode,uint16_t *min_lux,uint16_t *max_lux)
{
    if ((min_lux == NULL) || (max_lux == NULL))
    {
        return 0U;
    }

    switch (mode)
    {
    case IOT_APP_OPTICAL_MODE_MEGA:
        *min_lux = IOT_APP_OPTICAL_STA_REFERENCE_LUX_MIN_MEGA;
        *max_lux = IOT_APP_OPTICAL_STA_REFERENCE_LUX_MAX_MEGA;
        return 1U;

    case IOT_APP_OPTICAL_MODE_SUPER:
        *min_lux = IOT_APP_OPTICAL_STA_REFERENCE_LUX_MIN_SUPER;
        *max_lux = IOT_APP_OPTICAL_STA_REFERENCE_LUX_MAX_SUPER;
        return 1U;

    case IOT_APP_OPTICAL_MODE_FINE:
        *min_lux = IOT_APP_OPTICAL_STA_REFERENCE_LUX_MIN_FINE;
        *max_lux = IOT_APP_OPTICAL_STA_REFERENCE_LUX_MAX_FINE;
        return 1U;

    case IOT_APP_OPTICAL_MODE_HIGH_SPEED:
        *min_lux = IOT_APP_OPTICAL_STA_REFERENCE_LUX_MIN_HSP;
        *max_lux = IOT_APP_OPTICAL_STA_REFERENCE_LUX_MAX_HSP;
        return 1U;

    default:
        *min_lux = 0U;
        *max_lux = 0U;
        return 0U;
    }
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
 * 返回三点中值所在的原始采样下标。
 *
 * 这样 reference_adc 与 median_lux 来自同一个采样时刻，
 * 避免旧代码用“中值 Lux + 第三次 ADC”造成锚点不对应。
 */
static uint8_t iot_app_optical_peak_median3_index(uint16_t a,uint16_t b,uint16_t c)
{
    if (((a >= b) && (a <= c)) ||
        ((a >= c) && (a <= b)))
    {
        return 0U;
    }

    if (((b >= a) && (b <= c)) ||
        ((b >= c) && (b <= a)))
    {
        return 1U;
    }

    return 2U;
}


/*
 * 返回三次样本的最大值 - 最小值。
 *
 * 用来判断当前 ATT 下的快速光强是否已经稳定。
 */
static uint16_t iot_app_optical_peak_span3(uint16_t a,uint16_t b,uint16_t c)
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
static void iot_app_optical_peak_update_best(uint16_t fast_lux,uint16_t fast_adc)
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
        iot_app_optical_peak_ctrl.best_valid = 1U;
        iot_app_optical_peak_ctrl.best_att =
            iot_app_optical_peak_ctrl.current_att;
        iot_app_optical_peak_ctrl.best_lux = fast_lux;
        iot_app_optical_peak_ctrl.best_adc = fast_adc;
        iot_app_optical_peak_ctrl.best_error = error;
    }
}



/*
 * STA 本次设定失败的统一退出入口。
 *
 * 失败时必须做到：
 * 1. 恢复进入 STA 前的 ATT 和旧软件比例；
 * 2. 不覆盖原来已经保存的 STA 单点记录；
 * 3. 停止公共 ATT 调节事件并复位状态机；
 * 4. 通知显示层显示“STA FAIL”。
 */
static void iot_app_optical_sta_finish_failed(void)
{
    /* 候选STA尚未正式保存，失败时直接丢弃。 */
    iot_app_optical_sta_pending_clear();
    iot_app_optical_peak_restore_history();

    iot_app_optical_peak_ctrl.running = 0U;
    iot_app_optical_peak_ctrl.state = IOT_APP_OPTICAL_PEAK_STATE_IDLE;
    iot_app_optical_peak_ctrl.source = IOT_APP_OPTICAL_ADJUST_SOURCE_NONE;

    iot_app_data_peak_reduction_finish_flag = 0U;
    IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_STOP();

#ifdef _IOT_APP_DISPLAY_H
    iot_app_display_sta_failed_show();
#endif
}

/*
 * STA 最终确认通过后提交标定结果。
 *
 * finish_lux / finish_adc 必须来自最终锁定 ATT 下重新采集的同一组中值样本，
 * 不再使用搜索途中保存的历史 best_lux / best_adc 直接落盘。
 */
static void iot_app_optical_sta_commit(uint16_t finish_lux,uint16_t finish_adc)
{
    uint8_t mode;
    int8_t final_att;
    uint16_t requested_lux;
    uint16_t sta_reference_lux_min = 0U;
    uint16_t sta_reference_lux_max = 0U;
    uint8_t sta_reference_range_valid;
    uint32_t gain_percent_x100;
    uint32_t corrected_lux;

    mode = iot_app_optical_peak_ctrl.mode;
    final_att = iot_app_optical_peak_limit_att(
        iot_app_optical_peak_ctrl.current_att);

    if (mode >= IOT_APP_OPTICAL_MODE_MAX)
    {
        mode = iot_app_data_optical_current_mode;
    }

    sta_reference_range_valid =
        iot_app_optical_sta_get_reference_lux_range(
            mode,
            &sta_reference_lux_min,
            &sta_reference_lux_max);

    if ((!iot_app_optical_sta_function.enabled) ||
        (!iot_app_optical_peak_ctrl.best_valid) ||
        (!sta_reference_range_valid) ||
        (finish_adc == 0U) ||
        (finish_lux <= sta_reference_lux_min) ||
        (finish_lux >= sta_reference_lux_max) ||
        (finish_lux >= iot_app_optical_peak_ctrl.saturation_lux))
    {
        iot_app_optical_sta_finish_failed();
        return;
    }

    requested_lux = iot_app_optical_peak_ctrl.requested_lux;
    if (requested_lux > iot_app_optical_get_mode_lux_max(mode))
    {
        requested_lux = iot_app_optical_get_mode_lux_max(mode);
    }

    gain_percent_x100 =
        (((uint32_t)requested_lux *
          IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_SCALE) +
         ((uint32_t)finish_lux / 2UL)) /
        (uint32_t)finish_lux;

    if ((gain_percent_x100 < IOT_APP_OPTICAL_STA_GAIN_PERCENT_MIN) ||
        (gain_percent_x100 > IOT_APP_OPTICAL_STA_GAIN_PERCENT_MAX))
    {
        iot_app_optical_sta_finish_failed();
        return;
    }

    /*
     * 在真正保存前反算一次补偿结果。
     * 只有整数定点计算后仍能到达 requested_lux（必须精确等于目标值），
     * 才把本轮STA判为成功。
     */
    corrected_lux =
        (((uint32_t)finish_lux * gain_percent_x100) +
         (IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_SCALE / 2UL)) /
        IOT_APP_OPTICAL_PEAK_GAIN_PERCENT_SCALE;

    if (corrected_lux >
        (uint32_t)iot_app_optical_get_mode_lux_max(mode))
    {
        corrected_lux =
            (uint32_t)iot_app_optical_get_mode_lux_max(mode);
    }

    if (optical_abs_diff_u32(corrected_lux, requested_lux) >
        IOT_APP_OPTICAL_STA_FINAL_OUTPUT_TOLERANCE)
    {
        iot_app_optical_sta_finish_failed();
        return;
    }

    iot_app_optical_peak_gain_build(requested_lux, finish_lux);

    /*
     * 这里只建立候选记录并让候选比例/锚点先实际运行，
     * 不覆盖原STA记录，也不写NV。
     * 动画结束时确认实际显示值仍等于目标值后才正式提交。
     */
    iot_app_optical_sta_pending_clear();
    iot_app_optical_sta_pending.mode = mode;
    iot_app_optical_sta_pending.reference_att = final_att;
    iot_app_optical_sta_pending.reference_adc = finish_adc;
    iot_app_optical_sta_pending.target_lux = requested_lux;
    iot_app_optical_sta_pending.gain_percent_x100 =
        iot_app_optical_peak_gain_get();
    iot_app_optical_sta_pending.finish_lux = finish_lux;
    iot_app_optical_sta_pending.valid = 1U;

    /* 当前帧先同步目标；后续ADC刷新会验证候选映射的真实结果。 */
    iot_app_optical_trigger_lux = requested_lux;
    iot_app_data_optical_current_lux = requested_lux;
    iot_app_data_peak_reduction_finish_flag = 0U;
    iot_app_optical_peak_reduction_lux = finish_lux;

    iot_app_optical_peak_ctrl.running = 0U;
    iot_app_optical_peak_ctrl.state = IOT_APP_OPTICAL_PEAK_STATE_IDLE;

    /*
     * source继续保留STA，直到动画结束正式成功或失败，
     * 这样模式切换/关闭总开关仍能识别并回退本次候选。
     */
    iot_app_optical_peak_ctrl.source = IOT_APP_OPTICAL_ADJUST_SOURCE_STA;

    IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_STOP();

    /*
     * STA算法已经完成，立即执行最终显示值校验。
     *
     * 校验成功：
     *   1. 正式保存本次STA；
     *   2. 立即关闭动画；
     *   3. 恢复主页显示。
     *
     * 校验失败：
     *   iot_app_optical_sta_animation_finish_validate()
     *   内部会恢复旧ATT、旧比例并显示 STA FAIL。
     */
    #ifdef _IOT_APP_DISPLAY_H
    if (iot_app_optical_sta_animation_finish_validate())
    {
        /*
         * V9中的 running_finish() 带动画结束许可锁，
         * 这里直接使用现有 abort() 关闭显示动画。
         * 它只负责停止动画并恢复主页，不会修改STA结果。
         */
        iot_app_display_sta_running_finish();
    }
    #else
    (void)iot_app_optical_sta_animation_finish_validate();
    #endif
}


/*
 * 完成饱和消除或进入STA最终锁定确认。
 *
 * 饱和消除：仍按原逻辑锁定 best_att 后立即结束；
 * STA：搜索结束只选定 final_att，不直接保存，必须重新稳定采样确认。
 */
static void iot_app_optical_peak_finish(void)
{
    uint8_t source;
    uint8_t mode;
    int8_t final_att;
    uint16_t finish_lux;

    source = iot_app_optical_peak_ctrl.source;
    mode = iot_app_optical_peak_ctrl.mode;

    if (source == IOT_APP_OPTICAL_ADJUST_SOURCE_STA)
    {
        /*
         * 没有有效best点时不能进入软件补偿，直接失败。
         */
        if (!iot_app_optical_peak_ctrl.best_valid)
        {
            iot_app_optical_sta_finish_failed();
            return;
        }

        final_att = iot_app_optical_peak_limit_att(
            iot_app_optical_peak_ctrl.best_att);

        if (mode >= IOT_APP_OPTICAL_MODE_MAX)
        {
            mode = iot_app_data_optical_current_mode;
        }

        /*
         * 关键修复：重新写入最终ATT并重新等待滤波链稳定。
         * 搜索期间的best_lux只用于选ATT，不再直接用于建立STA比例。
         */
        iot_app_data_optical_auto_adjust_att = final_att;
        iot_app_data_optical_current_att = (final_att < 0) ? 0 : final_att;
        iot_app_data_optical_current_att_backup = final_att;
        iot_app_optical_peak_ctrl.current_att = final_att;
        iot_app_optical_set_att(mode, final_att);

        iot_app_optical_peak_ctrl.settle_tick = 0U;
        iot_app_optical_peak_ctrl.sample_count = 0U;
        iot_app_optical_peak_ctrl.sta_final_confirm_count = 0U;
        iot_app_optical_peak_ctrl.sta_final_lux = 0U;
        iot_app_optical_peak_ctrl.sta_final_adc = 0U;
        iot_app_optical_peak_ctrl.state =
            IOT_APP_OPTICAL_PEAK_STATE_STA_FINAL_WAIT_SETTLE;
        return;
    }

    /* 饱和消除保持原来的完成方式。 */
    if (iot_app_optical_peak_ctrl.best_valid)
    {
        final_att = iot_app_optical_peak_ctrl.best_att;
        finish_lux = iot_app_optical_peak_ctrl.best_lux;
    }
    else
    {
        final_att = iot_app_optical_peak_ctrl.current_att;
        finish_lux = iot_app_optical_raw_trigger_lux;
    }

    final_att = iot_app_optical_peak_limit_att(final_att);

    iot_app_data_optical_auto_adjust_att = final_att;
    iot_app_data_optical_current_att = (final_att < 0) ? 0 : final_att;
    iot_app_data_optical_current_att_backup = final_att;

    if (mode >= IOT_APP_OPTICAL_MODE_MAX)
    {
        mode = iot_app_data_optical_current_mode;
    }

    iot_app_optical_set_att(mode, final_att);
    iot_app_optical_peak_ctrl.current_att = final_att;

    iot_app_optical_peak_gain_clear();
    iot_app_optical_peak_reduction_lux = finish_lux;

    if (iot_app_data_peak_reduction_flag)
    {
        iot_app_data_peak_reduction_finish_flag = 1U;
    }

    iot_app_optical_peak_ctrl.running = 0U;
    iot_app_optical_peak_ctrl.state = IOT_APP_OPTICAL_PEAK_STATE_IDLE;
    iot_app_optical_peak_ctrl.source = IOT_APP_OPTICAL_ADJUST_SOURCE_NONE;

    IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_STOP();
    iot_app_data_flash_store();
}



/*
 * 取消时保留已找到的 best_att。
 */
static void iot_app_optical_peak_cancel(void)
{
    uint8_t source;
    uint8_t sta_cancel;

    source = iot_app_optical_peak_ctrl.source;
    sta_cancel = (uint8_t)(((source == IOT_APP_OPTICAL_ADJUST_SOURCE_STA) ||
                            iot_app_optical_sta_pending.valid) ? 1U : 0U);

    /*
     * 取消、异常退出或模式切换：丢弃未提交候选，
     * 恢复进入前完整 ATT 和 STA 比例。
     */
    iot_app_optical_sta_pending_clear();
    iot_app_optical_peak_restore_history();

    iot_app_optical_peak_ctrl.running = 0U;
    iot_app_optical_peak_ctrl.state = IOT_APP_OPTICAL_PEAK_STATE_IDLE;
    iot_app_optical_peak_ctrl.source = IOT_APP_OPTICAL_ADJUST_SOURCE_NONE;

    if (source == IOT_APP_OPTICAL_ADJUST_SOURCE_PEAK)
    {
        iot_app_data_peak_reduction_flag = 0U;
        iot_app_data_peak_reduction_finish_flag = 0U;
    }
#ifdef _IOT_APP_DISPLAY_H
    else if (sta_cancel)
    {
        /* 模式切换、总开关关闭等取消路径必须同步关闭STA动画。 */
        iot_app_display_sta_running_finish();
    }
#endif

    IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_STOP();
    iot_app_optical_sta_function_restore_pending_process();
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
static void iot_app_optical_peak_decide(uint16_t fast_lux,uint16_t fast_adc)
{
    int32_t signed_error;
    uint16_t abs_error;
    uint16_t saved_side_error;
    uint16_t current_side_error;
    int16_t next_att;
    int16_t att_distance;
    int8_t predict_att;
    uint8_t predict_ok;

    /*
     * 
     *
     * 记录消除次数，不能一直不停消除下去
     * 
     * 
     */
    if (iot_app_optical_peak_ctrl.evaluate_count >=IOT_APP_OPTICAL_PEAK_MAX_EVALUATE_COUNT)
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
        next_att =(int16_t)iot_app_optical_peak_ctrl.current_att -IOT_APP_OPTICAL_PEAK_SATURATION_STEP;   //==快速减光步长

        next_att = iot_app_optical_peak_limit_att(next_att);   //== 限幅

        if (next_att == iot_app_optical_peak_ctrl.current_att)    //== 变不动了
        {
            iot_app_optical_peak_finish();   //== 直接完成饱和退出状态机
            return;
        }

        iot_app_optical_peak_apply_att((int8_t)next_att);     //== 变化后设置att
        return;
    }

    /*
     *
     *
     * 正式判断误差
     * 获取误差范围，判断逼近方式
     *
     */
    signed_error =(int32_t)fast_lux -(int32_t)iot_app_optical_peak_ctrl.target_lux;          //== 目标差

    abs_error = iot_app_optical_peak_abs_diff_u16(fast_lux,iot_app_optical_peak_ctrl.target_lux);   //== 绝对差

    iot_app_optical_peak_update_best(fast_lux, fast_adc);                 //== 更新最佳光强，误差更小更接近的光强点att更新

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

        if (iot_app_optical_peak_ctrl.high_valid)      //== 如果之前已经保存过一个偏强点，获取之前的点和现在的点比较
        {
            saved_side_error =iot_app_optical_peak_ctrl.high_lux -iot_app_optical_peak_ctrl.target_lux;        //== 之前这个点距离目标多少
        }
        else                                               //== 未保存就按最大计算
        {
            saved_side_error = 0xffffU;                  //== 未保存用最大值保证第一次当前点能被保存
        }

        if ((!iot_app_optical_peak_ctrl.high_valid) ||(current_side_error < saved_side_error))   //== 更接近的高侧点保存跟新 
        {
            iot_app_optical_peak_ctrl.high_valid = 1U;

            iot_app_optical_peak_ctrl.high_att =iot_app_optical_peak_ctrl.current_att;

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
     * 已经夹住目标则不会进入后面的未夹住粗调，进入到这一步这里面就回退出
     *
     * low_att / low_lux   ：偏弱侧
     * high_att / high_lux ：偏强侧
     *
     * 进入局部插值预测。
     */
    if (iot_app_optical_peak_ctrl.high_valid &&iot_app_optical_peak_ctrl.low_valid)
    {
        //== 获取夹住差
        att_distance =(int16_t)iot_app_optical_peak_ctrl.high_att -(int16_t)iot_app_optical_peak_ctrl.low_att;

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

        predict_ok =iot_app_optical_peak_predict_att(&predict_att);     //== 预测下一个调整步长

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
                next_att =(int16_t)iot_app_optical_peak_ctrl.current_att - 1;
            }
            else
            {
                next_att =(int16_t)iot_app_optical_peak_ctrl.current_att + 1;
            }
        }

        /*
         * 插值整数化后可能预测回当前 ATT 也按单步调整
         */
        if (next_att ==iot_app_optical_peak_ctrl.current_att)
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

        if (next_att ==iot_app_optical_peak_ctrl.current_att)     //== 预测上下限不动直接完成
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
        next_att =(int16_t)iot_app_optical_peak_ctrl.current_att -IOT_APP_OPTICAL_PEAK_COARSE_STEP;
    }
    else
    {
        next_att =(int16_t)iot_app_optical_peak_ctrl.current_att +IOT_APP_OPTICAL_PEAK_COARSE_STEP;
    }

    next_att = iot_app_optical_peak_limit_att(next_att);

    if (next_att ==iot_app_optical_peak_ctrl.current_att)
    {
        iot_app_optical_peak_finish();
        return;
    }

    iot_app_optical_peak_apply_att((int8_t)next_att);
}


/*
 * 饱和消除 / STA 公共 10ms 事件处理。
 */
static void iot_app_optical_peak_reduction_process(void)
{
    uint16_t fast_lux;
    uint16_t fast_adc;
    uint16_t sample_span;
    uint16_t final_diff_max;
    uint16_t final_adc_diff_max;
    uint8_t median_index;
    uint8_t index;

    if (!iot_app_optical_peak_ctrl.running)
    {
        IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_STOP();
        return;
    }

    /* 调节期间切换模式，旧目标失效。 */
    if (iot_app_optical_peak_ctrl.mode !=
        iot_app_data_optical_current_mode)
    {
        iot_app_optical_peak_cancel();
        return;
    }

    switch (iot_app_optical_peak_ctrl.state)
    {
    case IOT_APP_OPTICAL_PEAK_STATE_WAIT_SETTLE:

        if (iot_app_optical_peak_ctrl.settle_tick <
            IOT_APP_OPTICAL_PEAK_SETTLE_TICK)
        {
            iot_app_optical_peak_ctrl.settle_tick++;
            return;
        }

        iot_app_optical_peak_ctrl.sample_count = 0U;
        iot_app_optical_peak_ctrl.state =
            IOT_APP_OPTICAL_PEAK_STATE_SAMPLE;
        return;

    case IOT_APP_OPTICAL_PEAK_STATE_SAMPLE:

        if (iot_app_optical_peak_ctrl.sample_count <
            IOT_APP_OPTICAL_PEAK_LUX_SAMPLE_COUNT)
        {
            index = iot_app_optical_peak_ctrl.sample_count;

            /* Lux与ADC必须成对保存。 */
            iot_app_optical_peak_ctrl.sample[index] =
                iot_app_optical_raw_trigger_lux;
            iot_app_optical_peak_ctrl.sample_adc[index] =
                iot_app_data_optical_delta_adc_value;

            iot_app_optical_peak_ctrl.sample_count++;
        }

        if (iot_app_optical_peak_ctrl.sample_count <
            IOT_APP_OPTICAL_PEAK_LUX_SAMPLE_COUNT)
        {
            return;
        }

        median_index = iot_app_optical_peak_median3_index(
            iot_app_optical_peak_ctrl.sample[0],
            iot_app_optical_peak_ctrl.sample[1],
            iot_app_optical_peak_ctrl.sample[2]);

        fast_lux = iot_app_optical_peak_ctrl.sample[median_index];
        fast_adc = iot_app_optical_peak_ctrl.sample_adc[median_index];

        sample_span = iot_app_optical_peak_span3(
            iot_app_optical_peak_ctrl.sample[0],
            iot_app_optical_peak_ctrl.sample[1],
            iot_app_optical_peak_ctrl.sample[2]);

        if (sample_span > IOT_APP_OPTICAL_PEAK_SAMPLE_STABLE_SPAN_MAX)
        {
            iot_app_optical_peak_ctrl.sample_count = 0U;
            iot_app_optical_peak_ctrl.settle_tick = 0U;
            iot_app_optical_peak_ctrl.state =
                IOT_APP_OPTICAL_PEAK_STATE_WAIT_SETTLE;
            return;
        }

        iot_app_optical_peak_decide(fast_lux, fast_adc);
        return;

    case IOT_APP_OPTICAL_PEAK_STATE_STA_FINAL_WAIT_SETTLE:

        /*
         * 最终ATT重新锁定后等待更长时间，给ADC及组合滤波历史充分刷新。
         */
        if (iot_app_optical_peak_ctrl.settle_tick <
            IOT_APP_OPTICAL_STA_FINAL_SETTLE_TICK)
        {
            iot_app_optical_peak_ctrl.settle_tick++;
            return;
        }

        iot_app_optical_peak_ctrl.sample_count = 0U;
        iot_app_optical_peak_ctrl.state =
            IOT_APP_OPTICAL_PEAK_STATE_STA_FINAL_SAMPLE;
        return;

    case IOT_APP_OPTICAL_PEAK_STATE_STA_FINAL_SAMPLE:

        if (iot_app_optical_peak_ctrl.sample_count <
            IOT_APP_OPTICAL_PEAK_LUX_SAMPLE_COUNT)
        {
            index = iot_app_optical_peak_ctrl.sample_count;
            iot_app_optical_peak_ctrl.sample[index] =
                iot_app_optical_raw_trigger_lux;
            iot_app_optical_peak_ctrl.sample_adc[index] =
                iot_app_data_optical_delta_adc_value;
            iot_app_optical_peak_ctrl.sample_count++;
        }

        if (iot_app_optical_peak_ctrl.sample_count <
            IOT_APP_OPTICAL_PEAK_LUX_SAMPLE_COUNT)
        {
            return;
        }

        median_index = iot_app_optical_peak_median3_index(
            iot_app_optical_peak_ctrl.sample[0],
            iot_app_optical_peak_ctrl.sample[1],
            iot_app_optical_peak_ctrl.sample[2]);

        fast_lux = iot_app_optical_peak_ctrl.sample[median_index];
        fast_adc = iot_app_optical_peak_ctrl.sample_adc[median_index];

        sample_span = iot_app_optical_peak_span3(
            iot_app_optical_peak_ctrl.sample[0],
            iot_app_optical_peak_ctrl.sample[1],
            iot_app_optical_peak_ctrl.sample[2]);

        if (sample_span > IOT_APP_OPTICAL_PEAK_SAMPLE_STABLE_SPAN_MAX)
        {
            iot_app_optical_peak_ctrl.sample_count = 0U;
            iot_app_optical_peak_ctrl.settle_tick = 0U;
            iot_app_optical_peak_ctrl.state =
                IOT_APP_OPTICAL_PEAK_STATE_STA_FINAL_WAIT_SETTLE;
            return;
        }

        /* 第一轮只记录，第二轮必须与第一轮足够接近。 */
        if (iot_app_optical_peak_ctrl.sta_final_confirm_count == 0U)
        {
            iot_app_optical_peak_ctrl.sta_final_lux = fast_lux;
            iot_app_optical_peak_ctrl.sta_final_adc = fast_adc;
            iot_app_optical_peak_ctrl.sta_final_confirm_count = 1U;

            iot_app_optical_peak_ctrl.sample_count = 0U;
            iot_app_optical_peak_ctrl.settle_tick = 0U;
            iot_app_optical_peak_ctrl.state =
                IOT_APP_OPTICAL_PEAK_STATE_STA_FINAL_WAIT_SETTLE;
            return;
        }

        final_diff_max =
            (uint16_t)(iot_app_optical_peak_ctrl.lux_tolerance / 2U);
        if (final_diff_max < 5U)
        {
            final_diff_max = 5U;
        }

        final_adc_diff_max =
            (iot_app_optical_peak_ctrl.mode == IOT_APP_OPTICAL_MODE_MEGA) ?
            IOT_APP_OPTICAL_STA_ANCHOR_DEADBAND_MEGA :
            IOT_APP_OPTICAL_STA_ANCHOR_DEADBAND_OTHER;

        if ((iot_app_optical_peak_abs_diff_u16(
                 fast_lux,
                 iot_app_optical_peak_ctrl.sta_final_lux) >
             final_diff_max) ||
            (iot_app_optical_peak_abs_diff_u16(
                 fast_adc,
                 iot_app_optical_peak_ctrl.sta_final_adc) >
             final_adc_diff_max))
        {
            /*
             * 两轮最终值不一致：不能成功。
             * 以当前轮作为新的第一轮，继续等下一轮确认。
             */
            iot_app_optical_peak_ctrl.sta_final_lux = fast_lux;
            iot_app_optical_peak_ctrl.sta_final_adc = fast_adc;
            iot_app_optical_peak_ctrl.sta_final_confirm_count = 1U;

            iot_app_optical_peak_ctrl.sample_count = 0U;
            iot_app_optical_peak_ctrl.settle_tick = 0U;
            iot_app_optical_peak_ctrl.state =
                IOT_APP_OPTICAL_PEAK_STATE_STA_FINAL_WAIT_SETTLE;
            return;
        }

        /*
         * 第二轮稳定确认通过，使用最新一组配对Lux/ADC提交。
         */
        iot_app_optical_peak_ctrl.sta_final_confirm_count =
            IOT_APP_OPTICAL_STA_FINAL_CONFIRM_COUNT;
        iot_app_optical_sta_commit(fast_lux, fast_adc);
        return;

    default:
        iot_app_optical_peak_cancel();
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
    int8_t history_att;
    uint16_t history_gain_percent_x100;
    uint16_t peak_target_lux;

    if (!enable)
    {
        iot_app_optical_peak_restore_history();

        iot_app_optical_peak_ctrl.running = 0U;
        iot_app_optical_peak_ctrl.state = IOT_APP_OPTICAL_PEAK_STATE_IDLE;
        iot_app_optical_peak_ctrl.source = IOT_APP_OPTICAL_ADJUST_SOURCE_NONE;

        iot_app_data_peak_reduction_flag = 0U;
        iot_app_data_peak_reduction_finish_flag = 0U;

        IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_STOP();
        iot_app_optical_sta_function_restore_pending_process();
        iot_app_data_flash_store();
        return;
    }

    /* 其他调整或STA候选确认正在占用ATT时，先按其自身规则取消。 */
    if (iot_app_optical_peak_ctrl.running ||
        iot_app_optical_sta_pending.valid)
    {
        iot_app_optical_peak_cancel();
    }

    peak_target_lux = iot_app_optical_get_peak_reduction_target();

    /* 启动条件使用未经过 STA 映射的原始快速光强。 */
    if (iot_app_optical_raw_trigger_lux < peak_target_lux)
    {
        iot_app_data_peak_reduction_flag = 0U;
        iot_app_data_peak_reduction_finish_flag = 0U;
        
         iot_app_data_flash_store();      // 必须追加保存

        return;
    }

    history_att = iot_app_optical_peak_limit_att(
        iot_app_data_optical_auto_adjust_att);
    history_gain_percent_x100 = iot_app_optical_peak_gain_get();

    /* 饱和消除期间暂停 STA 比例，但保留分模式 STA 记录。 */
    iot_app_optical_peak_gain_clear();

    memset((uint8_t *)&iot_app_optical_peak_ctrl,
           0,
           sizeof(iot_app_optical_peak_ctrl));

    iot_app_optical_peak_ctrl.running = 1U;
    iot_app_optical_peak_ctrl.source = IOT_APP_OPTICAL_ADJUST_SOURCE_PEAK;
    iot_app_optical_peak_ctrl.mode = iot_app_data_optical_current_mode;

    iot_app_optical_peak_ctrl.pre_att = history_att;
    iot_app_optical_peak_ctrl.pre_gain_percent_x100 =
        history_gain_percent_x100;
    iot_app_optical_peak_ctrl.history_valid = 1U;
    iot_app_optical_peak_ctrl.history_persist_enable = 1U;

    iot_app_optical_peak_ctrl.current_att = history_att;
    iot_app_optical_peak_ctrl.best_att = history_att;
    iot_app_optical_peak_ctrl.best_error = 0xffffU;

    iot_app_optical_peak_ctrl.lux_tolerance =
        iot_app_optical_peak_get_lux_tolerance();
    iot_app_optical_peak_ctrl.saturation_lux =
        iot_app_optical_peak_get_saturation_lux();
    iot_app_optical_peak_ctrl.target_lux = peak_target_lux;
    iot_app_optical_peak_ctrl.requested_lux = peak_target_lux;

    iot_app_data_peak_reduction_last_att = history_att;
    iot_app_data_peak_reduction_flag = 1U;
    iot_app_data_peak_reduction_finish_flag = 0U;

    iot_app_data_flash_store();

    iot_app_optical_peak_apply_att(history_att);
    IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_START();
}

/*
 * 查询公共 ATT 状态机当前是否正在执行 STA。
 * 显示层用它判断动画结束时是否真的需要触发超时。
 */
bool iot_app_optical_sta_is_running(void)
{
    return ((iot_app_optical_peak_ctrl.running) &&
            (iot_app_optical_peak_ctrl.source ==
             IOT_APP_OPTICAL_ADJUST_SOURCE_STA)) ? true : false;
}

/*
 * STA 动画走完时的硬超时入口。
 *
 * 超时与普通“参考光强/比例不合法”共用失败出口：
 * - 恢复启动前 ATT 和旧软件比例；
 * - 不覆盖旧 STA 记录；
 * - 停止 10ms 调节事件；
 * - 显示 STA FAIL。
 */
void iot_app_optical_sta_timeout(void)
{
    if (!iot_app_optical_sta_is_running())
    {
        return;
    }

    iot_app_optical_sta_finish_failed();
}

/*
 * STA动画结束时的最终提交检查。
 *
 * 返回true：实际显示光强等于目标值，候选STA已正式保存；
 * 返回false：仍在运行导致超时，或实际显示值不等于目标值，
 *             已恢复旧ATT/旧比例并进入“STA FAIL”提示。
 */
bool iot_app_optical_sta_animation_finish_validate(void)
{
    uint8_t mode;

    /* 动画结束时算法仍未完成，直接按超时失败处理。 */
    if (iot_app_optical_sta_is_running())
    {
        iot_app_optical_sta_finish_failed();
        return false;
    }

    /* 没有候选记录，说明已被取消；显示层只需恢复主页。 */
    if (!iot_app_optical_sta_pending.valid)
    {
        return true;
    }

    mode = iot_app_optical_sta_pending.mode;

    /*
     * 小改动的核心：动画结束这一刻，真正用于数码管显示的光强
     * 必须与本轮STA目标完全相等，不再只看算法内部反算结果。
     */
    if ((!iot_app_optical_sta_function.enabled) ||
        (mode >= IOT_APP_OPTICAL_MODE_MAX) ||
        (iot_app_optical_sta_pending.target_lux >
         iot_app_optical_get_mode_lux_max(mode)) ||
        (iot_app_data_optical_current_mode != mode) ||
        (iot_app_data_optical_current_lux !=
         iot_app_optical_sta_pending.target_lux))
    {
        iot_app_optical_sta_finish_failed();
        return false;
    }

    /* 实际显示值通过后，才覆盖当前模式旧STA并写入NV。 */
    iot_app_optical_sta_mode[mode].valid = 1U;
    iot_app_optical_sta_mode[mode].reference_att =
        iot_app_optical_sta_pending.reference_att;
    iot_app_optical_sta_mode[mode].reference_adc =
        iot_app_optical_sta_pending.reference_adc;
    iot_app_optical_sta_mode[mode].target_lux =
        iot_app_optical_sta_pending.target_lux;
    iot_app_optical_sta_mode[mode].gain_percent_x100 =
        iot_app_optical_sta_pending.gain_percent_x100;

    iot_app_optical_sta_nv_store();

    /* 正式成功后，失败/取消路径不能再恢复旧ATT和旧比例。 */
    iot_app_optical_peak_ctrl.history_valid = 0U;
    iot_app_optical_peak_ctrl.history_persist_enable = 0U;
    iot_app_optical_peak_ctrl.source = IOT_APP_OPTICAL_ADJUST_SOURCE_NONE;

    iot_app_optical_sta_pending_clear();
    iot_app_data_flash_store();

    return true;
}

/*
 * 进入退出STA设定目标值,功能启动入口
 */
void iot_app_optical_sta_target_set_enable(bool enable)
{
    int8_t history_att;
    uint16_t history_gain_percent_x100;
    uint16_t requested_lux;

    /* 总开关关闭时，任何路径都不能启动 STA 搜索。 */
    if (enable && (!iot_app_optical_sta_function.enabled))
    {
        return;
    }

    if (!enable)
    {
        if (((iot_app_optical_peak_ctrl.running) &&
             (iot_app_optical_peak_ctrl.source ==
              IOT_APP_OPTICAL_ADJUST_SOURCE_STA)) ||
            iot_app_optical_sta_pending.valid)
        {
            iot_app_optical_sta_pending_clear();
            iot_app_optical_peak_restore_history();
        }

        iot_app_optical_peak_ctrl.running = 0U;
        iot_app_optical_peak_ctrl.state = IOT_APP_OPTICAL_PEAK_STATE_IDLE;
        iot_app_optical_peak_ctrl.source = IOT_APP_OPTICAL_ADJUST_SOURCE_NONE;

#ifdef _IOT_APP_DISPLAY_H
        iot_app_display_sta_running_finish();
#endif

        IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_STOP();
        iot_app_data_flash_store();
        return;
    }

    if (iot_app_optical_peak_ctrl.running ||
        iot_app_optical_sta_pending.valid)
    {
        iot_app_optical_peak_cancel();
    }

    /* STA 与饱和消除不能同时工作；先正常关闭饱和消除。 */
    if (iot_app_data_peak_reduction_flag)
    {
        iot_app_optical_peak_reduction_enable(false);
    }

    /* 若总开关是在饱和消除期间打开，这里补记恢复后的原始 ATT。 */
    iot_app_optical_sta_function_capture_mode(
        iot_app_data_optical_current_mode);

    history_att = iot_app_optical_peak_limit_att(
        iot_app_data_optical_auto_adjust_att);
    history_gain_percent_x100 = iot_app_optical_peak_gain_get();

    /* 新 STA 搜索期间临时停用旧 STA 比例，取消时再恢复。 */
    iot_app_optical_peak_gain_clear();

    memset((uint8_t *)&iot_app_optical_peak_ctrl,
           0,
           sizeof(iot_app_optical_peak_ctrl));

    iot_app_optical_peak_ctrl.running = 1U;
    iot_app_optical_peak_ctrl.source = IOT_APP_OPTICAL_ADJUST_SOURCE_STA;
    iot_app_optical_peak_ctrl.mode = iot_app_data_optical_current_mode;

    iot_app_optical_peak_ctrl.pre_att = history_att;
    iot_app_optical_peak_ctrl.pre_gain_percent_x100 =
        history_gain_percent_x100;
    iot_app_optical_peak_ctrl.history_valid = 1U;
    iot_app_optical_peak_ctrl.history_persist_enable = 0U;

    iot_app_optical_peak_ctrl.current_att = history_att;
    iot_app_optical_peak_ctrl.best_att = history_att;
    iot_app_optical_peak_ctrl.best_error = 0xffffU;

    iot_app_optical_peak_ctrl.lux_tolerance =
        iot_app_optical_peak_get_lux_tolerance();
    iot_app_optical_peak_ctrl.saturation_lux =
        iot_app_optical_peak_get_saturation_lux();

    /* 硬件搜索目标继续使用安全饱和边界。 */
    iot_app_optical_peak_ctrl.target_lux =
        iot_app_optical_peak_get_target_lux();

    requested_lux = (uint16_t)iot_app_data_optical_current_sta;
    if (requested_lux >
        iot_app_optical_get_mode_lux_max(
            iot_app_data_optical_current_mode))
    {
        requested_lux =
            iot_app_optical_get_mode_lux_max(
                iot_app_data_optical_current_mode);
    }
    iot_app_optical_peak_ctrl.requested_lux = requested_lux;

    iot_app_data_peak_reduction_finish_flag = 0U;

    iot_app_optical_peak_apply_att(history_att);
    IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_START();

#ifdef _IOT_APP_DISPLAY_H
    /*
     * STA 与公共 ATT 状态机同时启动动画。
     * 动画最后一帧仍未完成时，由显示层调用 sta_timeout()。
     */
    iot_app_display_sta_running_show();
#endif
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
    static uint8_t sta_target_initialized = 0U;
    static uint8_t sta_target_mode = 0xffU;
    static uint16_t sta_target_backup = 0U;

    /* 饱和消除释放 ATT 后，完成之前延迟的 STA 关闭恢复。 */
    iot_app_optical_sta_function_restore_pending_process();

    /*
     * 用户修改当前 STA 目标值时，旧单点关系立即失效。
     * 模式切换只同步观察基准，不删除任何模式已经保存的记录。
     */
    if ((!sta_target_initialized) ||
        (sta_target_mode != iot_app_data_optical_current_mode))
    {
        sta_target_initialized = 1U;
        sta_target_mode = iot_app_data_optical_current_mode;
        sta_target_backup = (uint16_t)iot_app_data_optical_current_sta;
    }
    else if ((!iot_app_optical_peak_ctrl.running) &&
             (!iot_app_optical_sta_pending.valid) &&
             (sta_target_backup !=
              (uint16_t)iot_app_data_optical_current_sta))
    {
        sta_target_backup = (uint16_t)iot_app_data_optical_current_sta;
        iot_app_optical_sta_clear_current_mode();
    }

    if (iot_app_data_optical_current_att_backup !=
        iot_app_data_optical_auto_adjust_att)
    {
        iot_app_data_optical_current_att_backup =
            iot_app_data_optical_auto_adjust_att;

        iot_app_optical_set_att(
            iot_app_data_optical_current_mode,
            iot_app_data_optical_auto_adjust_att);
    }
}

void iot_app_optical_init(uint8_t task_id)
{
    iot_app_optical_task_id = task_id;

    IOT_APP_OPTICAL_TRANMIT_INIT();
    IOT_APP_OPTICAL_TRANMIT_HI_OFF();
    IOT_APP_OPTICAL_TRANMIT_LOW_ON();

    IOT_APP_OPTICAL_INPUT_SWITCH_TO_VDD_INIT();
    IOT_APP_OPTICAL_INPUT_SWITCH_TO_VDD_OFF();
    IOT_APP_OPTICAL_INPUT_SWITCH_TO_VDD_ON();

    IOT_APP_OPTICAL_ATT_INIT();
    IOT_APP_OPTICAL_ATT_HI();
    IOT_APP_OPTICAL_ATT_LOW();

    HAL_NPN_OUT_INIT();

    iot_app_optical_adc_init();
    iot_app_optical_timer_init_att_pwm();
    iot_app_optical_timer_init_att_period();

#ifdef _IOT_APP_COMMON_DATA_H
    iot_app_data_flash_restore();
#endif

    /* 恢复四个模式各自的 STA 单点记录。 */
    iot_app_optical_sta_nv_restore();

    /* 恢复 STA 总开关及本轮开启前 ATT 备份。 */
    iot_app_optical_sta_function_nv_restore();

    iot_app_optical_set_mode(0U, iot_app_data_optical_current_mode);
    iot_app_optical_sta_function_restore_pending_process();

#ifdef IOT_APP_OPTICAL_TEST_IO_PIN
    IOT_APP_OPTICAL_TEST_IO_INIT();
    IOT_APP_OPTICAL_TEST_IO_OFF();
#endif

    HalKeyCallbackRegister(iot_app_optical_key_callback);

    optical_composite_filter_init(&optical_composite_filter);
    optical_adc_first_stage_deadband_value = 0U;
    optical_adc_first_stage_deadband_initialized = 0U;
}



/*************************************************-*************************************************
*                                                END
**************************************************-*****************^******************************/
#ifdef __cplusplus
}
#endif
#endif 
