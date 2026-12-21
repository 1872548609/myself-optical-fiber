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

#define IOT_APP_OPTICAL_LONG_PERIOD_START_COUNT                     2
#define IOT_APP_OPTICAL_SHORT_PERIOD_START_COUNT                    3

/* TMR3/TMR15均为48MHz。保持当前7us发射脉宽，每次发射硬件触发两次ADC。 */
#define OPTICAL_PULSE_TX_CC                336U  /* CH2/CH3: 7 us */
#define OPTICAL_PULSE_START_CC             156U  /* TMR3 CH1: 3.25 us */
#define OPTICAL_PULSE_FIRST_CC              12U  /* TMR15首次比较延时0.25 us */
#define OPTICAL_PULSE_STEP_CC               82U  /* 82/48 = 1.7083 us */
#define OPTICAL_PULSE_COUNT                  2U  /* 每个发射脉冲两个点 */
#define OPTICAL_ADC_DMA_COUNT    OPTICAL_PULSE_COUNT  /* 两点循环DMA */
#define OPTICAL_PULSE_END_GUARD_CC         192U  /* 下次UPDATE前预留4us */
#define OPTICAL_ADC_CONVERSION_BUDGET_CC     64U  /* 单点约1.333us工程预算 */
#define OPTICAL_ADC_SYNC_GUARD_CC            12U  /* 预留0.25us触发同步/DMA裕量 */
#define OPTICAL_ADC_CAPTURE_DIAG_ENABLE      1U  /* 1: Keil观察诊断；0: 关闭 */

/* MEGA原始六点RTT测试；不影响滤波/映射。
 * 1=每帧记录，DIV=2/4可降低日志速率，但每条仍保留原始六点。 */
#ifndef OPTICAL_MEGA_RAW_RTT_ENABLE
#define OPTICAL_MEGA_RAW_RTT_ENABLE          1U
#endif
#ifndef OPTICAL_MEGA_RAW_RTT_DIV
#define OPTICAL_MEGA_RAW_RTT_DIV             1U
#endif
#define OPTICAL_MEGA_RAW_RTT_QUEUE_SIZE      8U   /* 实际容量7帧，112字节有效载荷 */
#define OPTICAL_MEGA_RAW_RTT_POLL_BUDGET     4U   /* 每次主循环最多发送4行 */
#if (OPTICAL_MEGA_RAW_RTT_ENABLE > 1U) || (OPTICAL_MEGA_RAW_RTT_DIV < 1U)
#error Invalid MEGA raw RTT config
#endif
#if (OPTICAL_MEGA_RAW_RTT_QUEUE_SIZE < 2U) || (OPTICAL_MEGA_RAW_RTT_QUEUE_SIZE > 128U) || \
    ((OPTICAL_MEGA_RAW_RTT_QUEUE_SIZE & (OPTICAL_MEGA_RAW_RTT_QUEUE_SIZE - 1U)) != 0U)
#error MEGA RAW RTT queue size must be a power of two, 2..128
#endif

#if (IOT_APP_OPTICAL_FRAME_SLOT_COUNT != 3U) || (OPTICAL_PULSE_COUNT != 2U)
#error Optical acquisition requires two samples per pulse and three pulses per frame
#endif
#if (OPTICAL_PULSE_START_CC <= 48U) || (OPTICAL_PULSE_FIRST_CC == 0U) || \
    (OPTICAL_PULSE_FIRST_CC >= OPTICAL_PULSE_STEP_CC) || \
    (OPTICAL_PULSE_STEP_CC <= OPTICAL_ADC_CONVERSION_BUDGET_CC)
#error Invalid optical trigger timing
#endif
/* 最后一个ADC点完成、TMR15停止，均应早于CH3。
 * 这些为工程预算，不代替实际采样/模拟信号波形测试。 */
#if (OPTICAL_PULSE_START_CC + OPTICAL_PULSE_FIRST_CC + \
     (OPTICAL_PULSE_COUNT - 1U) * OPTICAL_PULSE_STEP_CC + \
     OPTICAL_ADC_CONVERSION_BUDGET_CC + OPTICAL_ADC_SYNC_GUARD_CC > OPTICAL_PULSE_TX_CC) || \
    (OPTICAL_PULSE_START_CC + OPTICAL_PULSE_COUNT * OPTICAL_PULSE_STEP_CC + \
     OPTICAL_ADC_SYNC_GUARD_CC > OPTICAL_PULSE_TX_CC)
#error Selected ADC samples may extend outside the optical pulse
#endif
#if (OPTICAL_PULSE_TX_CC + OPTICAL_PULSE_END_GUARD_CC >= IOT_APP_OPTICAL_ATT_PERIOD_VALUE_25US)
#error Insufficient time after the optical pulse in high speed mode
#endif

/*************************************************-*************************************************
*                                               MACRO
**************************************************-*****************^******************************/

/* 仅测试时直接写 NPN 的 GPIO 寄存器，避免函数调用耗时。 */
#if OPTICAL_ADC_ISR_TIME_TEST_ENABLE
#define OPTICAL_ISR_TIME_HIGH() \
    (HAL_NPN_OUT_PORT->BSC = (uint32_t)HAL_NPN_OUT_PIN)
