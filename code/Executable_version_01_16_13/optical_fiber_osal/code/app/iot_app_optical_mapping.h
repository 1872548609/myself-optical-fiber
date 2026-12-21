/* 各功率模式的ADC范围、分段映射及光强限幅。 */

#ifndef IOT_APP_OPTICAL_MAPPING_H
#define IOT_APP_OPTICAL_MAPPING_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct _iot_app_optical_adc_to_lux
{
    uint16_t adc_min; /* ADC下限 */
    uint16_t adc_max; /* ADC上限 */
    uint16_t lux_min; /* 光强下限 */
    uint16_t lux_max; /* 光强上限 */
    uint16_t noise_value; /* 上游固定噪声扣除值 */
} iot_app_optical_adc_to_lux_t;

/* 模式参数表及映射接口；调用前确保当前模式索引有效。 */
extern iot_app_optical_adc_to_lux_t iot_app_optical_adc_to_lux_table[];

/* 获取指定模式光强上限。 */
uint16_t iot_app_optical_get_mode_lux_max(uint8_t mode);

/* 按当前模式进行分段线性映射。 */
uint32_t Optical_ADC_To_Lux(uint32_t adc);

/* 检查ADC范围并转换原始光强。 */
uint16_t optical_delta_adc_to_lux_raw(uint32_t delta_adc);
/* MEGA实验专用：输入为原始差值ADC的6倍；仅新MEGA分支调用。 */
uint16_t optical_mega_delta_to_lux_x6(uint32_t delta_x6);

/* 应用光强偏移及限幅。 */
uint16_t optical_lux_limit_and_offset(uint16_t lux);
#ifdef __cplusplus
}
#endif
#endif
