/* APM32硬件配置、中断采样与业务调度。 */

/**************************************************************************************************
Filename:       iot_app_optical.c
Revised:        $Date: 2019-8-20 15:35
Revision:       $Revision: V1.0.0

Description:

Copyright 2021 uwaycon. All rights reserved.

**************************************************-*****************^******************************/
#include "main.h"
#include "iot_app_optical_zero.h"
#include "iot_app_optical_mapping.h"
#include "iot_app_optical_filter.h"
#include "iot_app_optical_output.h"
#include "iot_app_optical_sta.h"
#include "iot_app_optical_peak.h"
#include "iot_app_optical_att_adjust.h"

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

//== 光强自动调整参数，步长和容差
#define IOT_APP_OPTICAL_AUTO_ADJUST_INTENSITY_STEP                  1  // 调整步长
#define IOT_APP_OPTICAL_AUTO_ADJUST_INTENSITY_TOLERANCE             10 // 允许的误差范围

#define IOT_APP_OPTICAL_ADC_NOISE_VALUE                             15

/* ================= ADC四点采集中间测试版 =================
 * 1: 只采集/打印原始ADC；0: 恢复原文件的光强处理路径。
 * 本测试占用TMR15及DMA1_CH1，仅用于MEGA台架测试。
 * TMR3/TMR15均按48MHz计数，ADC按复位后的异步14MHz时钟估算。
 */
#define OPTICAL_ADC4_TEST_ENABLE           1U
#define OPTICAL_ADC4_TEST_FAST_SAMPLE      1U   /* 1: 1.5T; 0: 7.5T */
#define OPTICAL_ADC4_TEST_TX_CC            672U /* 上传版原值: 14us */
#define OPTICAL_ADC4_TEST_START_CC         180U /* TMR3触发: 3.75us */
#define OPTICAL_ADC4_TEST_FIRST_CC          12U /* TMR15首点延时: 0.25us */
#if OPTICAL_ADC4_TEST_FAST_SAMPLE
#define OPTICAL_ADC4_TEST_SAMPLE_TIME ADC_SAMPLE_TIME_1_5
#define OPTICAL_ADC4_TEST_STEP_CC           60U /* 1.25us */
#else
#define OPTICAL_ADC4_TEST_SAMPLE_TIME ADC_SAMPLE_TIME_7_5
#define OPTICAL_ADC4_TEST_STEP_CC           84U /* 1.75us */
#endif
#define OPTICAL_ADC4_TEST_COUNT             4U
#define OPTICAL_ADC4_TEST_QUEUE_SIZE        8U /* 2的整数次幂；实际容量减一帧作为判空 */
#define OPTICAL_ADC4_TEST_RTT_CH            0U
#define OPTICAL_ADC4_TEST_POLL_MAX         32U
/* CH3发射结束后处理本帧。距本周期溢出至少留10us，避免跨周期重装DMA。 */
#define OPTICAL_ADC4_TEST_END_GUARD_CC     480U /* 10us @ 48MHz */
#if (OPTICAL_ADC4_TEST_START_CC <= 48U) || (OPTICAL_ADC4_TEST_FIRST_CC == 0U) || (OPTICAL_ADC4_TEST_FIRST_CC >= OPTICAL_ADC4_TEST_STEP_CC)
#error ADC4 test timing parameters invalid
#endif
#if (OPTICAL_ADC4_TEST_START_CC + OPTICAL_ADC4_TEST_FIRST_CC + 3U * OPTICAL_ADC4_TEST_STEP_CC + 96U > OPTICAL_ADC4_TEST_TX_CC)
#error ADC4 test: insufficient TX pulse width for four conversions
#endif
#if (OPTICAL_ADC4_TEST_TX_CC + OPTICAL_ADC4_TEST_END_GUARD_CC >= IOT_APP_OPTICAL_ATT_PERIOD_VALUE_100US)
#error ADC4 test: insufficient quiet time in MEGA short period
#endif

/*************************************************-*************************************************
*                                               MACRO
**************************************************-*****************^******************************/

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

#define IOT_APP_DATA_MIDDLE(a, b, c)                                ((a >  b) ? (b > c ? b : (a > c ? c : a)) : (a > c ? a : (b > c ? c : b)))
#define IOT_APP_DATA_MIN(a, b, c)                                   ((a >= b) ? (b >= c ? c : b) : (a >= c ? c : a))
#define IOT_APP_DATA_ABS(a, b)                                      ((a >= b) ? (a - b) : (b - a))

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

/*************************************************-*************************************************
*                                          LOCAL VARIABLES
**************************************************-*****************^******************************/

#if OPTICAL_ADC4_TEST_ENABLE
/* 依据APM32F051 V1.7用户手册寄存器地址，避免依赖不同版本库的TMR15 API。 */
#define ADC4_REG32(base, offset) (*(volatile uint32_t *)((uintptr_t)(base) + (offset)))
#define ADC4_T15_BASE             0x40014000UL
#define ADC4_RCM_BASE             0x40021000UL
#define ADC4_DMA_BASE             0x40020000UL
#define ADC4_T15(offset)          ADC4_REG32(ADC4_T15_BASE, (offset))
#define ADC4_DMA_CH_CFG           ADC4_REG32(ADC4_DMA_BASE, 0x08U)
#define ADC4_DMA_CH_COUNT         ADC4_REG32(ADC4_DMA_BASE, 0x0CU)
#define ADC4_DMA_STATUS           ADC4_REG32(ADC4_DMA_BASE, 0x00U)
#define ADC4_DMA_CLEAR            ADC4_REG32(ADC4_DMA_BASE, 0x04U)
#define ADC4_DMA_TC               (1UL << 1)
#define ADC4_DMA_TE               (1UL << 3)
#define ADC4_DMA_ALL              0x0FUL
#define ADC4_ADC_OVR              (1UL << 4)
#define ADC4_ADC_EOC              (1UL << 2)

