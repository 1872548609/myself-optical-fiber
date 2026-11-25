#ifndef IOT_APP_DISPLAY_INTERNAL_H
#define IOT_APP_DISPLAY_INTERNAL_H

#include <stdint.h>

/* display.c 持有的共享状态；入口修改，显示事件读取。 */
extern uint8_t iot_app_display_reset_return_count;                             /* 恢复出厂提示返回计数 */
extern uint8_t iot_app_display_set_default_flag;                               /* 恢复出厂确认选择 */
extern uint8_t iot_app_display_set_threshold_mode;                             /* 阈值设置方式 */
extern uint8_t iot_app_display_set_threshold_start_flag;                       /* 阈值采集启动标志 */
extern uint8_t iot_app_display_hold_key_set_value_stage_index;                 /* 菜单与显示事件共享状态。 */
extern uint8_t iot_app_display_key_count;             /* ATT按键累计计数 */
extern uint8_t iot_app_display_menu_current_count;    /* 同级菜单页索引 */
extern uint8_t iot_app_display_att_value_show_tick;   /* ATT数值显示剩余500ms周期 */

/* 长按调节速度阶段 */
extern uint8_t iot_app_display_out_mode_flash_state;                           /* 输出模式闪烁状态 */
extern uint8_t iot_app_display_auto_set_threshold_display_value_flag;          /* 自动阈值采集显示标志 */
extern uint16_t iot_app_display_auto_set_threshold_max_value;                  /* 自动阈值采集最大光强 */
extern uint16_t iot_app_display_auto_set_threshold_min_value;                  /* 自动阈值采集最小光强 */
extern uint32_t iot_app_display_manual_set_threshold_buf[2];                   /* 两点设置采样缓存 */
extern uint8_t iot_app_display_manual_set_threshold_buf_index;                 /* 两点设置采样索引 */
extern uint8_t iot_app_display_manual_set_threshold_value_nearly_flag;         /* 两点光强接近提示标志 */
extern uint8_t iot_app_display_manual_set_threshold_flash_count;               /* 两点设置提示闪烁计数 */
extern uint8_t iot_app_display_stg_disp_flag;                                  /* 计数菜单缓存 */
extern uint8_t iot_app_display_stg_fun_dtec_flag;                              /* 区域检测菜单缓存 */
extern uint8_t iot_app_display_event_function_state;                           /* 功能事件子状态 */
extern uint8_t iot_app_display_event_set_value;                                /* 数值设置事件子状态 */
extern uint16_t iot_app_display_area_detection_high_value;                     /* 区域上限编辑值 */
extern uint16_t iot_app_display_area_detection_low_value;                      /* 区域下限编辑值 */
extern uint8_t iot_app_display_area_detection_value_target;                    /* 当前编辑上下限选择 */
extern uint16_t iot_app_display_area_detection_value;                          /* 当前编辑限值 */
extern uint8_t iot_app_display_area_detection_state;                           /* 区域检测界面切换状态 */

/* 菜单与显示事件共享状态。 */
extern uint8_t iot_app_display_key_count;             /* ATT按键累计计数 */
extern uint8_t iot_app_display_menu_current_count;    /* 同级菜单页索引 */
extern uint8_t iot_app_display_att_value_show_tick;   /* ATT数值显示剩余500ms周期 */

/* 长按调节速度及数码管闪烁公共操作。 */
void iot_app_display_hold_key_set_value_calculate_stage(uint8_t keys, uint16_t *hold_count, uint32_t poll_time);
void iot_app_display_nixietube_flash_stop(void);

#endif
