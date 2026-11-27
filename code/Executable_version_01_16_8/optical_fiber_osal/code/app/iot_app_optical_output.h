/* 阈值、区域检测及NO/NC物理输出。 */

#ifndef IOT_APP_OPTICAL_OUTPUT_H
#define IOT_APP_OPTICAL_OUTPUT_H
#include <stdint.h>
/* 1：NPN引脚测试ADC中断耗时；0：正常输出。 */
#define OPTICAL_ADC_ISR_TIME_TEST_ENABLE 0U
extern uint16_t iot_app_optical_trigger_lux;

/* 根据快速光强、滞回及连续计数更新输出。 */
void optical_output_control_update(void);

/* 切换NO/NC后立即刷新输出，不重新检测。 */
void iot_app_optical_output_mode_apply_now(void);
#endif