typedef struct
{
    uint32_t seq;
    uint16_t adc[OPTICAL_ADC4_TEST_COUNT];
} optical_adc4_frame_t;

/* DMA只写此数组；CPU仅在小周期结束后读取。 */
static volatile uint16_t g_optical_adc4_dma[OPTICAL_ADC4_TEST_COUNT];
static optical_adc4_frame_t g_optical_adc4_queue[OPTICAL_ADC4_TEST_QUEUE_SIZE];
static volatile uint8_t g_optical_adc4_wr = 0U;
static volatile uint8_t g_optical_adc4_rd = 0U;
static uint8_t g_optical_adc4_armed = 0U;
static volatile uint8_t g_optical_adc4_started = 0U;

/* Keil Watch可直接观察这些计数，所有计数从上电开始累计。 */
volatile uint32_t g_optical_adc4_seq = 0U;
volatile uint32_t g_optical_adc4_valid = 0U;
volatile uint32_t g_optical_adc4_bad = 0U;
volatile uint32_t g_optical_adc4_late = 0U;
volatile uint32_t g_optical_adc4_queue_drop = 0U;
volatile uint32_t g_optical_adc4_rtt_wait = 0U;
volatile uint32_t g_optical_adc4_printed = 0U;
volatile uint16_t g_optical_adc4_last[OPTICAL_ADC4_TEST_COUNT];

/* CH3中断内、异常恢复清标志之前保存现场。仅增加20字节静态RAM。
 * reason: bit0=未就绪, bit1=DMA剩余量异常, bit2=无TC,
 * bit3=DMA传输错误, bit4=ADC过载, bit5=TMR15未停止, bit6=时间超限。
 */
typedef struct
{
    uint32_t adc_ctrl;
    uint32_t adc_cfg1;
    uint16_t tmr15_sts;
    uint16_t dma_cfg;
    uint16_t dma_count;
    uint8_t  dma_status;
    uint8_t  adc_sts;
    uint8_t  tmr15_ctrl;
    uint8_t  armed;
    uint8_t  reason;
} optical_adc4_diag_t;
volatile optical_adc4_diag_t g_optical_adc4_diag;


/* TMR3_CH1的OC1REF上升沿 -> TMR15 ITR1触发模式。
 * TMR15 PWM2 + REPCNT=3 + 单脉冲: 四次OC1REF上升沿后自动停止。
 * 不使用UPDATE作为ADC触发，因为重复计数会把UPDATE变成四周期一次。
 * 不配置GPIO输出，不占用额外引脚。
 */
static void optical_adc4_timer15_init(void)
{
    ADC4_REG32(ADC4_RCM_BASE, 0x18U) |= (1UL << 16); /* APB2 TMR15 clock */
    (void)ADC4_REG32(ADC4_RCM_BASE, 0x18U);
    ADC4_REG32(ADC4_RCM_BASE, 0x0CU) |= (1UL << 16); /* APB2 reset */
    ADC4_REG32(ADC4_RCM_BASE, 0x0CU) &= ~(1UL << 16);

    ADC4_T15(0x00U) = (1UL << 3);  /* CTRL1: SPMEN, CNTEN=0 */
    ADC4_T15(0x04U) = (4UL << 4);  /* CTRL2: TRGO=OC1REF */
    ADC4_T15(0x08U) = 0U;          /* SMCTRL: 配置期间不接收触发 */
    ADC4_T15(0x0CU) = 0U;          /* DIEN: 无中断/定时器DMA */
    ADC4_T15(0x18U) = (7UL << 4);  /* CCM1: CH1 PWM2, 无预装载 */
    ADC4_T15(0x20U) = 0U;          /* CCEN: 不输出到GPIO */
    ADC4_T15(0x28U) = 0U;          /* PSC: 48MHz */
    ADC4_T15(0x2CU) = OPTICAL_ADC4_TEST_STEP_CC - 1U;
    ADC4_T15(0x30U) = OPTICAL_ADC4_TEST_COUNT - 1U; /* REPCNT=3 */
    ADC4_T15(0x34U) = OPTICAL_ADC4_TEST_FIRST_CC;
    ADC4_T15(0x14U) = 1U;          /* CEG.UEG: 装载PSC和重复计数器 */
    ADC4_T15(0x24U) = 0U;          /* CNT */
    ADC4_T15(0x10U) = 0U;          /* STS: 清标志 */
    ADC4_T15(0x08U) = (1UL << 4) | 6UL; /* ITR1=TMR3; SMS=110触发 */
}

/* 只在本周期发射结束后、下一次UPDATE之前处理或重装DMA。
 * 使用当前ARR（100/200us）而非下一次采样的CCR1作为截止时间。
 * UPDATE若仍挂起，说明周期边界可能已跨过，保守丢弃该帧。
 */
static uint8_t optical_adc4_quiet_window(void)
{
    uint32_t arr = ADC4_REG32(TMR3, 0x2CU);
    uint32_t cnt = ADC4_REG32(TMR3, 0x24U);

    return (uint8_t)((cnt >= OPTICAL_ADC4_TEST_TX_CC) &&
                     (arr > OPTICAL_ADC4_TEST_END_GUARD_CC) &&
                     (cnt <= arr - OPTICAL_ADC4_TEST_END_GUARD_CC) &&
                     !IOT_APP_OPTICAL_TIMER_ATT_PERIOD_UPDATE_INTERRUPT());
}

