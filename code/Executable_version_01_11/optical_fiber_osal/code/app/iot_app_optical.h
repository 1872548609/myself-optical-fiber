#ifndef _IOT_APP_OPTICAL_H
#define _IOT_APP_OPTICAL_H

#ifdef __cplusplus
extern "C"
{
#endif

/*************************************************-*************************************************
*                                             INCLUDES
**************************************************-*****************^******************************/

/*************************************************-*************************************************
*                                              DEFINES
**************************************************-*****************^******************************/
typedef struct _iot_app_optical_adc_to_lux
{
    uint16_t adc_min;
    uint16_t adc_max;
    uint16_t lux_min;
    uint16_t lux_max;
    uint16_t noise_value;
} iot_app_optical_adc_to_lux_t;

/*************************************************-*************************************************
*                                              MACRO
**************************************************-*****************^******************************/

/*************************************************-*************************************************
*                                             CONSTANTS
**************************************************-*****************^******************************/
#define IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_EVT             0x0004
#define IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_TIMEOUT         10
#define IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_START()         osal_start_reload_timer(iot_app_optical_task_id, IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_EVT, IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_TIMEOUT)
#define IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_STOP()          osal_stop_timerEx(iot_app_optical_task_id, IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_EVT)

/*************************************************-*************************************************
*                                             FUNCTION
**************************************************-*****************^******************************/
extern void     iot_app_optical_init(uint8_t task_id);
extern void     iot_app_optical_poll(void);
extern uint16_t iot_app_optical_process_event(uint8_t task_id, uint16_t events);
extern void     iot_app_optical_set_att(uint8_t mode, int8_t value);
extern void     iot_app_optical_set_mode(uint8_t auto_next, uint8_t mode);
extern void     iot_app_optical_peak_reduction_enable(bool enable);
extern void     iot_app_optical_sta_target_set_enable(bool enable);

/* STA动画超时接口：动画结束仍在运行时调用。 */
extern bool     iot_app_optical_sta_is_running(void);
extern void     iot_app_optical_sta_timeout(void);
extern bool     iot_app_optical_sta_animation_finish_validate(void);

/*
 * STA 功能总开关：
 * 关闭时 PRESET 无效、STA 映射/锚定停用，并恢复开启前 ATT；
 * 四个模式已经保存的 STA 标定记录不会被删除。
 */
extern void     iot_app_optical_sta_function_enable(bool enable);
extern bool     iot_app_optical_sta_function_is_enabled(void);

/*
 * 当前模式的 STA 单点映射失效。
 * 手动修改 ATT 或修改 STA 设定值前调用。
 */
extern void iot_app_optical_sta_clear_current_mode(void);

extern uint16_t iot_app_optical_peak_gain_get(void);
extern void iot_app_optical_peak_gain_restore(uint16_t gain_percent_x100);
extern void iot_app_optical_peak_factory_reset(void);

/*
 * 饱和消除进入前历史值的掉电保存接口。
 * data[19] 使用一个 uint32_t 打包历史 ATT、历史 STA 映射比例和有效标记。
 */
extern uint32_t iot_app_optical_peak_history_nv_get(void);
extern void iot_app_optical_peak_history_nv_restore(uint32_t packed_history);

/* 常开/常闭模式切换后立即刷新物理输出。 */
extern void iot_app_optical_output_mode_apply_now(void);

#ifdef __cplusplus
}
#endif
#endif
