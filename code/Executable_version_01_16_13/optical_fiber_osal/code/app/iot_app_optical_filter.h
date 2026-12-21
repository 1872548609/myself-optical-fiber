/* 两个独立滤波分支及显示平滑。 */
#ifndef IOT_APP_OPTICAL_FILTER_H
#define IOT_APP_OPTICAL_FILTER_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

/* 一个完整采样帧由三个脉冲组成，每脉冲两点。 */
#define IOT_APP_OPTICAL_FRAME_SLOT_COUNT              3U

void optical_adc_filter_init(void);
void optical_adc_filter_reset(void);

/* 输入均为六个原始ADC直接平均后的12位码值。 */
uint16_t optical_adc_mega_filter_push(uint16_t frame_adc);
uint16_t optical_adc_other_mode_filter_push(uint16_t frame_adc);

/* MEGA应用4 ADC死区；其他模式已执行3 ADC死区；保留组合滤波。 */
uint32_t optical_adc_filter_finalize(uint32_t current_adc);

/* 仅供显示通道使用，与快速输出无关。 */
uint32_t optical_display_adc_smooth(uint32_t new_adc);

/* 硬件层提供：丢弃未完成的硬件采样帧。 */
void optical_adc_capture_reset(void);
#ifdef __cplusplus
}
#endif
#endif