/* 每个TMR3_CH3比较事件划分一帧（发射结束，默认14us）。
 * TMR15已产生4次触发并停止，DMA循环4点；正常帧自动重装。
 * 异常帧仅在空闲区间重同步。poll仍是队列的唯一消费者。
 */
static void optical_adc4_period_end(void)
{
    uint16_t a0, a1, a2, a3;
    uint32_t seq;
    uint32_t status;
    uint8_t valid, next, wr;

    seq = ++g_optical_adc4_seq;

    /* 先保存寄存器现场，避免异常恢复后Watch只能看到已清除的标志。 */
    g_optical_adc4_diag.adc_ctrl = ADC4_REG32(ADC, 0x08U);
    g_optical_adc4_diag.adc_cfg1 = ADC4_REG32(ADC, 0x0CU);
    g_optical_adc4_diag.tmr15_sts = (uint16_t)ADC4_T15(0x10U);
    g_optical_adc4_diag.tmr15_ctrl = (uint8_t)ADC4_T15(0x00U);
    g_optical_adc4_diag.dma_cfg = (uint16_t)ADC4_DMA_CH_CFG;
    g_optical_adc4_diag.dma_count = (uint16_t)ADC4_DMA_CH_COUNT;
    g_optical_adc4_diag.dma_status = (uint8_t)(ADC4_DMA_STATUS & ADC4_DMA_ALL);
    g_optical_adc4_diag.adc_sts = (uint8_t)ADC->STS;
    g_optical_adc4_diag.armed = g_optical_adc4_armed;
    g_optical_adc4_diag.reason = 0U;
    if (!g_optical_adc4_diag.armed)
        g_optical_adc4_diag.reason |= 0x01U;
    if (g_optical_adc4_diag.dma_count != OPTICAL_ADC4_TEST_COUNT)
        g_optical_adc4_diag.reason |= 0x02U;
    if (!(g_optical_adc4_diag.dma_status & ADC4_DMA_TC))
        g_optical_adc4_diag.reason |= 0x04U;
    if (g_optical_adc4_diag.dma_status & ADC4_DMA_TE)
        g_optical_adc4_diag.reason |= 0x08U;
    if (g_optical_adc4_diag.adc_sts & ADC4_ADC_OVR)
        g_optical_adc4_diag.reason |= 0x10U;
    if (g_optical_adc4_diag.tmr15_ctrl & 1U)
        g_optical_adc4_diag.reason |= 0x20U;

    /* 若CH3中断被延迟至周期边界，不在下一次发射期间操作DMA。
     * 标记未同步，下一次安全的CH3事件再丢弃并重装一帧。
     */
    if (!optical_adc4_quiet_window())
    {
        ++g_optical_adc4_bad;
        ++g_optical_adc4_late;
        g_optical_adc4_diag.reason |= 0x40U;
        g_optical_adc4_armed = 0U;
        return;
    }

    /* 单脉冲四次触发应已结束；若TMR15仍在计数，不读/重装DMA。 */
    if ((ADC4_T15(0x00U) & 1UL) != 0U)
    {
        ++g_optical_adc4_bad;
        g_optical_adc4_armed = 0U;
        return;
    }

    status = ADC4_DMA_STATUS;
    valid = (uint8_t)(g_optical_adc4_armed &&
                     (ADC4_DMA_CH_COUNT == OPTICAL_ADC4_TEST_COUNT) &&
                     ((status & ADC4_DMA_TC) != 0U) &&
                     ((status & ADC4_DMA_TE) == 0U) &&
                     ((ADC->STS & ADC4_ADC_OVR) == 0U));

    a0 = g_optical_adc4_dma[0];
    a1 = g_optical_adc4_dma[1];
    a2 = g_optical_adc4_dma[2];
    a3 = g_optical_adc4_dma[3];

    /* 拷贝后再次核对时间边界，避免下一周期覆盖数据。 */
    if (!optical_adc4_quiet_window())
    {
        ++g_optical_adc4_bad;
        ++g_optical_adc4_late;
        g_optical_adc4_diag.reason |= 0x40U;
        g_optical_adc4_armed = 0U;
        return;
    }

    if (!valid)
    {
        ++g_optical_adc4_bad;
        ADC4_DMA_CH_CFG &= ~1UL;
        g_optical_adc4_armed = 0U;
        (void)ADC->DATA;
        ADC->STS = ADC4_ADC_EOC | ADC4_ADC_OVR;
        ADC4_DMA_CLEAR = ADC4_DMA_ALL;
        ADC4_DMA_CH_COUNT = OPTICAL_ADC4_TEST_COUNT;
        /* 重同步结束后仍须处在空闲区间，否则留待下一次CH3恢复。 */
        if (optical_adc4_quiet_window())
        {
            ADC4_DMA_CH_CFG |= 1UL;
            g_optical_adc4_armed = 1U;
        }
        else
        {
            ++g_optical_adc4_late;
            g_optical_adc4_diag.reason |= 0x40U;
        }
        return;
    }

    /* 正常4点已完成，DMA的NDATA已自动恢复为4，仅清本帧标志。 */
    ADC4_DMA_CLEAR = ADC4_DMA_ALL;
    ++g_optical_adc4_valid;
    g_optical_adc4_last[0] = a0;
    g_optical_adc4_last[1] = a1;
    g_optical_adc4_last[2] = a2;
    g_optical_adc4_last[3] = a3;
    wr = g_optical_adc4_wr;
    next = (uint8_t)((wr + 1U) & (OPTICAL_ADC4_TEST_QUEUE_SIZE - 1U));
    if (next == g_optical_adc4_rd)
    {
        ++g_optical_adc4_queue_drop; /* 队列满，不覆盖旧数据 */
        return;
    }
    g_optical_adc4_queue[wr].seq = seq;
    g_optical_adc4_queue[wr].adc[0] = a0;
    g_optical_adc4_queue[wr].adc[1] = a1;
    g_optical_adc4_queue[wr].adc[2] = a2;
    g_optical_adc4_queue[wr].adc[3] = a3;
    __DMB();
    g_optical_adc4_wr = next;
}

