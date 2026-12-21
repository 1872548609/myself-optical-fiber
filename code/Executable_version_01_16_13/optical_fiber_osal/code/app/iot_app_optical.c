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

/* TMR3 为 48 MHz。每次发射只触发ADC一次，连续转换到CH3，再取指定三点。 */
#define OPTICAL_PULSE_TX_CC              336U  /* CH2/CH3: 12 us，保持原发射宽度 */
#define OPTICAL_PULSE_START_CC           192U  /* CH1: 4 us，与旧版第一点一致 */
#define OPTICAL_PULSE_COUNT                3U  /* 每个脉冲参与平均的点数 */
#define OPTICAL_ADC_DMA_COUNT             16U  /* 非循环DMA缓冲区，实际约8点/脉冲 */

/* 下标从0开始；默认保留约4/6/7us三个点，接近旧版4/5.75/7.5us。 */
#define OPTICAL_ADC_POINT_0                 0U
#define OPTICAL_ADC_POINT_1                 1U
#define OPTICAL_ADC_POINT_2                 2U

/* 老版本01_16_9的TMR3_TRGO实际使用TRG3；SDK/手册触发源说明不一致，
 * 沿用该项目已有配置，不使用TMR15。 */
#define OPTICAL_ADC_TRIGGER_SOURCE         ADC_EXT_TRIG_CONV_TRG3
#define OPTICAL_PULSE_END_GUARD_CC        192U  /* 预留4us，兼容25us短周期 */
#define OPTICAL_ADC_STOP_TIMEOUT_CC       144U  /* 等待停止最多约3us（不含后续重装） */
#define OPTICAL_ADC_STOP_SPIN_LIMIT        64U  /* 双重保护，禁止ISR无限等待 */
#define OPTICAL_ADC_CONT_DIAG_ENABLE        1U  /* 1: Keil观察诊断变量；0: 关闭 */

#if (IOT_APP_OPTICAL_FRAME_SLOT_COUNT != 3U) || (OPTICAL_PULSE_COUNT != 3U)
#error Optical acquisition requires three selected samples per pulse and three pulses per frame
#endif
#if (OPTICAL_ADC_POINT_0 >= OPTICAL_ADC_POINT_1) || \
    (OPTICAL_ADC_POINT_1 >= OPTICAL_ADC_POINT_2) || \
    (OPTICAL_ADC_POINT_2 >= OPTICAL_ADC_DMA_COUNT) || \
    (OPTICAL_ADC_DMA_COUNT > 65535U)
#error Invalid ADC_DMA sample indices
#endif
/* 按1.333us/点的工程预算，另外预留1us，限制所选点在12us脉冲内。
 * 这不是硬件保证值，修改下标/触发点后仍需用实测波形确认。 */
//#if (OPTICAL_PULSE_START_CC <= 48U) || \
//    (OPTICAL_PULSE_START_CC + (OPTICAL_ADC_POINT_2 + 1U) * 64U + 48U > OPTICAL_PULSE_TX_CC)
//#error Selected ADC samples may extend outside the optical pulse
//#endif
//#if (OPTICAL_PULSE_TX_CC + OPTICAL_PULSE_END_GUARD_CC >= IOT_APP_OPTICAL_ATT_PERIOD_VALUE_25US)
//#error Insufficient time after the optical pulse in high speed mode
//#endif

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

/* DMA1通道1及ADC控制/状态位。 */
#define OPT_HW_DMA_TC               (1UL << 1)
#define OPT_HW_DMA_TE               (1UL << 3)
#define OPT_HW_DMA_ALL               0x0FUL
#define OPT_HW_ADC_START            (1UL << 2)
#define OPT_HW_ADC_STOP             (1UL << 4)
#define OPT_HW_ADC_OVR              (1UL << 4)
#define OPT_HW_ADC_CLEAR_FLAGS      0x1EUL    /* EOSMP/EOC/EOSEQ/OVR，W1C */

/* DMA每个脉冲从缓冲区0开始写入，非循环，不会回头覆盖第一点。 */
static volatile uint16_t optical_adc_dma[OPTICAL_ADC_DMA_COUNT];
static uint8_t optical_adc_armed;
static uint16_t optical_adc_slots[IOT_APP_OPTICAL_FRAME_SLOT_COUNT];
static volatile uint8_t optical_adc_slot_count;
static volatile uint16_t optical_adc_pending[IOT_APP_OPTICAL_FRAME_SLOT_COUNT];
static volatile uint8_t optical_adc_frame_ready;

