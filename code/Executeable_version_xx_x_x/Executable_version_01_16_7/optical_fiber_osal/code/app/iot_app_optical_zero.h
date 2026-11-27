#ifndef IOT_APP_OPTICAL_ZERO_H
#define IOT_APP_OPTICAL_ZERO_H
#include <stdint.h>
#include "hal_types.h"
#define OPTICAL_ZERO_EVT 0x0400U /* 显示任务标定事件 */
#define IOT_APP_OPTICAL_ZERO_FACTORY_ADC 30U /* 出厂基准，待抽样确认 */
#define IOT_APP_OPTICAL_ZERO_DEFAULT_CALIBRATED 0U /* 出厂未标定 */
#define IOT_APP_OPTICAL_ZERO_FIRST_ADC 90U /* 第一段终点 */
#define IOT_APP_OPTICAL_ZERO_MAX_OFFSET 30U /* 相对出厂基准最大偏移 */
#define IOT_APP_OPTICAL_ZERO_MAX_RANGE 10U /* 采样峰峰值上限 */
#define IOT_APP_OPTICAL_ZERO_COMPENSATION 5U /* 标定零点附加补偿值（ADC） */
void optical_zero_init(uint8_t task_id);
uint32_t optical_zero_get(void);
bool optical_zero_is_calibrated(void);
bool optical_zero_valid(uint32_t adc);
void optical_zero_restore(uint32_t adc, uint32_t calibrated);
void optical_zero_capture(uint32_t pre, uint32_t adc);
void optical_zero_process(void);
bool optical_zero_key(uint8_t keys, uint8_t hold_keys, uint32_t ms, bool allowed);
#endif

/*显示内容	失败原因	具体说明
FAIL 0	定时器启动失败	OSAL 5ms周期定时器启动失败
FAIL 1	ATT搜索运行中	调零期间ATT自动搜索正在运行
FAIL 2	STA运行中	STA算法正在执行
FAIL 3	模式发生变化	调零过程中退出MEGA模式
FAIL 4	手动ATT变化	调零期间手动ATT发生变化
FAIL 5	自动ATT变化	调零期间自动ATT发生变化
FAIL 6	采样超时	采样阶段超过1000ms
FAIL 7	死区前ADC波动超限	32点死区前ADC峰峰值超过允许范围
FAIL 8	映射ADC波动超限	32点映射ADC峰峰值超过允许范围
FAIL 9	标定零点不合法	平均ADC加补偿值后不符合零点范围
FAIL 10	Flash保存失败	公共NV参数保存接口返回失败*/
