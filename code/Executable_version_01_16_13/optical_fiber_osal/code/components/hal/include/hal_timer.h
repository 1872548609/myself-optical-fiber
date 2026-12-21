#ifndef HAL_TIMER_H
#define HAL_TIMER_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "apm32f0xx_tmr.h"
#include "apm32f0xx_misc.h"
#include "apm32f0xx_rcm.h"
#include <stdint.h>

#define HAL_TIM15_TICK_MS        1U

extern volatile uint32_t g_tim15_tick_ms;

void hal_tim15_init(void);
void hal_tim15_start(void);
void hal_tim15_stop(void);
uint32_t hal_tim15_get_tick(void);

void hal_tim15_irq_handler(void);
void hal_tim15_period_elapsed_callback(void);

#ifdef __cplusplus
}
#endif

#endif