#if OPTICAL_ADC_CONT_DIAG_ENABLE
/* Keil Watch可直接观察：采样数、丢弃脉冲数、停止超时数；ISR不做RTT打印。 */
static volatile uint16_t optical_adc_last_sample_count;
static volatile uint32_t optical_adc_drop_count;
static volatile uint32_t optical_adc_stop_timeout_count; /* 含跨周期提前终止等待 */
#endif

/* 判定当前是否处于发射结束到下一次UPDATE前的空闲区间。 */
static uint8_t optical_adc_quiet_window(void)
{
    uint32_t arr = TMR3->AUTORLD;
    uint32_t cnt = TMR3->CNT;

    return (uint8_t)((cnt >= OPTICAL_PULSE_TX_CC) &&
                     (arr > OPTICAL_PULSE_END_GUARD_CC) &&
                     (cnt <= arr - OPTICAL_PULSE_END_GUARD_CC) &&
                     !IOT_APP_OPTICAL_TIMER_ATT_PERIOD_UPDATE_INTERRUPT());
}

/* 滤波复位时，丢弃尚未组完或未被消费的旧帧。 */
void optical_adc_capture_reset(void)
{
    optical_adc_slot_count = 0U;
    optical_adc_frame_ready = 0U;
}

static void optical_adc_drop_pulse(void)
{
    /* 当前脉冲不完整，禁止和其他周期的数据拼接成帧。 */
    optical_adc_slot_count = 0U;
#if OPTICAL_ADC_CONT_DIAG_ENABLE
    optical_adc_drop_count++;
#endif
}

/* 只停止转换，不关闭ADC/校准/重新初始化。
 * STOPCEN置位后等待硬件清除STARTCEN和STOPCEN；
 * 发生异常时有定时器超时和有限循环两重保护。 */
static uint8_t optical_adc_stop_and_wait(void)
{
    uint32_t ctrl = ADC->CTRL;
    uint32_t start = TMR3->CNT;
    uint32_t i;

    if ((ctrl & OPT_HW_ADC_START) && !(ctrl & OPT_HW_ADC_STOP))
        ADC->CTRL_B.STOPCEN = BIT_SET;

    for (i = 0U; i < OPTICAL_ADC_STOP_SPIN_LIMIT; i++)
    {
        if ((ADC->CTRL & (OPT_HW_ADC_START | OPT_HW_ADC_STOP)) == 0U)
            return 1U;

        if (((uint32_t)(TMR3->CNT - start) >= OPTICAL_ADC_STOP_TIMEOUT_CC) ||
            IOT_APP_OPTICAL_TIMER_ATT_PERIOD_UPDATE_INTERRUPT())
            break;
    }

#if OPTICAL_ADC_CONT_DIAG_ENABLE
    optical_adc_stop_timeout_count++;
#endif
    return 0U;
}

/* 仅在ADC已经停止、DMA通道已经禁用时调用。
 * 在下一次TMR3触发之前清标志、重新装载缓冲区并等待硬件触发。 */
static uint8_t optical_adc_rearm(void)
{
    (void)ADC->DATA;
    ADC->STS = OPT_HW_ADC_CLEAR_FLAGS;
    DMA1->INTFCLR = OPT_HW_DMA_ALL;

    DMA1_CHANNEL_1->CHMADDR = (uint32_t)(uintptr_t)optical_adc_dma;
    DMA1_CHANNEL_1->CHNDATA = OPTICAL_ADC_DMA_COUNT;

    if (!optical_adc_quiet_window())
        return 0U;

    DMA1_CHANNEL_1->CHCFG |= 1UL;
    /* EXTPOLSEL=上升沿：STARTCEN只进入等待下一次TMR3_TRGO状态。 */
    ADC->CTRL_B.STARTCEN = BIT_SET;

    if (((ADC->CTRL & OPT_HW_ADC_START) == 0U) ||
        !optical_adc_quiet_window())
    {
        /* 周期边界异常，立即请求停止，下一次CH3再恢复。 */
        if ((ADC->CTRL & OPT_HW_ADC_START) &&
            !(ADC->CTRL & OPT_HW_ADC_STOP))
            ADC->CTRL_B.STOPCEN = BIT_SET;
        return 0U;
    }

    optical_adc_armed = 1U;
    return 1U;
}

/* CH3发射结束：
 * 停ADC -> 冻结DMA -> 验证有效点 -> 取三点平均 -> 重装下一脉冲。
 * 即使触发异常/中断晚到，也先停止转换，不跨周期拼接数据。 */