#define OPTICAL_ISR_TIME_LOW() \
    (HAL_NPN_OUT_PORT->BR = (uint32_t)HAL_NPN_OUT_PIN)
#endif

#define IOT_APP_OPTICAL_ADC_INTERRUPT_FUNC()                        void ADC1_COMP_IRQHandler(void)
#define IOT_APP_OPTICAL_ATT_PWM_INTERRUPT_FUNC()                    void TMR14_IRQHandler(void)

#define IOT_APP_OPTICAL_ATT_PERIOD_INTERRUPT_FUNC()                 void TMR3_IRQHandler(void)

#define IOT_APP_OPTICAL_TIMER_ATT_PERIOD_CHANNEL_3_INTERRUPT()       ((TMR3->STS & TMR_INT_FLAG_CH3) != 0)
#define IOT_APP_OPTICAL_TIMER_ATT_PERIOD_CHANNEL_3_INTERRUPT_CLEAR() {TMR3->STS = ~TMR_INT_FLAG_CH3;}
#define IOT_APP_OPTICAL_TIMER_ATT_PERIOD_UPDATE_INTERRUPT()          ((TMR3->STS & TMR_INT_FLAG_UPDATE) != 0)
#define IOT_APP_OPTICAL_TIMER_ATT_PERIOD_UPDATE_INTERRUPT_CLEAR()    {TMR3->STS = ~TMR_INT_FLAG_UPDATE;}
#define IOT_APP_OPTICAL_TIMER_ATT_PERIOD_RELOAD(value)               {TMR3->AUTORLD = value;}

#define IOT_APP_OPTICAL_TIMER_ATT_PWM_CHANNEL_1_INTERRUPT()         ((TMR14->STS & TMR_INT_FLAG_CH1) != 0)
#define IOT_APP_OPTICAL_TIMER_ATT_PWM_CHANNEL_1_INTERRUPT_CLEAR()   {TMR14->STS = ~TMR_INT_FLAG_CH1;}
#define IOT_APP_OPTICAL_TIMER_ATT_PWM_UPDATE_INTERRUPT()            ((TMR14->STS & TMR_INT_FLAG_UPDATE) != 0)
#define IOT_APP_OPTICAL_TIMER_ATT_PWM_UPDATE_INTERRUPT_CLEAR()      {TMR14->STS = ~TMR_INT_FLAG_UPDATE;}

/*************************************************-*************************************************
*                                          LOCAL VARIABLES
**************************************************-*****************^******************************/
uint8_t  iot_app_optical_task_id;   // 任务ID，由OSAL分配，用于内部任务/事件处理
uint16_t iot_app_optical_timer14_pwm_cc_value = IOT_APP_OPTICAL_ATT_PWM_CC1_VALUE_MIN;//-- 0-100 : max-min, step
uint8_t  iot_app_optical_timer3_period_count = 0;
volatile uint32_t iot_app_optical_timer3_period_short = IOT_APP_OPTICAL_ATT_PERIOD_VALUE_25US;
volatile uint32_t iot_app_optical_timer3_period_long  = IOT_APP_OPTICAL_ATT_PERIOD_VALUE_50US;

/* DMA循环模式：单脉冲两次转换写入[0]、[1]，完成后硬件自动回到[0]。 */
static volatile uint16_t optical_adc_dma[OPTICAL_ADC_DMA_COUNT];
static uint8_t optical_adc_armed;
static uint16_t optical_adc_slots[IOT_APP_OPTICAL_FRAME_SLOT_COUNT];
static volatile uint8_t optical_adc_slot_count;
static volatile uint16_t optical_adc_pending[IOT_APP_OPTICAL_FRAME_SLOT_COUNT];
static volatile uint8_t optical_adc_frame_ready;

#if OPTICAL_ADC_CAPTURE_DIAG_ENABLE
static volatile uint16_t optical_adc_last_sample_count; /* 已确认的本轮点数（正常为2） */
static volatile uint32_t optical_adc_drop_count;        /* 异常脉冲计数 */
static volatile uint32_t optical_adc_tmr15_timeout_count; /* CH3时TMR15仍未结束 */
#endif

#if OPTICAL_MEGA_RAW_RTT_ENABLE
/* TMR3 CH3是唯一生产者，OSAL poll是唯一消费者。
 * 只在完整有效的MEGA帧入队；RTT缓冲满时保留未发送帧。
 * 本队列满只丢新日志，不丢正常滤波帧、不等待。 */
typedef struct
{
    uint32_t seq;
    uint16_t adc[6];
} optical_mega_raw_rtt_record_t;

static volatile optical_mega_raw_rtt_record_t optical_mega_rtt_queue[OPTICAL_MEGA_RAW_RTT_QUEUE_SIZE];
static volatile uint8_t optical_mega_rtt_head;
static volatile uint8_t optical_mega_rtt_tail;
static uint16_t optical_mega_rtt_raw[6];
static volatile uint8_t optical_mega_rtt_raw_mask;
/* seq在MEGA的第三个CH3先计数，包括采样失败的帧，因此跳号可见。 */
static volatile uint32_t optical_mega_rtt_frame_seq;
static volatile uint32_t optical_mega_rtt_drop_count;
static volatile uint32_t optical_mega_rtt_write_count;

