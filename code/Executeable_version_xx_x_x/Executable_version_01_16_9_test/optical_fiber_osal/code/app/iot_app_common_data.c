/**************************************************************************************************
Filename:       iot_app_common_data.c
Revised:        $Date: 2019-8-20 15:35
Revision:       $Revision: V1.0.0

Description:

Copyright 2021 uwaycon. All rights reserved.

**************************************************-*****************^******************************/
#include "main.h"

#ifdef __cplusplus
extern "C"
{
#endif

#ifdef _IOT_APP_COMMON_DATA_H

/* 公共运行数据；NV[n] 表示掉电保存数组索引。 */

/* ---------------- 实时采样及光强 ---------------- */
uint16_t  iot_app_data_optical_current_adc_value              = 0; /* 滤波后的接收端ADC值 */
uint32_t  iot_app_data_optical_current_lux                    = 0; /* 当前显示光强（映射值） */
uint16_t  iot_app_data_optical_lux_threshold_value            = 200; /* 光强检测阈值（NV[1]，偏移0x04） */
uint16_t  iot_app_data_optical_delta_adc_value                = 0; /* 扣除噪声后的ADC差值 */
uint32_t  iot_app_data_optical_delta_voltage_mv               = 0; /* ADC差值换算电压（mV） */
uint16_t  iot_app_data_vdd_adc_value                          = 4095; /* VDD参考ADC值 */

/* ---------------- 输出模式 ---------------- */
uint8_t   iot_app_data_output_mode                            = 0; /* 输出模式：0入光，1遮光（NV[2]，偏移0x08） */

/* ---------------- ATT控制 ---------------- */
int8_t    iot_app_data_optical_current_att                    = 100; /* 手动显示ATT，0~100（NV[0]，偏移0x00） */
int8_t    iot_app_data_optical_auto_adjust_att                = 100; /* 实际自动调节ATT，-40~100（NV[5]，偏移0x14） */
int8_t    iot_app_data_optical_current_att_backup             = 100; /* ATT变化检测备份 */

/* ---------------- 功率模式及STA ---------------- */
uint8_t   iot_app_data_optical_current_mode                   = IOT_APP_OPTICAL_MODE_HIGH_SPEED; /* 当前功率模式（NV[3]，偏移0x0C） */
uint32_t  iot_app_data_optical_current_sta                    = 0; /* STA目标光强（NV[4]，偏移0x10） */

/* ---------------- 显示设置及区域检测 ---------------- */
uint8_t   iot_app_data_stg_disp_acct_flag                     = 0; /* 计数功能开关（NV[6]，偏移0x18） */
uint8_t   iot_app_data_stg_disp_rev_flag                      = 0; /* 数码管反向显示开关（NV[7]，偏移0x1C） */
uint8_t   iot_app_data_stg_fun_dtec_flag                      = 0; /* 区域检测功能开关（NV[8]，偏移0x20） */
uint16_t  iot_app_data_area_detection_high_value              = 500; /* 区域检测上限（NV[9]，偏移0x24） */
uint16_t  iot_app_data_area_detection_low_value               = 250; /* 区域检测下限（NV[10]，偏移0x28） */

/* ---------------- 饱和消除 ---------------- */
uint8_t   iot_app_data_peak_reduction_flag                    = IOT_APP_DATA_DEFAULT_PEAK_REDUCTION_FLAG; /* 饱和消除开关（NV[12]，偏移0x30） */
int8_t    iot_app_data_peak_reduction_last_att                = 100; /* 饱和消除前ATT（NV[13]，偏移0x34） */
uint8_t   iot_app_data_peak_reduction_finish_flag             = 0; /* 饱和消除完成标志（NV[11]，偏移0x2C） */

/* ---------------- 按键、显示及系统状态 ---------------- */
uint8_t   iot_app_data_lock_key_flag                          = IOT_APP_DATA_DEFAULT_LOCK_KEY_FLAG; /* 按键锁定标志（NV[14]，偏移0x38） */
uint8_t   iot_app_data_display_lux_value_flag                 = 0; /* 实时光强显示刷新使能 */
uint8_t   iot_app_data_display_threshold_value_flag           = 0; /* 阈值显示刷新使能 */
uint8_t   iot_app_data_system_state                           = IOT_APP_DATA_SYSTEM_STATE_NORMAL; /* 系统状态，见SYSTEM_STATE宏 */

/* ---------------- 运行状态及计数 ---------------- */
uint8_t   iot_app_data_animation                              = 0; /* 启动动画完成标志，完成后允许输出 */
uint8_t   iot_app_data_optical_mega_lock_flag                 = 0; /* MEGA锁定标志（NV[15]，偏移0x3C） */
uint8_t   iot_app_data_optical_current_mode_record            = 0; /* MEGA锁定前功率模式记录（NV[16]，偏移0x40） */
uint16_t  iot_app_data_optical_stg_disp_acct_count            = 0; /* 检测计数值（NV[17]，偏移0x44） */

/* 将0~9999格式化为四位右对齐显示字符串。 */
void iot_app_data_to_display_string(uint32 data, char *str)
{
    if (data >= 1000 && data < 10000)
    {
        sprintf(str, "%d", data);
    }
    else if (data >= 100 && data < 1000)
    {
        sprintf(str, " %d", data);
    }
    else if (data >= 10 && data < 100)
    {
        sprintf(str, "  %d", data);
    }
    else if (data < 10)
    {
        sprintf(str, "   %d", data);
    }
}

#ifdef __cplusplus
}
#endif
#endif

