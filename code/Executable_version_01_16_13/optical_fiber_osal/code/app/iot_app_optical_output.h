/* 阈值、区域检测及NO/NC物理输出。 */

#ifndef IOT_APP_OPTICAL_OUTPUT_H
#define IOT_APP_OPTICAL_OUTPUT_H
#include <stdint.h>
/*
 * 中断耗时测试（共用 NPN 输出引脚，同一时间只测一种中断）：
 * 0：正常功能，NPN 按 NO/NC 输出；
 * 1：ADC1_COMP 中断，测组帧后的滤波、映射及输出判断；
 * 2：TMR3 中断，测 CH3 采样收尾和 UPDATE 周期切换；
 * 3：TMR14 中断，测 ATT PWM 高低电平控制。
 * 测试模式下，NPN 输出仅用于示波器测量，勿接执行器。
 */
#ifndef OPTICAL_ISR_TIME_TEST_MODE
#define OPTICAL_ISR_TIME_TEST_MODE 1U
#endif

#if (OPTICAL_ISR_TIME_TEST_MODE > 3U)
#error Invalid OPTICAL_ISR_TIME_TEST_MODE
#endif

/* 兼容原输出模块的检测开关，非零表示 NPN 引脚被测试占用。 */
#define OPTICAL_ADC_ISR_TIME_TEST_ENABLE (OPTICAL_ISR_TIME_TEST_MODE != 0U)
extern uint16_t iot_app_optical_trigger_lux;

/* 根据快速光强、滞回及连续计数更新输出。 */
void optical_output_control_update(void);

/* 切换NO/NC后立即刷新输出，不重新检测。 */
void iot_app_optical_output_mode_apply_now(void);
#endif