static void optical_mega_raw_rtt_push(void)
{
    uint8_t head = optical_mega_rtt_head;
    uint8_t next = (uint8_t)((head + 1U) & (OPTICAL_MEGA_RAW_RTT_QUEUE_SIZE - 1U));
    uint8_t i;

#if (OPTICAL_MEGA_RAW_RTT_DIV != 1U)
    if ((optical_mega_rtt_frame_seq % OPTICAL_MEGA_RAW_RTT_DIV) != 0U)
        return;
#endif

    if (next == optical_mega_rtt_tail)
    {
        optical_mega_rtt_drop_count++;
        return;
    }

    optical_mega_rtt_queue[head].seq = optical_mega_rtt_frame_seq;
    for (i = 0U; i < 6U; i++)
        optical_mega_rtt_queue[head].adc[i] = optical_mega_rtt_raw[i];

    /* 数据全部写好后再发布head，避免主循环读到未完成的帧。 */
    __DMB();
    optical_mega_rtt_head = next;
}

/* 十进制整数转换，仅用于主循环，避免printf的大栈和格式化开销。 */
static char *optical_mega_rtt_u32(char *out, uint32_t value)
{
    char tmp[10];
    uint8_t n = 0U;
    uint32_t q;

    do
    {
        q = value / 10U;
        tmp[n++] = (char)('0' + (value - q * 10U));
        value = q;
    } while (value != 0U);

    do
    {
        *out++ = tmp[--n];
    } while (n != 0U);
    return out;
}

static void optical_mega_raw_rtt_poll(void)
{
    uint8_t tail, i, budget;
    char line[48];
    char *p;

    if (iot_app_data_optical_current_mode != IOT_APP_OPTICAL_MODE_MEGA)
    {
        /* 退出MEGA后丢弃尚未发出的日志，不向其他模式打印。
         * 不复位全局序号/丢帧统计，保留调试信息。 */
        optical_mega_rtt_tail = optical_mega_rtt_head;
        return;
    }

    for (budget = 0U; budget < OPTICAL_MEGA_RAW_RTT_POLL_BUDGET; budget++)
    {
        tail = optical_mega_rtt_tail;
        if (tail == optical_mega_rtt_head)
            return;

        /* 最长42字节(seq 10位+6个4位ADC+逗号+CRLF)。
         * 空间不够则下次poll重试，同一帧不提前出队。 */
        if (SEGGER_RTT_GetAvailWriteSpace(0U) < 42U)
            return;

        __DMB();
        p = optical_mega_rtt_u32(line, optical_mega_rtt_queue[tail].seq);
        for (i = 0U; i < 6U; i++)
        {
            *p++ = ',';
            p = optical_mega_rtt_u32(p, optical_mega_rtt_queue[tail].adc[i]);
        }
        *p++ = '\r';
        *p++ = '\n';

        /* Channel0单一写入者。一次写整行，成功返回1；不锁中断、
         * 不阻塞、不发半行。禁止同时开启其他IRQ内的Channel0日志。 */
        if (SEGGER_RTT_WriteSkipNoLock(0U, line, (unsigned)(p - line)) == 0U)
            return;

        __DMB();
        optical_mega_rtt_tail = (uint8_t)((tail + 1U) & (OPTICAL_MEGA_RAW_RTT_QUEUE_SIZE - 1U));
        optical_mega_rtt_write_count++;
    }
}
#endif

/* TMR3 CH1 OC1REF -> TMR15 ITR1 -> TMR15 CH1 OC1REF -> ADC。
 * TMR15的单脉冲模式配合REPCNT=1，只产生两次比较上升沿。
 * 所有初始化使用APM32 SDK；内部TRGO无需GPIO复用输出/定时器中断。 */
static void optical_adc_timer15_init(void)
{
    TMR_TimeBase_T timeBase;
    TMR_OCConfig_T oc;

    RCM_EnableAPB2PeriphClock(RCM_APB2_PERIPH_TMR15);
    TMR_Reset(TMR15);

    TMR_ConfigTimeBaseStruct(&timeBase);
    timeBase.div = 0U;
    timeBase.counterMode = TMR_COUNTER_MODE_UP;
    timeBase.clockDivision = TMR_CKD_DIV1;
    timeBase.period = OPTICAL_PULSE_STEP_CC - 1U;
    timeBase.repetitionCounter = OPTICAL_PULSE_COUNT - 1U;
    TMR_ConfigTimeBase(TMR15, &timeBase);

    TMR_OCConfigStructInit(&oc);
    oc.OC_Mode = TMR_OC_MODE_PWM2;
    oc.OC_OutputState = TMR_OUTPUT_STATE_DISABLE;
    oc.OC_Polarity = TMR_OC_POLARITY_HIGH;
    oc.Pulse = OPTICAL_PULSE_FIRST_CC;
    TMR_OC1Config(TMR15, &oc);
    TMR_OC1PreloadConfig(TMR15, TMR_OC_PRELOAD_DISABLE);

    TMR_SelectOnePulseMode(TMR15, TMR_OPMODE_SINGLE);
    TMR_SelectOutputTrigger(TMR15, TMR_TRGOSOURCE_OC1REF);

    /* 重装PSC和重复计数器，初始CNT=0，清除初始化产生的UPDATE。 */
    TMR_GenerateEvent(TMR15, TMR_EVENT_UPDATE);
    TMR_SetCounter(TMR15, 0U);
    TMR_ClearStatusFlag(TMR15, TMR_FLAG_UPDATE | TMR_FLAG_CH1);
    TMR_SelectInputTrigger(TMR15, TMR_TS_ITR1);
    TMR_SelectSlaveMode(TMR15, TMR_SLAVEMODE_TRIGGER);
    /* 不调用TMR_Enable(TMR15)，等待TMR3 CH1的硬件启动边沿。 */
}

