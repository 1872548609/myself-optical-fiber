#ifndef IOT_APP_DISPLAY_ANIMATION_H
#define IOT_APP_DISPLAY_ANIMATION_H

#include <stdint.h>

/* 周期动画接口：由显示事件模块调用。 */
void display_animation_boot_tick(void);
void display_animation_peak_tick(uint8_t *state, uint8_t *flash_count);
uint8_t display_animation_sta_tick(void);
void display_animation_sta_failed_tick(void);

/* STA业务入口：保留原接口。 */
void iot_app_display_sta_running_show(void);
void iot_app_display_sta_running_finish(void);
void iot_app_display_sta_failed_show(void);

#endif