static void optical_adc_period_end(void)
{
    uint32_t status;
    uint32_t adc_status;
    uint32_t remaining;
    uint32_t received;
    uint32_t sum = 0U;
    uint8_t slot;
    uint8_t valid;

    valid = (uint8_t)(optical_adc_armed && optical_adc_quiet_window());
    optical_adc_armed = 0U;
#if OPTICAL_ADC_CONT_DIAG_ENABLE
    optical_adc_last_sample_count = 0U;
#endif

    if (!optical_adc_stop_and_wait())
    {
        optical_adc_drop_pulse();
        return;
    }

    /* ADC停止后再禁用DMA，避免在正常采集时停DMA造成过载。 */
    DMA1_CHANNEL_1->CHCFG &= ~1UL;
    if ((DMA1_CHANNEL_1->CHCFG & 1UL) != 0U)
    {
        optical_adc_drop_pulse();
        return;
    }

    __DMB();
    status = DMA1->INTSTS;
    adc_status = ADC->STS;
    remaining = DMA1_CHANNEL_1->CHNDATA;
    received = (remaining <= OPTICAL_ADC_DMA_COUNT) ?
               (OPTICAL_ADC_DMA_COUNT - remaining) : 0U;

#if OPTICAL_ADC_CONT_DIAG_ENABLE
    optical_adc_last_sample_count = (uint16_t)received;
#endif

    /* DMA满缓冲、传输错误、ADC过载、点数不足或越界，一律丢弃。 */
    valid = (uint8_t)(valid &&
                      (received > OPTICAL_ADC_POINT_2) &&
                      (remaining != 0U) &&
                      ((status & (OPT_HW_DMA_TC | OPT_HW_DMA_TE)) == 0U) &&
                      ((adc_status & OPT_HW_ADC_OVR) == 0U) &&
                      optical_adc_quiet_window());

    if (valid)
    {
        /* 只使用指定的三个有效位置，不使用CH3后可能多扫到的点。 */
        sum = (uint32_t)optical_adc_dma[OPTICAL_ADC_POINT_0] +
              optical_adc_dma[OPTICAL_ADC_POINT_1] +
              optical_adc_dma[OPTICAL_ADC_POINT_2];
    }

    /* 正常和异常脉冲共用重装流程；来不及重装时不发布旧数据。 */
    if (!optical_adc_rearm())
        valid = 0U;

    if (!valid)
    {
        optical_adc_drop_pulse();
        return;
    }

    slot = iot_app_optical_timer3_period_count;
    if (slot == 0U)
        optical_adc_slot_count = 0U;
    if ((slot >= IOT_APP_OPTICAL_FRAME_SLOT_COUNT) || (slot != optical_adc_slot_count))
        return;

    /* 三个指定ADC点四舍五入取均值；三次发射组成一帧，后续滤波保持原逻辑。 */
    optical_adc_slots[slot] = (uint16_t)((sum + 1U) / 3U);
    optical_adc_slot_count = (uint8_t)(slot + 1U);
    if (optical_adc_slot_count == IOT_APP_OPTICAL_FRAME_SLOT_COUNT)
    {
        optical_adc_slot_count = 0U;
        /* 前一帧若仍未取走，保留前一帧，避免覆盖正在复制的数据。 */
        if (!optical_adc_frame_ready)
        {
            optical_adc_pending[0] = optical_adc_slots[0];
            optical_adc_pending[1] = optical_adc_slots[1];
            optical_adc_pending[2] = optical_adc_slots[2];
            __DMB();
            optical_adc_frame_ready = 1U;
            NVIC_SetPendingIRQ(ADC1_COMP_IRQn);
        }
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
    uint16_t frame[IOT_APP_OPTICAL_FRAME_SLOT_COUNT];
    uint16_t frame_adc;
    uint32_t current_data;

    if (!optical_adc_frame_ready)
        return;

#if (OPTICAL_ISR_TIME_TEST_MODE == 1U)
    OPTICAL_ISR_TIME_HIGH();
#endif

//    __DMB();
    frame[0] = optical_adc_pending[0];
    frame[1] = optical_adc_pending[1];
    frame[2] = optical_adc_pending[2];
//    __DMB();
    optical_adc_frame_ready = 0U;

    switch (iot_app_data_optical_current_mode)
    {
        case IOT_APP_OPTICAL_MODE_MEGA:
        {
            /* MEGA：点位滑动、中值及帧截尾。 */
            current_data =
                optical_adc_frame_filter_push(
                    frame);

            break;
        }

        case IOT_APP_OPTICAL_MODE_SUPER:
        case IOT_APP_OPTICAL_MODE_FINE:
        case IOT_APP_OPTICAL_MODE_HIGH_SPEED:
        {
            /* 其他模式先对三个脉冲均值取平均，使用32位累加。 */
            frame_adc =
                (uint16_t)(
                    ((uint32_t)frame[0] +
                     (uint32_t)frame[1] +
                     (uint32_t)frame[2] +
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
                    ((uint32_t)frame[0] +
                     (uint32_t)frame[1] +
                     (uint32_t)frame[2] +
                     1U) /
                    3U);

            current_data = frame_adc;

            break;
        }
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
        TMR_TimeBaseStruct.clockDivision = TMR_CKD_DIV1;                    /* Set clockDivision = 1 */
        TMR_TimeBaseStruct.counterMode = TMR_COUNTER_MODE_UP;               /* Up-counter */
        TMR_TimeBaseStruct.div = 0;                                         /* 48 MHz，无预分频 */
        TMR_TimeBaseStruct.period = iot_app_optical_timer3_period_short;
        TMR_TimeBaseStruct.repetitionCounter = 0;                           /* Repetition counter = 0x0 */
        TMR_ConfigTimeBase(TMR3, &TMR_TimeBaseStruct);

        /* CH1内部OC1REF在CCR1上升，直接触发ADC连续转换。 */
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
        /* TMR3直接触发ADC，不再初始化TMR15。 */
        /* 装载CH1/2/3预装载值，保证第一轮就使用指定相位。 */
        TMR3->CEG = 1U;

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

        TMR_TimeBaseStruct.clockDivision = TMR_CKD_DIV1;                    /* Set clockDivision = 1 */
        TMR_TimeBaseStruct.counterMode = TMR_COUNTER_MODE_UP;               /* Up-counter */
        TMR_TimeBaseStruct.div = 0;                                         /* 48 MHz，无预分频 */
        TMR_TimeBaseStruct.period = IOT_APP_OPTICAL_ATT_PWM_PERIOD_VALUE;   /* Set period 100us, 100us / (1/48) = 4800 */
        TMR_TimeBaseStruct.repetitionCounter = 0;                           /* Repetition counter = 0x0 */
        TMR_ConfigTimeBase(TMR14, &TMR_TimeBaseStruct);

        /* TMR14 CH1 */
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
        dmaConfig.circular = DMA_CIRCULAR_DISABLE;       /* DMA普通模式，每脉冲重装 */
        /* Disable M2M */
        dmaConfig.memoryTomemory = DMA_M2M_DISABLE;
        /* set priority */
        dmaConfig.priority = DMA_PRIORITY_LEVEL_HIGHT;
        DMA1_CHANNEL_1->CHCFG = 0U; /* 停用通道，关闭所有 DMA 中断源 */
        DMA1->INTFCLR = OPT_HW_DMA_ALL;

        DMA_Config(DMA1_CHANNEL_1, &dmaConfig);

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
        adcConfig.convMode    = ADC_CONVERSION_CONTINUOUS;  /* 每次触发后连续转换 */
        adcConfig.extTrigConv = OPTICAL_ADC_TRIGGER_SOURCE; /* TMR3_TRGO */
        adcConfig.extTrigEdge = ADC_EXT_TRIG_EDGE_RISING;

        ADC_Config(&adcConfig);
        ADC_ConfigChannel(ADC_CHANNEL_9, ADC_SAMPLE_TIME_1_5);

        /* 校准时DMA尚未开启，避免校准数据影响首帧DMA索引。 */
        ADC_ReadCalibrationFactor();
        ADC->STS = 0xffU;
        iot_app_optical_adc_dma_init();
        ADC_EnableDMA();
        /* ADC侧持续产生DMA请求；DMA控制器本身仍是普通(非循环)模式。 */
        ADC_DMARequestMode(ADC_DMA_MODE_CIRCULAR);

        /* Enable ADC*/
        ADC_Enable();

        while (!ADC_ReadStatusFlag(ADC_FLAG_ADRDY));

        /* 只启用 NVIC 向量，不使能 ADC EOC 或 DMA 传输中断。 */
        NVIC_ClearPendingIRQ(ADC1_COMP_IRQn);
        NVIC_EnableIRQRequest(ADC1_COMP_IRQn, 2);
        ADC->CTRL_B.STARTCEN = BIT_SET;
        optical_adc_armed = (uint8_t)((ADC->CTRL & OPT_HW_ADC_START) != 0U);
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
    OPTICAL_ISR_TIME_LOW();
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
