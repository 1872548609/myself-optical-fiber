/* 饱和消除入口、完成处理及历史记录。 */

#ifndef IOT_APP_OPTICAL_PEAK_H
#define IOT_APP_OPTICAL_PEAK_H
#include <stdint.h>
#include "hal_types.h"
extern uint32_t iot_app_optical_peak_reduction_lux;

/* 恢复出厂时清除调节状态并恢复默认ATT。 */
void iot_app_optical_peak_factory_reset(void);

/* 打包饱和消除前ATT及增益。 */
uint32_t iot_app_optical_peak_history_nv_get(void);

/* 校验并恢复历史记录。 */
void iot_app_optical_peak_history_nv_restore(uint32_t packed_history);

/* 结束饱和消除并锁定最终ATT。 */
void iot_app_optical_peak_finish(void);

/* 开启或关闭饱和消除。 */
void iot_app_optical_peak_reduction_enable(bool enable);
#endif