/* 发射已结束且距离下一次UPDATE还有保护时间。
 * 中断内直接读取状态以减少函数调用；初始化均使用SDK函数。 */
static uint8_t optical_adc_quiet_window(void)
{
    uint32_t arr = TMR3->AUTORLD;
    uint32_t cnt = TMR3->CNT;

    return (uint8_t)((cnt >= OPTICAL_PULSE_TX_CC) &&
                     (arr > OPTICAL_PULSE_END_GUARD_CC) &&
                     (cnt <= arr - OPTICAL_PULSE_END_GUARD_CC) &&
                     !IOT_APP_OPTICAL_TIMER_ATT_PERIOD_UPDATE_INTERRUPT());
}

void optical_adc_capture_reset(void)
{
    /* 模式/ATT/初始化复位时，防止中断读到半复位的状态。 */
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    optical_adc_slot_count = 0U;
    optical_adc_frame_ready = 0U;
#if OPTICAL_MEGA_RAW_RTT_ENABLE
    optical_mega_rtt_raw_mask = 0U;
#endif
    __set_PRIMASK(primask);
}

static void optical_adc_drop_pulse(void)
{
    optical_adc_armed = 0U;
    optical_adc_slot_count = 0U;
#if OPTICAL_ADC_CAPTURE_DIAG_ENABLE
    optical_adc_drop_count++;
#endif
}

/* 仅异常路径：TMR15已停止，且在空闲窗口内，重新同步DMA。
 * 不停止ADC；单次转换完成后，ADC保持等待下一次外部触发。 */
static void optical_adc_recover(void)
{
    DMA_Disable(DMA1_CHANNEL_1);
    if (DMA1_CHANNEL_1->CHCFG_B.CHEN != 0U)
        return;

    (void)ADC_ReadConversionValue();
    ADC_ClearStatusFlag(ADC_FLAG_CSMP | ADC_FLAG_CC | ADC_FLAG_CS | ADC_FLAG_OVR);
    DMA_ClearStatusFlag(DMA1_FLAG_AL1);
    DMA_SetDataNumber(DMA1_CHANNEL_1, OPTICAL_ADC_DMA_COUNT);
    TMR_ClearStatusFlag(TMR15, TMR_FLAG_UPDATE);

    if (!optical_adc_quiet_window() || TMR15->CTRL1_B.CNTEN)
        return;

    DMA_Enable(DMA1_CHANNEL_1);
    /* 正常情况下启动位一直保持；异常时若启动位已清，再进入等待触发。 */
    if (!ADC_ReadStatusFlag(ADC_FLAG_ADCSTA))
        ADC_StartConversion();

    if (optical_adc_quiet_window())
        optical_adc_armed = (uint8_t)(ADC_ReadStatusFlag(ADC_FLAG_ADCSTA) != 0U);
}

/* CH3：TMR15应已自动停止，DMA应已循环重装。
 * 正常路径不停止ADC、不等待、不关闭或重装DMA，只读两点、清标志、组帧。
 * 异常脉冲丢弃并在安全窗口同步，避免跨周期使用旧数据。 */
