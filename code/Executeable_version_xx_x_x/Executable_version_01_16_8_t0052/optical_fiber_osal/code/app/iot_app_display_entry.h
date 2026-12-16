#ifndef IOT_APP_DISPLAY_ENTRY_H
#define IOT_APP_DISPLAY_ENTRY_H

#include <stdint.h>

/* 按键业务入口：非零表示已接管本次按键（MEGA拨动开关除外）。 */
/* 手动阈值：短按调整、长按加速及退出。 */
uint8_t iot_app_display_function_threshold_value(uint8_t cur_keys,
                                                 uint8_t click_keys,
                                                 uint8_t hold_keys,
                                                 uint8_t release_keys,
                                                 uint32_t poll_time_milliseconds);

/* 输出模式：进入设置、切换及保存。 */
uint8_t iot_app_display_function_set_outmode(uint8_t cur_keys,
                                             uint8_t click_keys);

/* 自动阈值：两点/自动/最大灵敏度设置及区域阈值处理。 */
uint8_t iot_app_display_function_auto_set_threshold(uint8_t cur_keys,
                                                    uint8_t click_keys,
                                                    uint8_t hold_keys,
                                                    uint8_t release_keys,
                                                    uint32_t poll_time_milliseconds);

/* 菜单入口及按键回调分发。 */
uint8_t iot_app_display_function_menu(uint8_t cur_keys,
                                      uint8_t click_keys,
                                      uint8_t hold_keys,
                                      uint8_t release_keys,
                                      uint32_t poll_time_milliseconds);

/* 恢复出厂：组合键进入、确认及参数恢复。 */
uint8_t iot_app_display_function_set_default(uint8_t cur_keys,
                                             uint8_t click_keys,
                                             uint8_t hold_keys,
                                             uint8_t release_keys,
                                             uint32_t poll_time_milliseconds);

/* MEGA拨动开关：锁定或恢复原功率模式。 */
void iot_app_display_function_mega(uint8_t click_keys);

/* 按键锁定：长按计时及锁定状态切换。 */
uint8_t iot_app_display_function_lock(uint8_t hold_keys,
                                      uint32_t poll_time_milliseconds);

/* 饱和消除：组合键入口及退出处理。 */
uint8_t iot_app_display_function_peak_reduction(uint8_t cur_keys,
                                                uint8_t hold_keys,
                                                uint32_t poll_time_milliseconds);

/* 区域检测：上下限选择、调整及保存。 */
uint8_t iot_app_display_function_area_detection_mode(uint8_t cur_keys,
                                                     uint8_t click_keys,
                                                     uint8_t hold_keys,
                                                     uint8_t release_keys,
                                                     uint32_t poll_time_milliseconds);

/* 调零：界面许可判断及组合键接管。 */
uint8_t iot_app_display_function_zero(uint8_t cur_keys,
                                      uint8_t hold_keys,
                                      uint32_t poll_time_milliseconds);

#endif
