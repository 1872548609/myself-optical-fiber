#include "hal_timer.h"

/*
 * 默认系统主频 48MHz：
 * div = 47  -> 48MHz / 48 = 1MHz
 * period = 999 -> 1000us = 1ms
 */
#define TIM15_PRESCALER          47U
#define TIM15_PERIOD             999U

volatile uint32_t g_tim15_tick_ms = 0;

void hal_tim15_init(void)
{
    TMR_TimeBase_T timeBaseConfig;

    /* TMR15 通常挂 APB2 */
    RCM_EnableAPB2PeriphClock(RCM_APB2_PERIPH_TMR15);

    timeBaseConfig.clockDivision = TMR_CKD_DIV1;
    timeBaseConfig.counterMode = TMR_COUNTER_MODE_UP;
    timeBaseConfig.div = TIM15_PRESCALER;
    timeBaseConfig.period = TIM15_PERIOD;
    timeBaseConfig.repetitionCounter = 0;

    TMR_ConfigTimeBase(TMR15, &timeBaseConfig);

    TMR_ClearIntFlag(TMR15, TMR_INT_FLAG_UPDATE);
    TMR_EnableInterrupt(TMR15, TMR_INT_UPDATE);

    /*
     * 数码管扫描优先级建议不要太高。
     * 如果光纤采样或串口中断更关键，它们优先级应高于这里。
     */
    NVIC_EnableIRQRequest(TMR15_IRQn, 2);

    TMR_Enable(TMR15);
}

void hal_tim15_start(void)
{
    TMR_ClearIntFlag(TMR15, TMR_INT_FLAG_UPDATE);
    TMR_EnableInterrupt(TMR15, TMR_INT_UPDATE);
    TMR_Enable(TMR15);
}

void hal_tim15_stop(void)
{
    TMR_DisableInterrupt(TMR15, TMR_INT_UPDATE);
    TMR_Disable(TMR15);
}

uint32_t hal_tim15_get_tick(void)
{
    return g_tim15_tick_ms;
}

void hal_tim15_irq_handler(void)
{
    if (TMR_ReadIntFlag(TMR15, TMR_INT_FLAG_UPDATE) == SET)
    {
        TMR_ClearIntFlag(TMR15, TMR_INT_FLAG_UPDATE);

        g_tim15_tick_ms++;

        hal_tim15_period_elapsed_callback();
    }
}

/*
 * 如果你的编译器不支持 __weak，
 * 就删除 __weak，然后直接在这里调用数码管扫描函数。
 */
__weak void hal_tim15_period_elapsed_callback(void)
{
    /*
     * 后续接：
     * iot_app_display_scan_once();
     */
}