static void optical_adc_period_end(void)
{
    uint32_t status;
    uint32_t remaining;
    uint32_t sum;
    uint16_t adc0, adc1;
    uint8_t slot;

#if OPTICAL_MEGA_RAW_RTT_ENABLE
    /* 失败帧也计序号；不让数据分析误把不连续样本当连续样本。 */
    if ((iot_app_data_optical_current_mode == IOT_APP_OPTICAL_MODE_MEGA) &&
        (iot_app_optical_timer3_period_count == IOT_APP_OPTICAL_FRAME_SLOT_COUNT - 1U))
        optical_mega_rtt_frame_seq++;
#endif

#if OPTICAL_ADC_CAPTURE_DIAG_ENABLE
    optical_adc_last_sample_count = 0U;
#endif
    if (!optical_adc_quiet_window())
    {
        optical_adc_drop_pulse();
        return;
    }

    if (TMR15->CTRL1_B.CNTEN)
    {
#if OPTICAL_ADC_CAPTURE_DIAG_ENABLE
        optical_adc_tmr15_timeout_count++;
#endif
        optical_adc_drop_pulse();
        return;
    }

    status = DMA1->INTSTS;
    remaining = DMA1_CHANNEL_1->CHNDATA;
#if OPTICAL_ADC_CAPTURE_DIAG_ENABLE
    if (remaining <= OPTICAL_ADC_DMA_COUNT)
    {
        optical_adc_last_sample_count =
            (uint16_t)(((status & DMA1_FLAG_TF1) && (remaining == OPTICAL_ADC_DMA_COUNT)) ?
                OPTICAL_ADC_DMA_COUNT : (OPTICAL_ADC_DMA_COUNT - remaining));
    }
#endif
    if (!optical_adc_armed ||
        !(TMR15->STS & TMR_FLAG_UPDATE) ||
        (remaining != OPTICAL_ADC_DMA_COUNT) ||
        ((status & (DMA1_FLAG_TF1 | DMA1_FLAG_TE1)) != DMA1_FLAG_TF1) ||
        (ADC->STS & ADC_FLAG_OVR))
    {
        optical_adc_drop_pulse();
        if (optical_adc_quiet_window())
            optical_adc_recover();
        return;
    }

    __DMB();
    adc0 = optical_adc_dma[0];
    adc1 = optical_adc_dma[1];
    sum = (uint32_t)adc0 + adc1;

    if (!optical_adc_quiet_window())
    {
        optical_adc_drop_pulse();
        return;
    }

    /* 清本轮DMA完成/半传输标志及TMR15 UPDATE，下一轮重新验证。
     * 正常路径使用SDK定义的位名直接清寄存器，节省中断开销。 */
    DMA1->INTFCLR = DMA1_FLAG_AL1;
    TMR15->STS = ~(uint32_t)TMR_FLAG_UPDATE;

    slot = iot_app_optical_timer3_period_count;
    if (slot == 0U)
        optical_adc_slot_count = 0U;
    if ((slot >= IOT_APP_OPTICAL_FRAME_SLOT_COUNT) || (slot != optical_adc_slot_count))
        return;

    /* 各模式均保存两个原始点的和（0..8190），不提前取整。
     * 完整帧含三个累加值，等价于保存六个ADC点后统一求平均。 */
    optical_adc_slots[slot] = (uint16_t)sum;
#if OPTICAL_MEGA_RAW_RTT_ENABLE
    if (slot == 0U)
        optical_mega_rtt_raw_mask = 0U;
    if (iot_app_data_optical_current_mode == IOT_APP_OPTICAL_MODE_MEGA)
    {
        optical_mega_rtt_raw[2U * slot] = adc0;
        optical_mega_rtt_raw[2U * slot + 1U] = adc1;
        optical_mega_rtt_raw_mask |= (uint8_t)(1U << slot);
    }
    else
        optical_mega_rtt_raw_mask = 0U;
#endif
    optical_adc_slot_count = (uint8_t)(slot + 1U);
    if (optical_adc_slot_count == IOT_APP_OPTICAL_FRAME_SLOT_COUNT)
    {
        optical_adc_slot_count = 0U;
        if (!optical_adc_frame_ready)
        {
            optical_adc_pending[0] = optical_adc_slots[0];
            optical_adc_pending[1] = optical_adc_slots[1];
            optical_adc_pending[2] = optical_adc_slots[2];
            __DMB();
            optical_adc_frame_ready = 1U;
            NVIC_SetPendingIRQ(ADC1_COMP_IRQn);
        }
#if OPTICAL_MEGA_RAW_RTT_ENABLE
        /* 即使上一滤波帧仍pending，也可以独立记录本轮完整原始六点。 */
        if ((iot_app_data_optical_current_mode == IOT_APP_OPTICAL_MODE_MEGA) &&
            (optical_mega_rtt_raw_mask == 0x07U))
            optical_mega_raw_rtt_push();
        optical_mega_rtt_raw_mask = 0U;
#endif
    }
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


/* ADC 不开单次转换中断。整帧就绪时由 CH3 软件挂起原 ADC 中断，
 * 保持原业务优先级，滤波和光强计算期间 TMR3/TMR14 仍可及时响应。 */
IOT_APP_OPTICAL_ADC_INTERRUPT_FUNC()
{
    uint32_t sum;
    uint16_t frame_adc;
    uint32_t current_data;

    if (!optical_adc_frame_ready)
        return;

#if (OPTICAL_ISR_TIME_TEST_MODE == 1U)
    OPTICAL_ISR_TIME_HIGH();
#endif

    /* 读取三个脉冲的两点累加值，相当于一次累加六个原始ADC。
     * 0..24570，使用32位计算，最后统一四舍五入。 */
    __DMB();
    sum = (uint32_t)optical_adc_pending[0] +
          (uint32_t)optical_adc_pending[1] +
          (uint32_t)optical_adc_pending[2];
    __DMB();
    optical_adc_frame_ready = 0U;

    frame_adc = (uint16_t)((sum + 3U) / 6U);

    /* 保留原两个独立滤波分支，每个完整大周期只更新对应窗口一次。 */
    switch (iot_app_data_optical_current_mode)
    {
        case IOT_APP_OPTICAL_MODE_MEGA:
            /* 六点平均 -> 24帧截尾；4 ADC死区在finalize中处理。 */
            current_data = optical_adc_mega_filter_push(frame_adc);
            break;

        case IOT_APP_OPTICAL_MODE_SUPER:
        case IOT_APP_OPTICAL_MODE_FINE:
        case IOT_APP_OPTICAL_MODE_HIGH_SPEED:
            /* 六点平均 -> 一阶 -> 24帧截尾 -> 3 ADC死区。 */
            current_data = optical_adc_other_mode_filter_push(frame_adc);
            break;

        default:
            /* 保持原异常模式回退逻辑。 */
            current_data = frame_adc;
            break;
    }

    optical_adc_result_apply(current_data);

#if (OPTICAL_ISR_TIME_TEST_MODE == 1U)
    OPTICAL_ISR_TIME_LOW();
#endif
}

/* ATT PWM定时器中断。 */
IOT_APP_OPTICAL_ATT_PWM_INTERRUPT_FUNC()
{
#if (OPTICAL_ISR_TIME_TEST_MODE == 3U)
    OPTICAL_ISR_TIME_HIGH();
#endif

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
#if (OPTICAL_ISR_TIME_TEST_MODE == 3U)
    OPTICAL_ISR_TIME_LOW();
#endif
}

/* ATT周期定时器中断。 */
IOT_APP_OPTICAL_ATT_PERIOD_INTERRUPT_FUNC()
{
#if (OPTICAL_ISR_TIME_TEST_MODE == 2U)
    OPTICAL_ISR_TIME_HIGH();
#endif

    /* 先检查 CH3，保留 UPDATE 挂起状态供采样跨周期检测。 */
    if (IOT_APP_OPTICAL_TIMER_ATT_PERIOD_CHANNEL_3_INTERRUPT())
    {
        IOT_APP_OPTICAL_TIMER_ATT_PERIOD_CHANNEL_3_INTERRUPT_CLEAR();
        optical_adc_period_end();
    }

    /* UPDATE 只负责原来的长短周期切换。 */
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
#if (OPTICAL_ISR_TIME_TEST_MODE == 2U)
    OPTICAL_ISR_TIME_LOW();
#endif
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

        /* config TMR3 */
        TMR_ConfigTimeBaseStruct(&TMR_TimeBaseStruct);
        TMR_TimeBaseStruct.clockDivision = TMR_CKD_DIV1;                    /* Set clockDivision = 1 */
        TMR_TimeBaseStruct.counterMode = TMR_COUNTER_MODE_UP;               /* Up-counter */
        TMR_TimeBaseStruct.div = 0;                                         /* 48 MHz，无预分频 */
        TMR_TimeBaseStruct.period = iot_app_optical_timer3_period_short;
        TMR_TimeBaseStruct.repetitionCounter = 0;                           /* Repetition counter = 0x0 */
        TMR_ConfigTimeBase(TMR3, &TMR_TimeBaseStruct);

        /* CH1内部OC1REF在CCR1上升，硬件启动TMR15。 */
        TMR_OCConfigStructInit(&OCcongigStruct);
        OCcongigStruct.OC_Mode = TMR_OC_MODE_PWM2;
        OCcongigStruct.OC_OutputState = TMR_OUTPUT_STATE_ENABLE;        /* Enable CH1 ouput */
        OCcongigStruct.OC_Polarity  = TMR_OC_POLARITY_LOW;              /* CH1  polarity is low */
        OCcongigStruct.Pulse = OPTICAL_PULSE_START_CC;
        TMR_OC1Config(TMR3, &OCcongigStruct);
        TMR_OC1PreloadConfig(TMR3, TMR_OC_PRELOAD_ENABLE);

        /* Config PA7 for timer3 channel2 output PWM for connect adc to VDD*/
        OCcongigStruct.OC_Mode =  TMR_OC_MODE_PWM1;                     /* PWM1 mode */
        OCcongigStruct.OC_OutputState = TMR_OUTPUT_STATE_ENABLE;        /* Enable CH2 ouput */
        OCcongigStruct.OC_Polarity  = TMR_OC_POLARITY_LOW;              /* CH2  polarity is low */
        OCcongigStruct.Pulse = OPTICAL_PULSE_TX_CC;
        TMR_OC2Config(TMR3, &OCcongigStruct);
        TMR_OC2PreloadConfig(TMR3, TMR_OC_PRELOAD_ENABLE);

        /* Config PB0 for timer3 channel3 output PWM for open LED to transmit*/
        OCcongigStruct.OC_Mode =  TMR_OC_MODE_PWM1;                     /* PWM1 mode */
        OCcongigStruct.OC_OutputState = TMR_OUTPUT_STATE_ENABLE;        /* Enable output */
        OCcongigStruct.OC_Polarity  = TMR_OC_POLARITY_LOW;              /* CH3  polarity is low */
        OCcongigStruct.Pulse = OPTICAL_PULSE_TX_CC;
        TMR_OC3Config(TMR3, &OCcongigStruct);
        TMR_OC3PreloadConfig(TMR3, TMR_OC_PRELOAD_ENABLE);

        TMR_EnableMasterSlaveMode(TMR3);
        TMR_SelectOutputTrigger(TMR3, TMR_TRGOSOURCE_OC1REF);
        /* 装载CH1/2/3预装载值，再让TMR15等待TMR3触发。 */
        TMR_GenerateEvent(TMR3, TMR_EVENT_UPDATE);
        optical_adc_timer15_init();

        /* Enable PWM output */
        TMR_EnablePWMOutputs(TMR3);

        /* Timer3 Commutation Interrupt */
        TMR_ClearStatusFlag(TMR3, TMR_INT_UPDATE|TMR_INT_CH1|TMR_INT_CH2|TMR_INT_CH3|TMR_INT_CH4);   //清除产生更新事件的标志位
        /* CH3 收取本次脉冲，UPDATE 切换长短周期。 */
        TMR_EnableInterrupt(TMR3, TMR_INT_UPDATE | TMR_INT_CH3);
        NVIC_EnableIRQ(TMR3_IRQn);
        NVIC_EnableIRQRequest(TMR3_IRQn, 0);                    //-- 设置中断优先级，数字越大优先级越低

        /* Enable TMR3 */
        TMR_Enable(TMR3);
    }

}

