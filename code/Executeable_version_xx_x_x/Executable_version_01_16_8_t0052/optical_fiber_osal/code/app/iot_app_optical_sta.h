/* STA开关、标定记录、单点映射及最终确认。 */

#ifndef IOT_APP_OPTICAL_STA_H
#define IOT_APP_OPTICAL_STA_H
#include <stdint.h>
#include "hal_types.h"

/* 清除待确认的STA候选记录。 */
void iot_app_optical_sta_pending_clear(void);

/* 恢复STA开关及基准ATT。 */
void iot_app_optical_sta_function_nv_restore(void);

/* 恢复各模式STA标定记录。 */
void iot_app_optical_sta_nv_restore(void);

/* 切换STA总开关。 */
void iot_app_optical_sta_function_enable(bool enable);

/* 查询STA总开关。 */
bool iot_app_optical_sta_function_is_enabled(void);

/* 处理延迟恢复请求。 */
void iot_app_optical_sta_function_restore_pending_process(void);

/* 记录指定模式的基准ATT。 */
void iot_app_optical_sta_function_capture_mode(uint8_t mode);

/* 清除当前模式STA记录。 */
void iot_app_optical_sta_clear_current_mode(void);

/* 应用指定模式STA记录。 */
void iot_app_optical_sta_apply_mode(uint8_t mode);

/* 在参考ADC附近执行STA锚定。 */
uint16_t iot_app_optical_sta_anchor_apply(uint8_t mode, uint16_t adc, uint16_t mapped_lux);

/* 查询STA运行状态。 */
bool iot_app_optical_sta_is_running(void);

/* 处理STA超时。 */
void iot_app_optical_sta_timeout(void);

/* 动画结束时验证实际显示结果。 */
bool iot_app_optical_sta_animation_finish_validate(void);

/* 启动或取消STA目标标定。 */
void iot_app_optical_sta_target_set_enable(bool enable);

/* 清除STA软件增益。 */
void optical_sta_gain_clear(void);

/* 读取增益，保留旧NV接口名称。 */
uint16_t iot_app_optical_peak_gain_get(void);

/* 恢复增益，保留旧NV接口名称。 */
void iot_app_optical_peak_gain_restore(uint16_t gain_percent_x100);

/* 应用STA软件增益。 */
uint16_t optical_sta_apply_gain(uint16_t lux);

/* 读取指定模式有效参考ATT。 */
uint8_t optical_sta_reference_att(uint8_t mode, int8_t *att);

/* 查询候选记录有效性。 */
uint8_t optical_sta_pending_valid(void);

/* 检查候选记录是否属于其他模式。 */
uint8_t optical_sta_pending_other_mode(uint8_t mode);

/* 处理手动ATT变化对STA记录的影响。 */
void optical_sta_on_att_set(uint8_t mode, int8_t value);

/* 清除STA相关状态。 */
void optical_sta_factory_reset(void);

/* 公共搜索结束后进入STA确认流程。 */
void optical_sta_search_finish(void);

/* 推进STA最终采样确认。 */
void optical_sta_final_process(void);

/* 轮询STA业务。 */
void optical_sta_poll(void);
#endif
