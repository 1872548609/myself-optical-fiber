/* ADC帧滤波、一级死区及显示平滑。 */

#ifndef IOT_APP_OPTICAL_FILTER_H
#define IOT_APP_OPTICAL_FILTER_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* 每个硬件采样帧的有效点数。 */
#define IOT_APP_OPTICAL_FRAME_SLOT_COUNT              3U
/* 初始化组合滤波与一级死区，保持原上电顺序。 */

/* 初始化滤波状态。 */
void optical_adc_filter_init(void);
/* 清除原版指定的滤波历史，并同步复位采样帧。 */

/* 复位指定滤波历史及采样帧。 */
void optical_adc_filter_reset(void);
/* MEGA：输入完整三点帧。 */

/* MEGA三点帧滤波。 */
uint16_t optical_adc_frame_filter_push(const uint16_t *slot_adc);
/* 其他模式：输入当前三点平均值。 */

/* 其他模式一级滤波入口。 */
uint16_t optical_adc_other_mode_filter_push(uint16_t current_data);
/* 一级死区及可选组合滤波。 */

/* 应用一级死区及可选组合滤波。 */
uint32_t optical_adc_filter_finalize(uint32_t current_adc);
/* 仅显示通道使用的ADC平滑。 */

/* 显示通道ADC死区及跟随。 */
uint32_t optical_display_adc_smooth(uint32_t new_adc);

/* 其他模式滑动平均。 */
uint32_t adc_filter(uint32_t new_sample);
/* 硬件层提供：丢弃未完成采样帧。 */

/* 丢弃未完成的硬件采样帧。 */
void optical_adc_capture_reset(void);
#ifdef __cplusplus
}
#endif
#endif
