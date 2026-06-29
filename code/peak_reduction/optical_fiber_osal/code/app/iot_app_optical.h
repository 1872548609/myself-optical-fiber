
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
}iot_app_optical_adc_to_lux_t;

/*************************************************-*************************************************
*                                              MACRO
**************************************************-*****************^******************************/

/*************************************************-*************************************************
*                                             CONSTANTS
**************************************************-*****************^******************************/
#define IOT_APP_OPTICAL_EVENT_AUTO_ADJUST_EVT                       0x0002
#define IOT_APP_OPTICAL_EVENT_AUTO_ADJUST_TIMEOUT                   5
#define IOT_APP_OPTICAL_EVENT_AUTO_ADJUST_RELOAD()                  osal_start_reload_timer(iot_app_optical_task_id, IOT_APP_OPTICAL_EVENT_AUTO_ADJUST_EVT, IOT_APP_OPTICAL_EVENT_AUTO_ADJUST_TIMEOUT)
#define IOT_APP_OPTICAL_EVENT_AUTO_ADJUST_STOP()                    osal_stop_timerEx(iot_app_optical_task_id, IOT_APP_OPTICAL_EVENT_AUTO_ADJUST_EVT)

#define IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_EVT             0x0004   // 饱和消除相关事件
#define IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_TIMEOUT         10
#define IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_START()         osal_start_reload_timer(iot_app_optical_task_id, IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_EVT, IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_TIMEOUT)
#define IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_STOP()          osal_stop_timerEx(iot_app_optical_task_id, IOT_APP_OPTICAL_EVENT_PEAK_REDUCTION_ADJUST_EVT)

//#define IOT_APP_OPTICAL_EVENT_ANTI_INTERFERENCE_EVT                 0x0008
//#define IOT_APP_OPTICAL_EVENT_ANTI_INTERFERENCE_TIMEOUT             1000
//#define IOT_APP_OPTICAL_EVENT_ANTI_INTERFERENCE_PERIOD_START()      osal_start_reload_timer(iot_app_optical_task_id, IOT_APP_OPTICAL_EVENT_ANTI_INTERFERENCE_EVT, IOT_APP_OPTICAL_EVENT_ANTI_INTERFERENCE_TIMEOUT)
//#define IOT_APP_OPTICAL_EVENT_ANTI_INTERFERENCE_STOP()              osal_stop_timerEx(iot_app_optical_task_id, IOT_APP_OPTICAL_EVENT_ANTI_INTERFERENCE_EVT)

//#define IOT_APP_OPTICAL_EVENT_NON_SIGNAL_DELAY_EVT                  0x0010  // 非信号期延时，避免残光/闪烁
////#define IOT_APP_OPTICAL_EVENT_NON_SIGNAL_DELAY_TIMEOUT              2
//#define IOT_APP_OPTICAL_EVENT_NON_SIGNAL_DELAY_START(timeout)       osal_start_timerEx(iot_app_optical_task_id, IOT_APP_OPTICAL_EVENT_NON_SIGNAL_DELAY_EVT, timeout)
//#define IOT_APP_OPTICAL_EVENT_NON_SIGNAL_DELAY_STOP()               osal_stop_timerEx(iot_app_optical_task_id, IOT_APP_OPTICAL_EVENT_NON_SIGNAL_DELAY_EVT)

/*************************************************-*************************************************
*                                             FUNCTION
**************************************************-*****************^******************************/
extern void     iot_app_optical_init(uint8_t task_id);
extern void     iot_app_optical_poll(void);
extern uint16_t iot_app_optical_process_event(uint8_t task_id, uint16_t events);
extern void     iot_app_optical_set_att(uint8_t mode, int8_t value);
extern void     iot_app_optical_set_mode(uint8_t auto_next, uint8_t mode);
extern void     iot_app_optical_peak_reduction_enable(bool enable);

/*************************************************-*************************************************
*                                                END
**************************************************-*****************^******************************/
#ifdef __cplusplus
}
#endif
#endif