/* 固定宽度十进制，避免printf多次写RTT或使用浮点/重型格式化。 */
static void optical_adc4_put_dec(char *dst, uint32_t value, uint8_t digits)
{
    while (digits != 0U)
    {
        --digits;
        dst[digits] = (char)('0' + (value % 10U));
        value /= 10U;
    }
}

/* 每帧一行: seq,adc1,adc2,adc3,adc4\r\n (32字节)。
 * 非阻塞整帧写入；RTT空间不足时保留队首，下一轮poll重试。
 * 连续打印是否丢帧取决于实际RTT链路吞吐，不能保证无限缓存。
 */
static void optical_adc4_rtt_poll(void)
{
    uint8_t n, rd, i;
    char line[32];
    const optical_adc4_frame_t *frame;

    for (n = 0U; n < OPTICAL_ADC4_TEST_POLL_MAX; ++n)
    {
        rd = g_optical_adc4_rd;
        if (rd == g_optical_adc4_wr)
            break;
        __DMB();
        frame = &g_optical_adc4_queue[rd];
        optical_adc4_put_dec(line, frame->seq, 10U);
        for (i = 0U; i < OPTICAL_ADC4_TEST_COUNT; ++i)
        {
            line[10U + i * 5U] = ',';
            optical_adc4_put_dec(&line[11U + i * 5U], frame->adc[i], 4U);
        }
        line[30] = '\r';
        line[31] = '\n';
        if (SEGGER_RTT_Write(OPTICAL_ADC4_TEST_RTT_CH, line, sizeof(line)) != sizeof(line))
        {
            ++g_optical_adc4_rtt_wait;
            break;
        }
        __DMB();
        g_optical_adc4_rd = (uint8_t)((rd + 1U) & (OPTICAL_ADC4_TEST_QUEUE_SIZE - 1U));
        ++g_optical_adc4_printed;
    }
}
#endif /* OPTICAL_ADC4_TEST_ENABLE */

//== RTT ===================================================================

/* RTT打印ADC数组。 */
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
/* 滤波复位时同步丢弃尚未完成的硬件采样帧。 */

/* 丢弃未完成的硬件采样帧。 */
void optical_adc_capture_reset(void)
{
    iot_app_optical_adc_data_index = 0U;
    iot_app_optical_adc_interrupt_count = 0U;
}

//== 快速光强和输出光强获取

/* 分别更新快速光强和显示光强。 */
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
    mapped_lux = optical_sta_apply_gain(fast_lux);
    iot_app_optical_trigger_lux =
        iot_app_optical_sta_anchor_apply(
            iot_app_data_optical_current_mode,
            (uint16_t)delta_adc,
            mapped_lux);

    if (iot_app_data_optical_current_mode == IOT_APP_OPTICAL_MODE_MEGA &&
        delta_adc <= optical_zero_get())
        iot_app_optical_trigger_lux = 0U;

    /* 显示继续使用原来的 ADC 平滑。 */
    display_adc = optical_display_adc_smooth(delta_adc);
    display_lux = optical_delta_adc_to_lux_raw(display_adc);
    display_lux = optical_lux_limit_and_offset(display_lux);

    mapped_lux = optical_sta_apply_gain(display_lux);
    iot_app_data_optical_current_lux =
        iot_app_optical_sta_anchor_apply(
            iot_app_data_optical_current_mode,
            (uint16_t)display_adc,
            mapped_lux);
    if (iot_app_data_optical_current_mode == IOT_APP_OPTICAL_MODE_MEGA &&
        display_adc <= optical_zero_get())
        iot_app_data_optical_current_lux = 0U;
}

/* 应用最终ADC：死区/组合滤波、差值计算、映射及输出判断。 */
static void optical_adc_result_apply(uint32_t current_adc)
{
    /* 当前模式的固定噪声扣除值 */
    uint16_t current_noise_value;

    /* 计算最终死区处理前的ADC差值，用于调零稳定性判断 */
    uint32_t pre_delta =
        iot_app_data_vdd_adc_value > current_adc ?
        iot_app_data_vdd_adc_value - current_adc : 0U;

    /* 最终滤波及死区处理，保存当前有效ADC值 */
    current_adc = optical_adc_filter_finalize(current_adc);
    iot_app_data_optical_current_adc_value = current_adc;

    /* 计算VDD与采样ADC的差值，防止无符号减法下溢 */
    if (iot_app_data_vdd_adc_value >=
        iot_app_data_optical_current_adc_value)
    {
        iot_app_data_optical_delta_adc_value =
            iot_app_data_vdd_adc_value -
            iot_app_data_optical_current_adc_value;

        /* 获取当前工作模式对应的固定噪声值 */
        current_noise_value =
            iot_app_optical_adc_to_lux_table[
                iot_app_data_optical_current_mode].noise_value;

        /* 扣除固定噪声，得到实际参与光强映射的ADC差值 */
        if (iot_app_data_optical_delta_adc_value >=
            current_noise_value)
        {
            iot_app_data_optical_delta_adc_value -=
                current_noise_value;
        }
        else
        {
            /* 差值不足以扣除噪声时，按零光强处理 */
            iot_app_data_optical_delta_adc_value = 0U;
        }
    }
    else
    {
        /* 采样ADC高于VDD基准时，差值直接置零 */
        iot_app_data_optical_delta_adc_value = 0U;
    }

    /* 将有效ADC差值转换为等效电压，单位mV */
    iot_app_data_optical_delta_voltage_mv =
        iot_app_data_optical_delta_adc_value;
    iot_app_data_optical_delta_voltage_mv *= 3300U;
    iot_app_data_optical_delta_voltage_mv /= 4095U;

    /*
     * 更新调零采样快照：
     * pre_delta：死区前差值，用于判断采样波动。
     * delta_adc：死区及噪声处理后的差值，用于计算零点。
     */
    optical_zero_capture(
        pre_delta,
        iot_app_data_optical_delta_adc_value);

    /* 更新检测光强和显示光强，包含零点映射及STA补偿 */
    optical_update_lux_from_delta_adc(
        iot_app_data_optical_delta_adc_value);

    /* 根据检测光强更新阈值判断及输出状态 */
    optical_output_control_update();
}

