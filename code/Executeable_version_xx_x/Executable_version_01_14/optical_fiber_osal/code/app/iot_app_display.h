
#ifndef _IOT_APP_DISPLAY_H
#define _IOT_APP_DISPLAY_H

#ifdef __cplusplus
extern "C"
{
#endif

/*************************************************-*************************************************
*                                             INCLUDES
**************************************************-*****************^******************************/

/*************************************************-*************************************************
*                                             DEFINES
**************************************************-*****************^******************************/
#define IOT_APP_DISPLAY_APP_KEY_MASK                                   (HAL_KEY_SET|HAL_KEY_MODE|HAL_KEY_PRESET|HAL_KEY_SW6|HAL_KEY_RIGHT_SUB|HAL_KEY_LEFT_ADD)

#define IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_NORMAL                     0       // 主界面显示
#define IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_MANUAL_SET_THRESHOLD       1       // 手动设置阈值显示
#define IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_AUTO_SET_THRESHOLD         2       // 自动设置阈值显示
#define IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_OUTMODE                    3       // 输出模式选择显示
#define IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_SET_DEFAULT                4       // 恢复出厂设置显示
#define IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_SET_ATT                    5       // ATT设置显示
#define IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_INTOEND_END                6       // 退出菜单显示
#define IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_LOCK_KEY                   7       // 按键锁定显示
#define IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_PEAK_REDUCTION             8       // 饱和消除显示
#define IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_AREA_DETECTION             9       // 区域检测限值显示

#define IOT_APP_DISPLAY_EVENT_SET_VALUE_NORMAL                          0
#define IOT_APP_DISPLAY_EVENT_SET_VALUE_SET_STA                         1       // STA设置
#define IOT_APP_DISPLAY_EVENT_SET_VALUE_SET_THRESHOLD                   2       // 阈值设置
#define IOT_APP_DISPLAY_EVENT_SET_VALUE_SET_AREA_LIMIT_VALUE            3       // 区域检测限值设置

 /* 500ms一次，共4次，显示约2秒。 */
#define IOT_APP_DISPLAY_STA_FAILED_SHOW_TICK  4U
#define IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_STA_FAILED               10

/*************************************************-*************************************************
*                                             CONSTANTS
**************************************************-*****************^******************************/
#define IOT_APP_DISPLAY_EVENT_TEST_EVT                              0x0001 // 定义测试事件
#define IOT_APP_DISPLAY_EVENT_TEST_TIMEOUT                          1000   // 定时器间隔(1秒)
        
#define IOT_APP_DISPLAY_EVENT_DISPLAY_BOOT_ANIMATION_EVT            0x0002 // 显示开机动画
#define IOT_APP_DISPLAY_EVENT_DISPLAY_BOOT_ANIMATION_TIMEOUT        250    // 定时器间隔(250ms)
#define IOT_APP_DISPLAY_EVENT_DISPLAY_BOOT_ANIMATION_START()        osal_start_reload_timer(iot_app_display_task_id, IOT_APP_DISPLAY_EVENT_DISPLAY_BOOT_ANIMATION_EVT, IOT_APP_DISPLAY_EVENT_DISPLAY_BOOT_ANIMATION_TIMEOUT)
#define IOT_APP_DISPLAY_EVENT_DISPLAY_BOOT_ANIMATION_STOP()         osal_stop_timerEx(iot_app_display_task_id, IOT_APP_DISPLAY_EVENT_DISPLAY_BOOT_ANIMATION_EVT)

#define IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_EVT                   0x0004 // 数码管闪烁
#define IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_TIMEOUT               500
#define IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_PERIOD_START()        osal_start_reload_timer(iot_app_display_task_id, IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_EVT, IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_TIMEOUT)
#define IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_STOP()                osal_stop_timerEx(iot_app_display_task_id, IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_EVT)

#define IOT_APP_DISPLAY_EVENT_INTOEND_END_EVT                       0x0008 // 退出菜单关闭事件
#define IOT_APP_DISPLAY_EVENT_INTOEND_END_TIMEOUT                   500
#define IOT_APP_DISPLAY_EVENT_INTOEND_END_PERIOD_START()            osal_start_reload_timer(iot_app_display_task_id, IOT_APP_DISPLAY_EVENT_INTOEND_END_EVT, IOT_APP_DISPLAY_EVENT_INTOEND_END_TIMEOUT)
#define IOT_APP_DISPLAY_EVENT_INTOEND_END_STOP()                    osal_stop_timerEx(iot_app_display_task_id, IOT_APP_DISPLAY_EVENT_INTOEND_END_EVT)

#define IOT_APP_DISPLAY_EVENT_SET_VALUE_EVT                         0x0010
#define IOT_APP_DISPLAY_EVENT_SET_VALUE_TIMEOUT                     1     
#define IOT_APP_DISPLAY_EVENT_SET_VALUE_PERIOD_START()              osal_start_reload_timer(iot_app_display_task_id, IOT_APP_DISPLAY_EVENT_SET_VALUE_EVT, IOT_APP_DISPLAY_EVENT_SET_VALUE_TIMEOUT)
#define IOT_APP_DISPLAY_EVENT_SET_VALUE_STOP()                      osal_stop_timerEx(iot_app_display_task_id, IOT_APP_DISPLAY_EVENT_SET_VALUE_EVT)
#define IOT_APP_DISPLAY_EVENT_SET_VALUE_IS_ACTIVE()                 osal_get_timeoutEx(iot_app_display_task_id, IOT_APP_DISPLAY_EVENT_SET_VALUE_EVT)

#define IOT_APP_DISPLAY_EVENT_FLASH_ADC_VALUE_EVT                   0x0020
#define IOT_APP_DISPLAY_EVENT_FLASH_ADC_VALUE_TIMEOUT               100
#define IOT_APP_DISPLAY_EVENT_FLASH_ADC_VALUE_PERIOD_START()        osal_start_reload_timer(iot_app_display_task_id, IOT_APP_DISPLAY_EVENT_FLASH_ADC_VALUE_EVT, IOT_APP_DISPLAY_EVENT_FLASH_ADC_VALUE_TIMEOUT)
#define IOT_APP_DISPLAY_EVENT_FLASH_ADC_VALUE_STOP()                osal_stop_timerEx(iot_app_display_task_id, IOT_APP_DISPLAY_EVENT_FLASH_ADC_VALUE_EVT)

#define IOT_APP_DISPLAY_EVENT_FLASH_THRESHOLD_VALUE_EVT             0x0040
#define IOT_APP_DISPLAY_EVENT_FLASH_THRESHOLD_VALUE_TIMEOUT         10
#define IOT_APP_DISPLAY_EVENT_FLASH_THRESHOLD_VALUE_PERIOD_START()  osal_start_reload_timer(iot_app_display_task_id, IOT_APP_DISPLAY_EVENT_FLASH_THRESHOLD_VALUE_EVT, IOT_APP_DISPLAY_EVENT_FLASH_THRESHOLD_VALUE_TIMEOUT)
#define IOT_APP_DISPLAY_EVENT_FLASH_THRESHOLD_VALUE_STOP()          osal_stop_timerEx(iot_app_display_task_id, IOT_APP_DISPLAY_EVENT_FLASH_THRESHOLD_VALUE_EVT)

#define IOT_APP_DISPLAY_EVENT_FUNCTION_EVT                          0x0080  // 整合了部分功能闪烁显示设置
#define IOT_APP_DISPLAY_EVENT_FUNCTION_TIMEOUT                      500
#define IOT_APP_DISPLAY_EVENT_FUNCTION_PERIOD_START()               osal_start_reload_timer(iot_app_display_task_id,IOT_APP_DISPLAY_EVENT_FUNCTION_EVT,IOT_APP_DISPLAY_EVENT_FUNCTION_TIMEOUT)
#define IOT_APP_DISPLAY_EVENT_FUNCTION_STOP()                       osal_stop_timerEx(iot_app_display_task_id,IOT_APP_DISPLAY_EVENT_FUNCTION_EVT)
#define IOT_APP_DISPLAY_EVENT_FUNCTION_IS_ACTIVE()                  osal_get_timeoutEx(iot_app_display_task_id,IOT_APP_DISPLAY_EVENT_FUNCTION_EVT)

#define IOT_APP_DISPLAY_EVENT_ACCT_FUNCTION_EVT                     0x0100  // 计数功能设置
#define IOT_APP_DISPLAY_EVENT_ACCT_FUNCTION_TIMEOUT                 500
#define IOT_APP_DISPLAY_EVENT_ACCT_FUNCTION_PERIOD_START()          osal_start_reload_timer(iot_app_display_task_id,IOT_APP_DISPLAY_EVENT_ACCT_FUNCTION_EVT,IOT_APP_DISPLAY_EVENT_ACCT_FUNCTION_TIMEOUT)
#define IOT_APP_DISPLAY_EVENT_ACCT_FUNCTION_STOP()                  osal_stop_timerEx(iot_app_display_task_id,IOT_APP_DISPLAY_EVENT_ACCT_FUNCTION_EVT)
#define IOT_APP_DISPLAY_EVENT_ACCT_FUNCTION_IS_ACTIVE()             osal_get_timeoutEx(iot_app_display_task_id, IOT_APP_DISPLAY_EVENT_ACCT_FUNCTION_EVT)


#define IOT_APP_DISPLAY_EVENT_FlASH_EVT                             0x0200  // flash
#define IOT_APP_DISPLAY_EVENT_FLASH_TIMEOUT                         500
#define IOT_APP_DISPLAY_EVENT_FLASH_PERIOD_START()                  osal_start_reload_timer(iot_app_display_task_id,IOT_APP_DISPLAY_EVENT_FlASH_EVT,IOT_APP_DISPLAY_EVENT_FLASH_TIMEOUT)
#define IOT_APP_DISPLAY_EVENT_FLASH_STOP()                          osal_stop_timerEx(iot_app_display_task_id,IOT_APP_DISPLAY_EVENT_FlASH_EVT)
#define IOT_APP_DISPLAY_EVENT_FLASH_IS_ACTIVE()                     osal_get_timeoutEx(iot_app_display_task_id, IOT_APP_DISPLAY_EVENT_FlASH_EVT)

#define IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_STA_FAILED  10
#define IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_STA_RUNNING 11


/*************************************************-*************************************************
*                                             GLOBEL VARIBLE
**************************************************-*****************^******************************/
extern uint8_t iot_app_display_task_id;
extern uint8_t iot_app_display_stg_fun_dtec_flag;
extern uint16_t iot_app_display_area_detection_high_value;
extern uint16_t iot_app_display_area_detection_low_value;
extern uint8_t iot_app_display_area_detection_state;

extern uint8_t iot_app_display_event_function_state;

/*************************************************-*************************************************
*                                             FUNCTION
**************************************************-*****************^******************************/
extern void   iot_app_display_init(uint8 task_id);
extern uint16 iot_app_display_process_event(uint8 task_id, uint16 events);
extern void   iot_app_display_poll(void);

extern void iot_app_menu_item_normal_cb_enter(void *item);
extern void iot_app_menu_item_normal_cb_exit(void *item);
extern void iot_app_menu_item_normal_cb_click_key(void *item, uint8 keys);
extern void iot_app_menu_item_normal_cb_hold_key(void *item, uint8 keys, uint16 *hold_count, uint32 poll_time);

extern void iot_app_menu_item_level_1_cb_click_key(void *item, uint8 keys);
extern void iot_app_menu_item_level_2_cb_click_key(void *item, uint8 keys);
extern void iot_app_menu_item_level_3_cb_click_key(void *item, uint8 keys);
extern void iot_app_menu_item_level_4_cb_click_key(void *item, uint8 keys);

extern void iot_app_menu_item_root_cb_hold_key(void *item, uint8 keys, uint16 *hold_count, uint32 poll_time);
extern void iot_app_menu_item_setting_power_child_cb_click_key(void *item, uint8 keys);

extern void iot_app_menu_item_set_att_cb_enter(void *item);
extern void iot_app_menu_item_set_att_cb_exit(void *item);
extern void iot_app_menu_item_set_att_cb_click_key(void *item, uint8 keys);
extern void iot_app_menu_item_set_att_cb_hold_key(void *item, uint8 keys, uint16 *hold_count, uint32 poll_time);
extern void iot_app_menu_item_set_att_cb_release_key(void *item, uint8_t keys);

extern void iot_app_menu_item_set_sta_cb_enter(void *item);
extern void iot_app_menu_item_set_sta_cb_exit(void *item);
extern void iot_app_menu_item_set_sta_cb_click_key(void *item, uint8 keys);
extern void iot_app_menu_item_set_sta_cb_hold_key(void *item, uint8 keys, uint16 *hold_count, uint32 poll_time);
extern void iot_app_menu_item_set_sta_cb_release_key(void *item, uint8 keys);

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
                                                         uint8 keys);
extern void iot_app_display_sta_failed_show(void);

extern void iot_app_display_sta_running_show(void);
extern void iot_app_display_sta_running_finish(void);
extern void iot_app_display_sta_failed_show(void);
/*************************************************-*************************************************
*                                                END
**************************************************-*****************^******************************/
#ifdef __cplusplus
}
#endif
#endif

