#ifndef IOT_APP_DISPLAY_EVENT_H
#define IOT_APP_DISPLAY_EVENT_H

#include <stdint.h>

/* 轮询统计瞬时光强；由display_poll调用。 */
void display_event_lux_poll(void);

/* OSAL事件入口，保留原公共接口。 */
uint16_t iot_app_display_process_event(uint8_t task_id, uint16_t events);

#endif