/*************************************************-*************************************************
*                                             FUNCTIONS
**************************************************-*****************^******************************/



/* ADC中断：采样、组帧及结果更新。 */
IOT_APP_OPTICAL_ADC_INTERRUPT_FUNC()
{
#if OPTICAL_ADC4_TEST_ENABLE
    /* 本测试ADC由DMA读取，不开启ADC EOC中断。仅防御意外IRQ。 */
    ADC->STS = 0xffU;
#else
    uint16_t adc_value;
    uint32_t current_data;

#if OPTICAL_ADC_ISR_TIME_TEST_ENABLE
    /* ISR耗时测试。 */
    HAL_NPN_OUT_ON();
#endif

    if (IOT_APP_OPTICAL_ADC_INTERRUPT_ACTIVE())
    {
        IOT_APP_OPTICAL_ADC_INTERRUPT_FLAG_CLEAR();

        iot_app_optical_adc_interrupt_count++;

        adc_value = IOT_APP_OPTICAL_ADC_VALUE();

        /* 帧索引越界保护。 */
        if (iot_app_optical_adc_data_index >=
            IOT_APP_OPTICAL_FRAME_SLOT_COUNT)
        {
            iot_app_optical_adc_data_index = 0U;
        }

        /* 当前帧adc存取 */
        iot_app_optical_adc_data[
            iot_app_optical_adc_data_index] = adc_value;

        iot_app_optical_adc_data_index++;

        /* 三点采齐后处理一帧。 */
        if (iot_app_optical_adc_data_index >=
            IOT_APP_OPTICAL_FRAME_SLOT_COUNT)
        {
            uint16_t frame_adc;

             /* 选择当前模式。 */
            switch (iot_app_data_optical_current_mode)
            {
                case IOT_APP_OPTICAL_MODE_MEGA:
                {
                    /* MEGA：点位滑动、中值及帧截尾。 */
                    current_data =
                        optical_adc_frame_filter_push(
                            iot_app_optical_adc_data);

                    break;
                }

                 /* 只有MEGA模式是单独处理 */
                case IOT_APP_OPTICAL_MODE_SUPER:
                case IOT_APP_OPTICAL_MODE_FINE:
                case IOT_APP_OPTICAL_MODE_HIGH_SPEED:
                {
                    /* 其他模式先取三点平均，使用32位累加。 */
                    frame_adc =
                        (uint16_t)(
                            ((uint32_t)iot_app_optical_adc_data[0] +
                             (uint32_t)iot_app_optical_adc_data[1] +
                             (uint32_t)iot_app_optical_adc_data[2] +
                             1U) /
                            3U);

                    /* 其他模式：一阶、滑动、截尾及死区。 */
                    current_data =
                        optical_adc_other_mode_filter_push(
                            frame_adc);

                    break;
                }

                default:
                {
                    /* 异常模式：直接输出三点平均。 */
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

            /* 帧计数复位。 */
            iot_app_optical_adc_data_index = 0U;
            iot_app_optical_adc_read_vdd_count = 0U;
            iot_app_optical_adc_interrupt_count = 0U;

            /* 更新光强及输出。 */
            optical_adc_result_apply(current_data);
        }
    }

    IOT_APP_OPTICAL_ADC_INTERRUPT_FLAG_CLEAR_ALL();

#if OPTICAL_ADC_ISR_TIME_TEST_ENABLE
    HAL_NPN_OUT_OFF();
#endif
#endif /* OPTICAL_ADC4_TEST_ENABLE */
}

/* DMA中断入口。 */
IOT_APP_OPTICAL_DMA_INTERRUPT_FUNC()
{
    if (IOT_APP_OPTICAL_DMA_INTERRUPT_FLAG_ACTIVE())
    {
        IOT_APP_OPTICAL_DMA_INTERRUPT_FLAG_CLEAR();
    }
}

/* ATT PWM定时器中断。 */
IOT_APP_OPTICAL_ATT_PWM_INTERRUPT_FUNC()
{
    if (IOT_APP_OPTICAL_TIMER_ATT_PWM_CHANNEL_1_INTERRUPT())
    {
        IOT_APP_OPTICAL_TIMER_ATT_PWM_CHANNEL_1_INTERRUPT_CLEAR();

        IOT_APP_OPTICAL_ATT_HI();
    }

    if (IOT_APP_OPTICAL_TIMER_ATT_PWM_UPDATE_INTERRUPT())
    {
        IOT_APP_OPTICAL_TIMER_ATT_PWM_UPDATE_INTERRUPT_CLEAR();

        IOT_APP_OPTICAL_ATT_LOW();
    }
}

/* ATT周期定时器中断。 */
IOT_APP_OPTICAL_ATT_PERIOD_INTERRUPT_FUNC()
{
#if OPTICAL_ADC4_TEST_ENABLE
    /* CH3比较点：PB0发射结束，四次ADC转换均应已完成。
     * 先处理CH3，保留可能挂起的UPDATE标志供跨周期检查使用。
     */
    if (IOT_APP_OPTICAL_TIMER_ATT_PERIOD_CHANNEL_3_INTERRUPT())
    {
        IOT_APP_OPTICAL_TIMER_ATT_PERIOD_CHANNEL_3_INTERRUPT_CLEAR();
        if (g_optical_adc4_started)
            optical_adc4_period_end();
    }
#endif

    /* UPDATE仅维护原有长短周期，不再检查/入队ADC。 */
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

/* 配置ATT周期定时器。 */
void iot_app_optical_timer_init_att_period(void)
{
    //-- 此定时器控制att的周期，也就是输出到发射头的周期，芯片经过PWM输出再经过RC过滤成一个电平值后
    //-- 会被这个定时器周期性开启，开启的信号加到发射电路上。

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
#if OPTICAL_ADC4_TEST_ENABLE
        TMR_TimeBaseStruct.period = iot_app_optical_timer3_period_short;
#else
        TMR_TimeBaseStruct.period = IOT_APP_OPTICAL_ATT_PERIOD_VALUE_25US;  /* Set period 100us, 100us / (1/48) = 4800 */
#endif
        TMR_TimeBaseStruct.repetitionCounter = 0;                           /* Repetition counter = 0x0 */
        TMR_ConfigTimeBase(TMR3, &TMR_TimeBaseStruct);

        /* Configure channel1 for read signal adc value*/
        OCcongigStruct.OC_Mode =  TMR_OC_MODE_PWM1;                     /* PWM1 mode */
        OCcongigStruct.OC_OutputState = TMR_OUTPUT_STATE_ENABLE;        /* Enable CH1 ouput */
        OCcongigStruct.OC_Polarity  = TMR_OC_POLARITY_LOW;              /* CH1  polarity is low */
#if OPTICAL_ADC4_TEST_ENABLE
        OCcongigStruct.Pulse = OPTICAL_ADC4_TEST_START_CC;
#else
        OCcongigStruct.Pulse = 144;                                      /* Set compare value, 120 -> 2.5us */
#endif
        TMR_OC1Config(TMR3, &OCcongigStruct);
        TMR_OC1PreloadConfig(TMR3, TMR_OC_PRELOAD_ENABLE);
#if OPTICAL_ADC4_TEST_ENABLE
        /* PWM2: OC1REF在CCR1处上升，给TMR15的ITR1启动。仅改CH1模式位。 */
        ADC4_REG32(TMR3, 0x18U) = (ADC4_REG32(TMR3, 0x18U) & ~(7UL << 4)) | (7UL << 4);
#endif

        /* Config PA7 for timer3 channel2 output PWM for connect adc to VDD*/
        OCcongigStruct.OC_Mode =  TMR_OC_MODE_PWM1;                     /* PWM1 mode */
        OCcongigStruct.OC_OutputState = TMR_OUTPUT_STATE_ENABLE;        /* Enable CH2 ouput */
        OCcongigStruct.OC_Polarity  = TMR_OC_POLARITY_LOW;              /* CH2  polarity is high */
#if OPTICAL_ADC4_TEST_ENABLE
        OCcongigStruct.Pulse = OPTICAL_ADC4_TEST_TX_CC;
#else
        OCcongigStruct.Pulse = 672;                                     /* 上传版: 14us */
#endif
        TMR_OC2Config(TMR3, &OCcongigStruct);
        TMR_OC2PreloadConfig(TMR3, TMR_OC_PRELOAD_ENABLE);

        /* Config PB0 for timer3 channel3 output PWM for open LED to transmit*/
        OCcongigStruct.OC_Mode =  TMR_OC_MODE_PWM1;                     /* PWM1 mode */
        OCcongigStruct.OC_OutputState = TMR_OUTPUT_STATE_ENABLE;        /* Enable CH3 ouput */
        OCcongigStruct.OC_Polarity  = TMR_OC_POLARITY_LOW;              /* CH3  polarity is low */
#if OPTICAL_ADC4_TEST_ENABLE
        OCcongigStruct.Pulse = OPTICAL_ADC4_TEST_TX_CC;
#else
        OCcongigStruct.Pulse = 672;                                     /* 上传版: 14us */
#endif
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
#if OPTICAL_ADC4_TEST_ENABLE
        /* TMR3尚未启动；先初始化从定时器。 */
        optical_adc4_timer15_init();
        /* 装载CH1/2/3预装载值，保证第一轮就使用指定相位。 */
        ADC4_REG32(TMR3, 0x14U) = 1U;
#endif

        /* Enable PWM output */
        TMR_EnablePWMOutputs(TMR3);

        /* Timer3 Commutation Interrupt */
        TMR_ClearStatusFlag(TMR3, TMR_INT_UPDATE|TMR_INT_CH1|TMR_INT_CH2|TMR_INT_CH3|TMR_INT_CH4);   //清除产生更新事件的标志位
//        TMR_EnableInterrupt(TMR3, TMR_INT_UPDATE|TMR_INT_CH1|TMR_INT_CH2|TMR_INT_CH3|TMR_INT_CH4);   //== 不再用那么多中断，影响时序
#if OPTICAL_ADC4_TEST_ENABLE
        /* CH3负责本帧处理，UPDATE只负责长短周期切换。 */
        TMR_EnableInterrupt(TMR3, TMR_INT_UPDATE | TMR_INT_CH3);
#else
        TMR_EnableInterrupt(TMR3, TMR_INT_UPDATE);
#endif
        NVIC_EnableIRQ(TMR3_IRQn);
        NVIC_EnableIRQRequest(TMR3_IRQn, 0);                    //-- 设置中断优先级，数字越大优先级越低

        /* Enable TMR3 */
#if OPTICAL_ADC4_TEST_ENABLE
        g_optical_adc4_started = 1U;
#endif
        TMR_Enable(TMR3);
    }

}

/* 配置ATT PWM定时器。 */
void iot_app_optical_timer_init_att_pwm(void)
{
    //-- 此定时器控制att的PWM信号，也就是att的强度，此信号经过rc滤波后还有放大器跟随电路，最终整形成一个电平值，
    //-- 所以此PWM不需要很精确的定时周期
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

}

/* 按模式将ATT转换为PWM比较值。 */
void iot_app_optical_set_att(uint8_t mode, int8 value) //== 设定ATT映射，PWM比较值越大光强越弱
{
#if OPTICAL_ADC4_TEST_ENABLE
    /* 仅MEGA台架测试；保留ATT硬件映射，禁止负ATT自动增光。 */
    mode = IOT_APP_OPTICAL_MODE_MEGA;
    if (value < 0) value = 0;
    if (value > 100) value = 100;
#else
    /* 手动ATT变化时检查STA记录。 */
    optical_sta_on_att_set(mode, value);
#endif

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

    {
        TMR_SetCompare1(TMR14, iot_app_optical_timer14_pwm_cc_value);
    }

#if !OPTICAL_ADC4_TEST_ENABLE
    /* PWM变化时复位滤波历史，避免旧光强拖尾。 */
    {
        static uint16_t last_pwm_cc_value = 0xffffU;

        if (last_pwm_cc_value != iot_app_optical_timer14_pwm_cc_value)
        {
            last_pwm_cc_value = iot_app_optical_timer14_pwm_cc_value;
            optical_adc_filter_reset();
        }
    }
#endif
}

/* 切换功率模式并同步相关状态。 */
void iot_app_optical_set_mode(uint8_t auto_next, uint8_t mode)
{
#if OPTICAL_ADC4_TEST_ENABLE
    (void)auto_next;
    (void)mode;
    iot_app_data_optical_current_mode = IOT_APP_OPTICAL_MODE_MEGA;
    iot_app_optical_timer3_period_short = IOT_APP_OPTICAL_ATT_PERIOD_VALUE_100US;
    iot_app_optical_timer3_period_long = IOT_APP_OPTICAL_ATT_PERIOD_VALUE_200US;
    iot_app_optical_set_att(IOT_APP_OPTICAL_MODE_MEGA, iot_app_data_optical_current_att);
#else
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
    if ((((g_att_search.running) &&
          (g_att_search.mode != mode))) ||
        optical_sta_pending_other_mode(mode))
    {
        optical_att_cancel();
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

    if (optical_sta_reference_att(mode, &current_att))
    {
        /* 使用当前模式STA参考ATT。 */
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
#endif
}

/* 配置ADC DMA通道。 */
void iot_app_optical_adc_dma_init(void)
{
    {
        /* DMA Configure */
        DMA_Config_T dmaConfig;

        /* Enable DMA clock */
        RCM_EnableAHBPeriphClock(RCM_AHB_PERIPH_DMA1);

        /* Set Peripheral Address */
        dmaConfig.peripheralAddress = (uint32_t)&ADC->DATA;//-- (uint32_t)ADC_BASE + 0x40;
        /* Set memory Address */
#if OPTICAL_ADC4_TEST_ENABLE
        dmaConfig.memoryAddress = (uint32_t)g_optical_adc4_dma;
#else
        dmaConfig.memoryAddress = (uint32_t)&iot_app_optical_adc_data;
#endif
        /* read from peripheral */
        dmaConfig.direction = DMA_DIR_PERIPHERAL;
        /* size of buffer*/
#if OPTICAL_ADC4_TEST_ENABLE
        dmaConfig.bufferSize = OPTICAL_ADC4_TEST_COUNT;
#else
        dmaConfig.bufferSize = IOT_APP_OPTICAL_ADC_DATA_BUF_SIZE;
#endif
        /* Disable Peripheral Address increase */
        dmaConfig.peripheralInc = DMA_PERIPHERAL_INC_DISABLE;
        /* Enable Memory Address increase */
        dmaConfig.memoryInc = DMA_MEMORY_INC_ENABLE;
        /* Set peripheral Data Size */
        dmaConfig.peripheralDataSize = DMA_PERIPHERAL_DATASIZE_HALFWORD;
        /* set memory Data Size */
        dmaConfig.memoryDataSize = DMA_MEMORY_DATASIZE_HALFWORD;
        /* Reset Circular Mode */
        dmaConfig.circular = DMA_CIRCULAR_ENABLE; /* 测试模式: 四点自动重装 */
        /* Disable M2M */
        dmaConfig.memoryTomemory = DMA_M2M_DISABLE;
        /* set priority */
#if OPTICAL_ADC4_TEST_ENABLE
        dmaConfig.priority = DMA_PRIORITY_LEVEL_HIGHT;
        ADC4_DMA_CH_CFG &= ~1UL;
        ADC4_DMA_CLEAR = ADC4_DMA_ALL;
#else
        dmaConfig.priority = DMA_PRIORITY_LEVEL_LOW;
#endif

        DMA_Config(DMA1_CHANNEL_1, &dmaConfig);

        //DMA_EnableInterrupt(DMA1_CHANNEL_1, DMA_INT_HTIE);
        //NVIC_EnableIRQRequest(DMA1_CH1_IRQn, 3);            //-- 设置中断优先级，数字越大优先级越低

        DMA_Enable(DMA1_CHANNEL_1);
#if OPTICAL_ADC4_TEST_ENABLE
        g_optical_adc4_armed = 1U;
#endif
    }

}

/* 配置ADC及触发源。 */
void iot_app_optical_adc_init(void)
{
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
#if OPTICAL_ADC4_TEST_ENABLE
        adcConfig.extTrigConv = ADC_EXT_TRIG_CONV_TRG4;     /* TMR15_TRGO */
        adcConfig.extTrigEdge = ADC_EXT_TRIG_EDGE_RISING;
#else
        adcConfig.extTrigConv = ADC_EXT_TRIG_CONV_TRG3;     /* Set extTrigConv*/
        adcConfig.extTrigEdge = ADC_EXT_TRIG_EDGE_FALLING;  /* Set TrigEdge*/
#endif

        ADC_Config(&adcConfig);
#if OPTICAL_ADC4_TEST_ENABLE
        ADC_ConfigChannel(ADC_CHANNEL_9, OPTICAL_ADC4_TEST_SAMPLE_TIME);
#else
        ADC_ConfigChannel(ADC_CHANNEL_9, ADC_SAMPLE_TIME_7_5);
#endif

        memset((uint8_t*)&iot_app_optical_adc_data, 0xff, sizeof(iot_app_optical_adc_data));

        #if OPTICAL_ADC4_TEST_ENABLE
        /* 校准时DMA尚未开启，避免校准数据影响首帧DMA索引。 */
        ADC_ReadCalibrationFactor();
        ADC->STS = 0xffU;
        iot_app_optical_adc_dma_init();
        ADC_EnableDMA();
        /* ADC持续生成DMA请求，DMA通道循环4点；异常帧由TMR3_CH3重同步。 */
        ADC_DMARequestMode(ADC_DMA_MODE_CIRCULAR);
        #elif 0
        iot_app_optical_adc_dma_init();
        ADC_EnableDMA();
        ADC_DMARequestMode(ADC_DMA_MODE_CIRCULAR);
        #else
        /* Enable Interrupt*/
        ADC_EnableInterrupt(ADC_INT_CC);
        NVIC_EnableIRQRequest(ADC1_COMP_IRQn, 2);           //-- 设置中断优先级，数字越大优先级越低
        #endif

#if !OPTICAL_ADC4_TEST_ENABLE
        /* Calibration: 原业务模式保持原有初始化顺序。 */
        ADC_ReadCalibrationFactor();
#endif

        /* Enable ADC*/
        ADC_Enable();

        while (!ADC_ReadStatusFlag(ADC_FLAG_ADRDY));

        iot_app_optical_adc_init_flag = 1;

        //ADC_StartConversion();
        IOT_APP_OPTICAL_ADC_START();
    }

}

//== 按键

/* 处理光学模块按键事件。 */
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

    /* 独立按键回调也屏蔽清零组合键。 */
    {
        static uint8_t combo_latched;
        const uint8_t mask = HAL_KEY_PRESET | HAL_KEY_RIGHT_SUB;
        if ((cur_keys & mask) == mask) combo_latched = 1U;
        if (combo_latched)
        {
            if (!(cur_keys & mask)) combo_latched = 0U;
            return scan_flag;
        }
        if (iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_ZERO_CALIBRATION)
            return scan_flag;
    }

    for (k = 0; k < 8; k++, key_mask<<=1)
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

/* 分发OSAL任务事件。 */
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
#if !OPTICAL_ADC4_TEST_ENABLE
        optical_att_search_process();
#endif
        return (events ^ IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_EVT);
    }
    // 丢弃未知事件
    return 0;
}

/* 轮询光学业务。 */
void iot_app_optical_poll(void)
{
#if OPTICAL_ADC4_TEST_ENABLE
    static uint8_t test_flag = 0U;

    if (test_flag == 0U)
    {
        test_flag = 1U;
        SEGGER_RTT_WriteString(0, "ADC4 TEST RUNNING\r\n");
    }

    optical_adc4_rtt_poll();
#else
    optical_sta_poll();

    if (iot_app_data_optical_current_att_backup !=
        iot_app_data_optical_auto_adjust_att)
    {
        iot_app_data_optical_current_att_backup =
            iot_app_data_optical_auto_adjust_att;

        iot_app_optical_set_att(
            iot_app_data_optical_current_mode,
            iot_app_data_optical_auto_adjust_att);
    }
#endif
}

/* 初始化光学模块及任务。 */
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

#if OPTICAL_ADC4_TEST_ENABLE
    /* 恢复原保存的手动ATT；不执行STA/Peak恢复和自动调光。 */
#ifdef _IOT_APP_COMMON_DATA_H
    iot_app_data_flash_restore();
#endif
    /* 使用现有RTT通道0；强制整帧非阻塞模式。 */
    SEGGER_RTT_SetFlagsUpBuffer(OPTICAL_ADC4_TEST_RTT_CH, SEGGER_RTT_MODE_NO_BLOCK_SKIP);
    iot_app_optical_timer_init_att_pwm();
    iot_app_optical_set_mode(0U, IOT_APP_OPTICAL_MODE_MEGA);
    optical_adc_filter_init();
    iot_app_optical_adc_init();
    iot_app_optical_timer_init_att_period(); /* 最后启动发射和采样 */
#else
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

    optical_adc_filter_init();
#endif /* OPTICAL_ADC4_TEST_ENABLE */
}

/*************************************************-*************************************************
*                                                END
**************************************************-*****************^******************************/
#ifdef __cplusplus
}
#endif
#endif
