
#ifndef _IOT_APP_COMMON_DATA_H
#define _IOT_APP_COMMON_DATA_H

#include "iot_app_flash.h"

#ifdef __cplusplus
extern "C"
{
#endif

/*************************************************-*************************************************
*                                             INCLUDES
**************************************************-*****************^******************************/

/*************************************************-*************************************************
*                                               MACRO
**************************************************-*****************^******************************/

/*************************************************-*************************************************
*                                             CONSTANTS
**************************************************-*****************^******************************/
#define IOT_APP_OPTICAL_MODE_MEGA                                   0
#define IOT_APP_OPTICAL_MODE_SUPER                                  1
#define IOT_APP_OPTICAL_MODE_FINE                                   2
#define IOT_APP_OPTICAL_MODE_HIGH_SPEED                             3
#define IOT_APP_OPTICAL_MODE_MAX                                    4
	
#define IOT_APP_POWERSELECT_FINEMODE								0x1			// FINE模式
#define IOT_APP_POWERSELECT_HSPMODE									0x2			// HSP模式
#define IOT_APP_POWERSELECT_MEGAMODE								0x4			// MEGA模式
#define IOT_APP_POWERSELECT_SUPRMODE								0x8			// SUPR模式
#define IOT_APP_POWERSELECT_DEFULTMODE	                            IOT_APP_POWERSELECT_FINEMODE // 默认功率模式		

#define IOT_APP_DATA_SYSTEM_STATE_BOOT_ANIMATION_START              0
#define IOT_APP_DATA_SYSTEM_STATE_NORMAL                            1
#define IOT_APP_DATA_SYSTEM_STATE_LOCK_KEY                          2
#define IOT_APP_DATA_SYSTEM_STATE_MENU                              3
#define IOT_APP_DATA_SYSTEM_STATE_SET_DEFAULT                       4
#define IOT_APP_DATA_SYSTEM_STATE_SET_OUTPUT_STATE                  5
#define IOT_APP_DATA_SYSTEM_STATE_SET_AUTO                          6
#define IOT_APP_DATA_SYSTEM_STATE_PEAK_REDUCTION                    7
#define IOT_APP_DATA_SYSTEM_STATE_DETECTION_MODE                    8
#define IOT_APP_DATA_SYSTEM_STATE_STA_FAILED                        9
#define IOT_APP_DATA_SYSTEM_STATE_ZERO_CALIBRATION                 11 /* 零点标定 */
#define IOT_APP_DATA_SYSTEM_STATE_STA_RUNNING                       10


#define IOT_APP_DATA_OPTICAL_LUX_THRESHOLD_MAX_VALUE                9999

/*************************************************-*************************************************
*                                           DEFAULT VALUE
**************************************************-*****************^******************************/
#define IOT_APP_DATA_DEFAULT_ATT                                    100 /* NV[00] 偏移0x00：手动显示ATT */
#define IOT_APP_DATA_DEFAULT_LUX_THRESHOLD                          200 /* NV[01] 偏移0x04：光强检测阈值 */
#define IOT_APP_DATA_DEFAULT_OUTPUT_MODE                            0 /* NV[02] 偏移0x08：输出模式（0入光，1遮光） */
#define IOT_APP_DATA_DEFAULT_OPTICAL_MODE                           IOT_APP_OPTICAL_MODE_HIGH_SPEED /* NV[03] 偏移0x0C：当前功率模式 */
#define IOT_APP_DATA_DEFAULT_STA                                    2000 /* NV[04] 偏移0x10：STA目标光强 */
#define IOT_APP_DATA_DEFAULT_AUTO_ADJUST_ATT                        100 /* NV[05] 偏移0x14：实际自动ATT（有符号） */
#define IOT_APP_DATA_DEFAULT_STG_DISPLAY_ACCT                       0 /* NV[06] 偏移0x18：检测计数功能开关 */
#define IOT_APP_DATA_DEFAULT_STG_DISPLAY_REV                        0 /* NV[07] 偏移0x1C：数码管反向显示开关 */
#define IOT_APP_DATA_DEFAULT_FUN_DTEC_FLAG                          0 /* NV[08] 偏移0x20：区域检测开关 */
#define IOT_APP_DATA_DEFAULT_DTEC_HIGH_VALUE                        500 /* NV[09] 偏移0x24：区域检测上限 */
#define IOT_APP_DATA_DEFAULT_DTEC_LOW_VALUE                         250 /* NV[10] 偏移0x28：区域检测下限 */
#define IOT_APP_DATA_DEFAULT_PEAK_REDUCTION_FINISH_FLAG             0 /* NV[11] 偏移0x2C：饱和消除完成标志 */
#define IOT_APP_DATA_DEFAULT_PEAK_REDUCTION_FLAG                    0 /* NV[12] 偏移0x30：饱和消除开关 */
#define IOT_APP_DATA_DEFAULT_PEAK_REDUCTION_LAST_ATT                100 /* NV[13] 偏移0x34：饱和消除前ATT（有符号） */
#define IOT_APP_DATA_DEFAULT_LOCK_KEY_FLAG                          0 /* NV[14] 偏移0x38：按键锁定标志 */
#define IOT_APP_DATA_DEFAULT_MEGA_LOCK_FLAG                         0 /* NV[15] 偏移0x3C：MEGA锁定标志 */
#define IOT_APP_DATA_DEFAULT_CURRENT_MODE_RECORD                    IOT_APP_OPTICAL_MODE_HIGH_SPEED /* NV[16] 偏移0x40：MEGA锁定前功率模式 */

/*************************************************-*************************************************
*                                             CONSTANTS
**************************************************-*****************^******************************/
#define HAL_KEY_EVENT_TIMEOUT                                       50

// 目标扇区（SECTOR_1，地址 0x0800f400 ~ 0x0800F7FF）
//#define TARGET_SECTOR_ADDR  0x0800f400
//#define TARGET_SECTOR_NUM   ((TARGET_SECTOR_ADDR - STM32_FLASH_BASE) / STM32_SECTOR_SIZE)	

/*************************************************-*************************************************
*                                          GLOBAL VARIABLES
**************************************************-*****************^******************************/
extern uint8_t  iot_app_data_optical_current_mode;                           /* 当前功率模式（NV[3]） */
extern int8_t   iot_app_data_optical_current_att;                            /* 手动显示ATT，0~100（NV[0]） */
extern int8_t   iot_app_data_optical_current_att_backup;                     /* ATT变化检测备份；不在本NV数组保存 */
extern int8_t   iot_app_data_optical_auto_adjust_att;                        /* 实际自动调节ATT，-40~100（NV[5]） */
extern uint16_t iot_app_data_optical_current_adc_value;                      /* 滤波后的接收端ADC值；不在本NV数组保存 */
extern uint16_t iot_app_data_optical_delta_adc_value;                        /* 扣除噪声后的ADC差值；不在本NV数组保存 */
extern uint32_t iot_app_data_optical_delta_voltage_mv;                       /* ADC差值换算电压（mV）；不在本NV数组保存 */
extern uint32_t iot_app_data_optical_current_lux;                            /* 当前显示光强（映射值）；不在本NV数组保存 */
extern uint16_t iot_app_data_vdd_adc_value;                                  /* VDD参考ADC值；不在本NV数组保存 */
extern uint16_t iot_app_data_optical_lux_threshold_value;                    /* 光强检测阈值（NV[1]） */
extern uint8_t  iot_app_data_display_lux_value_flag ;                        /* 实时光强显示刷新使能；不在本NV数组保存 */
extern uint8_t  iot_app_data_display_threshold_value_flag;                   /* 阈值显示刷新使能；不在本NV数组保存 */
extern uint8_t  iot_app_data_output_mode ;                                   /* 输出模式：0入光，1遮光（NV[2]） */
extern uint32_t iot_app_data_optical_current_sta;                            /* STA目标光强（NV[4]） */
extern uint8_t  iot_app_data_system_state;                                   /* 系统状态，见SYSTEM_STATE宏；不在本NV数组保存 */
extern uint8_t  iot_app_data_stg_disp_rev_flag;                              /* 数码管反向显示开关（NV[7]） */
extern uint8_t  iot_app_data_stg_disp_acct_flag;                             /* 计数功能开关（NV[6]） */
extern uint8_t  iot_app_data_stg_fun_dtec_flag;                              /* 区域检测功能开关（NV[8]） */
extern uint16_t iot_app_data_area_detection_high_value;                      /* 区域检测上限（NV[9]） */
extern uint16_t iot_app_data_area_detection_low_value;                       /* 区域检测下限（NV[10]） */
extern uint8_t  iot_app_data_peak_reduction_flag;                            /* 饱和消除开关（NV[12]） */
extern int8_t   iot_app_data_peak_reduction_last_att;                        /* 饱和消除前ATT（NV[13]） */
extern uint8_t  iot_app_data_peak_reduction_finish_flag;                     /* 饱和消除完成标志（NV[11]） */
extern uint8_t iot_app_data_animation;                                       /* 启动动画完成标志，完成后允许输出；不在本NV数组保存 */
extern uint8_t iot_app_data_lock_key_flag;                                   /* 按键锁定标志（NV[14]） */
extern uint8_t iot_app_data_optical_mega_lock_flag;                          /* MEGA锁定标志（NV[15]） */
extern uint8_t iot_app_data_optical_current_mode_record;                     /* MEGA锁定前功率模式记录（NV[16]） */
extern uint16_t iot_app_data_optical_stg_disp_acct_count;                    /* 检测计数值（NV[17]） */
/*************************************************-*************************************************
*                                             FUNCTION
**************************************************-*****************^******************************/
extern void iot_app_data_to_display_string(uint32 data, char *str);

/*************************************************-*************************************************
*                                                END
**************************************************-*****************^******************************/
#ifdef __cplusplus
}
#endif
#endif