/* 配置ATT PWM定时器。 */
void iot_app_optical_timer_init_att_pwm(void)
{
    //-- 此定时器控制att的PWM信号，也就是att的强度，此信号经过rc滤波后还有放大器跟随电路，最终整形成一个电平值，
    //-- 所以此PWM不需要很精确的定时周期
    {
        TMR_TimeBase_T TMR_TimeBaseStruct;
        TMR_OCConfig_T OCcongigStruct;

        RCM_EnableAPB1PeriphClock(RCM_APB1_PERIPH_TMR14);

        TMR_ConfigTimeBaseStruct(&TMR_TimeBaseStruct);
        TMR_TimeBaseStruct.clockDivision = TMR_CKD_DIV1;                    /* Set clockDivision = 1 */
        TMR_TimeBaseStruct.counterMode = TMR_COUNTER_MODE_UP;               /* Up-counter */
        TMR_TimeBaseStruct.div = 0;                                         /* 48 MHz，无预分频 */
        TMR_TimeBaseStruct.period = IOT_APP_OPTICAL_ATT_PWM_PERIOD_VALUE;   /* Set period 100us, 100us / (1/48) = 4800 */
        TMR_TimeBaseStruct.repetitionCounter = 0;                           /* Repetition counter = 0x0 */
        TMR_ConfigTimeBase(TMR14, &TMR_TimeBaseStruct);

        /* TMR14 CH1 */
        TMR_OCConfigStructInit(&OCcongigStruct);
        OCcongigStruct.OC_Mode =  TMR_OC_MODE_PWM1;                 /* PWM1 mode */
        OCcongigStruct.OC_Idlestate  = TMR_OCIDLESTATE_RESET;       /* Idle State is reset */
        OCcongigStruct.OC_NIdlestate = TMR_OCNIDLESTATE_RESET;      /* NIdle State is reset */
        OCcongigStruct.OC_OutputNState = TMR_OUTPUT_NSTATE_DISABLE; /* 关闭互补输出 */
        OCcongigStruct.OC_OutputState = TMR_OUTPUT_STATE_ENABLE;    /* Enable output */
        OCcongigStruct.OC_Polarity  = TMR_OC_POLARITY_HIGH;         /* CH1 high */
        OCcongigStruct.OC_NPolarity = TMR_OC_NPOLARITY_HIGH;        /* CH1N high */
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
    /* 手动ATT变化时检查STA记录。 */
    optical_sta_on_att_set(mode, value);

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

    /* PWM变化时复位滤波历史，避免旧光强拖尾。 */
    {
        static uint16_t last_pwm_cc_value = 0xffffU;

        if (last_pwm_cc_value != iot_app_optical_timer14_pwm_cc_value)
        {
            last_pwm_cc_value = iot_app_optical_timer14_pwm_cc_value;
            optical_adc_filter_reset();
        }
    }
}

/* 切换功率模式并同步相关状态。 */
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

    if (old_mode != mode)
        optical_adc_capture_reset();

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
}

