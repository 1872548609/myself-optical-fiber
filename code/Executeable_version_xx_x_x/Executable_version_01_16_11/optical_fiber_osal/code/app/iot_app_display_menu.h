#ifndef IOT_APP_DISPLAY_MENU_H
#define IOT_APP_DISPLAY_MENU_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 菜单回调：item 为当前菜单节点，keys 为按键掩码。
 * hold_count 为长按计数，poll_time 为扫描间隔（ms）。 */
extern void iot_app_menu_item_normal_cb_enter(void *item);
extern void iot_app_menu_item_normal_cb_exit(void *item);
extern void iot_app_menu_item_normal_cb_click_key(void *item, uint8_t keys);
extern void iot_app_menu_item_normal_cb_hold_key(void *item, uint8_t keys, uint16_t *hold_count, uint32_t poll_time);

extern void iot_app_menu_item_level_1_cb_click_key(void *item, uint8_t keys);
extern void iot_app_menu_item_level_2_cb_click_key(void *item, uint8_t keys);
extern void iot_app_menu_item_level_3_cb_click_key(void *item, uint8_t keys);
extern void iot_app_menu_item_level_4_cb_click_key(void *item, uint8_t keys);

extern void iot_app_menu_item_root_cb_hold_key(void *item, uint8_t keys, uint16_t *hold_count, uint32_t poll_time);
extern void iot_app_menu_item_setting_power_child_cb_click_key(void *item, uint8_t keys);

extern void iot_app_menu_item_set_att_cb_enter(void *item);
extern void iot_app_menu_item_set_att_cb_exit(void *item);
extern void iot_app_menu_item_set_att_cb_click_key(void *item, uint8_t keys);
extern void iot_app_menu_item_set_att_cb_hold_key(void *item, uint8_t keys, uint16_t *hold_count, uint32_t poll_time);
extern void iot_app_menu_item_set_att_cb_release_key(void *item, uint8_t keys);

extern void iot_app_menu_item_set_sta_cb_enter(void *item);
extern void iot_app_menu_item_set_sta_cb_exit(void *item);
extern void iot_app_menu_item_set_sta_cb_click_key(void *item, uint8_t keys);
extern void iot_app_menu_item_set_sta_cb_hold_key(void *item, uint8_t keys, uint16_t *hold_count, uint32_t poll_time);
extern void iot_app_menu_item_set_sta_cb_release_key(void *item, uint8_t keys);

extern void iot_app_menu_item_end_cb_enter(void *item);
extern void iot_app_menu_item_end_cb_exit(void *item);

extern void iot_app_menu_item_stg_fun_cb_enter(void *item);
extern void iot_app_menu_item_stg_fun_cb_exit(void *item);
extern void iot_app_menu_item_stg_fun_dtec_cb_enter(void *item);
extern void iot_app_menu_item_stg_fun_dtec_cb_exit(void *item);
extern void iot_app_menu_item_stg_disp_cb_enter(void *item);
extern void iot_app_menu_item_stg_disp_cb_exit(void *item);
extern void iot_app_menu_item_stg_disp_rev_cb_enter(void *item);
extern void iot_app_menu_item_stg_disp_rev_cb_exit(void *item);
extern void iot_app_menu_item_stg_disp_acct_cb_enter(void *item);
extern void iot_app_menu_item_stg_disp_acct_cb_exit(void *item);
extern void iot_app_menu_item_stg_sys_cb_enter(void *item);
extern void iot_app_menu_item_stg_sys_cb_exit(void *item);

extern void iot_app_menu_item_end_end_cb_enter(void *item);
extern void iot_app_menu_item_end_end_cb_exit(void *item);

extern void iot_app_menu_item_sta_function_cb_enter(void *item);
extern void iot_app_menu_item_sta_function_cb_exit(void *item);
extern void iot_app_menu_item_sta_function_cb_click_key(void *item,
                                                         uint8_t keys);

#ifdef __cplusplus
}
#endif
#endif
