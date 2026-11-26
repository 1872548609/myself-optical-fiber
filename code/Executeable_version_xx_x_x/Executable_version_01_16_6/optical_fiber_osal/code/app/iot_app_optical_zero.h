#ifndef IOT_APP_OPTICAL_ZERO_H
#define IOT_APP_OPTICAL_ZERO_H
#include <stdint.h>
#include "hal_types.h"
#define OPTICAL_ZERO_EVT 0x0400U /* 显示任务标定事件 */
#define IOT_APP_OPTICAL_ZERO_FACTORY_ADC 7U /* 出厂基准，待抽样确认 */
#define IOT_APP_OPTICAL_ZERO_DEFAULT_CALIBRATED 0U /* 出厂未标定 */
#define IOT_APP_OPTICAL_ZERO_FIRST_ADC 90U /* 第一段终点 */
#define IOT_APP_OPTICAL_ZERO_MAX_OFFSET 40U /* 相对出厂基准最大偏移 */
#define IOT_APP_OPTICAL_ZERO_MAX_RANGE 15U /* 采样峰峰值上限 */
void optical_zero_init(uint8_t task_id);
uint32_t optical_zero_get(void);
bool optical_zero_is_calibrated(void);
bool optical_zero_valid(uint32_t adc);
void optical_zero_restore(uint32_t adc, uint32_t calibrated);
void optical_zero_capture(uint32_t pre, uint32_t adc);
void optical_zero_process(void);
bool optical_zero_key(uint8_t keys, uint8_t hold_keys, uint32_t ms, bool allowed);
#endif