/* 配置ADC DMA通道。 */
void iot_app_optical_adc_dma_init(void)
{
    {
        /* DMA Configure */
        DMA_Config_T dmaConfig;

        /* Enable DMA clock */
        RCM_EnableAHBPeriphClock(RCM_AHB_PERIPH_DMA1);
        DMA_Reset(DMA1_CHANNEL_1);
        DMA_ConfigStructInit(&dmaConfig);

        /* Set Peripheral Address */
        dmaConfig.peripheralAddress = (uint32_t)(uintptr_t)&ADC->DATA;
        /* Set memory Address */
        dmaConfig.memoryAddress = (uint32_t)(uintptr_t)optical_adc_dma;
        /* read from peripheral */
        dmaConfig.direction = DMA_DIR_PERIPHERAL;
        /* size of buffer*/
        dmaConfig.bufferSize = OPTICAL_ADC_DMA_COUNT;
        /* Disable Peripheral Address increase */
        dmaConfig.peripheralInc = DMA_PERIPHERAL_INC_DISABLE;
        /* Enable Memory Address increase */
        dmaConfig.memoryInc = DMA_MEMORY_INC_ENABLE;
        /* Set peripheral Data Size */
        dmaConfig.peripheralDataSize = DMA_PERIPHERAL_DATASIZE_HALFWORD;
        /* set memory Data Size */
        dmaConfig.memoryDataSize = DMA_MEMORY_DATASIZE_HALFWORD;
        dmaConfig.circular = DMA_CIRCULAR_ENABLE;        /* 两点循环，正常路径自动重装 */
        /* Disable M2M */
        dmaConfig.memoryTomemory = DMA_M2M_DISABLE;
        /* set priority */
        dmaConfig.priority = DMA_PRIORITY_LEVEL_HIGHT;
        DMA_Config(DMA1_CHANNEL_1, &dmaConfig);
        DMA_ClearStatusFlag(DMA1_FLAG_AL1);

        DMA_Enable(DMA1_CHANNEL_1);
        optical_adc_armed = 0U; /* 等ADC进入等待外部触发状态后置1 */
    }

}

/* 配置ADC及触发源。 */
void iot_app_optical_adc_init(void)
{
    {
        GPIO_Config_T gpioConfig = {0};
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
        adcConfig.convMode    = ADC_CONVERSION_SINGLE;      /* 每次硬件触发只转换一次 */
        adcConfig.extTrigConv = ADC_EXT_TRIG_CONV_TRG4;     /* TMR15_TRGO */
        adcConfig.extTrigEdge = ADC_EXT_TRIG_EDGE_RISING;

        ADC_Config(&adcConfig);
        ADC_ConfigChannel(ADC_CHANNEL_9, ADC_SAMPLE_TIME_1_5);

        /* 校准时DMA尚未开启，避免校准数据影响首帧DMA索引。 */
        ADC_ReadCalibrationFactor();
        ADC_ClearStatusFlag(ADC_FLAG_ADRDY | ADC_FLAG_CSMP | ADC_FLAG_CC |
                            ADC_FLAG_CS | ADC_FLAG_OVR | ADC_FLAG_AWD);
        iot_app_optical_adc_dma_init();
        ADC_EnableDMA();
        /* ADC及DMA均配置循环请求/搬运，连续响应各次独立触发。 */
        ADC_DMARequestMode(ADC_DMA_MODE_CIRCULAR);

        /* Enable ADC*/
        ADC_Enable();

        while (!ADC_ReadStatusFlag(ADC_FLAG_ADRDY));

        /* 只启用 NVIC 向量，不使能 ADC EOC 或 DMA 传输中断。 */
        NVIC_ClearPendingIRQ(ADC1_COMP_IRQn);
        NVIC_EnableIRQRequest(ADC1_COMP_IRQn, 2);
        ADC_StartConversion();
        optical_adc_armed = (uint8_t)(ADC_ReadStatusFlag(ADC_FLAG_ADCSTA) != 0U);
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

    /* 保留原按键扫描逻辑，本回调只消费单击事件。 */
    (void)hold_keys;
    (void)release_keys;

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
        optical_att_search_process();
        return (events ^ IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_EVT);
    }
    // 丢弃未知事件
    return 0;
}

/* 轮询光学业务。 */
void iot_app_optical_poll(void)
{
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
#if OPTICAL_MEGA_RAW_RTT_ENABLE
    optical_mega_raw_rtt_poll();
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
#if OPTICAL_ADC_ISR_TIME_TEST_ENABLE
    /* 测试引脚的空闲状态为低，先初始化再启动定时器。 */
    HAL_NPN_OUT_OFF();
#endif

    iot_app_optical_adc_init();
    iot_app_optical_timer_init_att_pwm();

#ifdef _IOT_APP_COMMON_DATA_H
    iot_app_data_flash_restore();
#endif

    /* 恢复四个模式各自的 STA 单点记录。 */
    iot_app_optical_sta_nv_restore();

    /* 恢复 STA 总开关及本轮开启前 ATT 备份。 */
    iot_app_optical_sta_function_nv_restore();

    iot_app_optical_set_mode(0U, iot_app_data_optical_current_mode);
    iot_app_optical_sta_function_restore_pending_process();

    HalKeyCallbackRegister(iot_app_optical_key_callback);

    optical_adc_filter_init();

#if OPTICAL_MEGA_RAW_RTT_ENABLE
    /* 在启动发射前初始化RTT；运行时只由OSAL主循环写Channel0。 */
    SEGGER_RTT_Init();
    SEGGER_RTT_SetFlagsUpBuffer(0U, SEGGER_RTT_MODE_NO_BLOCK_SKIP);
#endif

    /* 先完成模式、ATT 和滤波初始化，最后启动发射与同步采样。 */
    optical_adc_capture_reset();
    iot_app_optical_timer3_period_count = 0U;
    iot_app_optical_timer_init_att_period();
}

/*************************************************-*************************************************
*                                                END
**************************************************-*****************^******************************/
#ifdef __cplusplus
}
#endif
#endif
