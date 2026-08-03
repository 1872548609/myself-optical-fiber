
#ifndef _IOT_APP_COMMON_DATA_H
#define _IOT_APP_COMMON_DATA_H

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
#define IOT_APP_DATA_SYSTEM_STATE_STA_RUNNING                       10


#define IOT_APP_DATA_OPTICAL_LUX_THRESHOLD_MAX_VALUE                9999

#define IOT_APP_DATA_NV_ID                                          0x0001
#define IOT_APP_DATA_NV_LEN                                         (20 * 4)

/*************************************************-*************************************************
*                                           DEFAULT VALUE
**************************************************-*****************^******************************/
#define IOT_APP_DATA_DEFAULT_ATT                                    100
#define IOT_APP_DATA_DEFAULT_LUX_THRESHOLD                          200
#define IOT_APP_DATA_DEFAULT_OUTPUT_MODE                            0
#define IOT_APP_DATA_DEFAULT_OPTICAL_MODE                           IOT_APP_OPTICAL_MODE_HIGH_SPEED
#define IOT_APP_DATA_DEFAULT_STA                                    2000
#define IOT_APP_DATA_DEFAULT_AUTO_ADJUST_ATT                        100
#define IOT_APP_DATA_DEFAULT_STG_DISPLAY_ACCT                       0
#define IOT_APP_DATA_DEFAULT_STG_DISPLAY_REV                        0
#define IOT_APP_DATA_DEFAULT_FUN_DTEC_FLAG                          0
#define IOT_APP_DATA_DEFAULT_DTEC_HIGH_VALUE                        500
#define IOT_APP_DATA_DEFAULT_DTEC_LOW_VALUE                         250
#define IOT_APP_DATA_DEFAULT_PEAK_REDUCTION_FINISH_FLAG             0
#define IOT_APP_DATA_DEFAULT_PEAK_REDUCTION_FLAG                    0
#define IOT_APP_DATA_DEFAULT_PEAK_REDUCTION_LAST_ATT                100
#define IOT_APP_DATA_DEFAULT_LOCK_KEY_FLAG                          0
#define IOT_APP_DATA_DEFAULT_MEGA_LOCK_FLAG                         0
#define IOT_APP_DATA_DEFAULT_CURRENT_MODE_RECORD                    IOT_APP_OPTICAL_MODE_HIGH_SPEED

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
extern uint8_t  iot_app_data_optical_current_mode;
extern int8_t   iot_app_data_optical_current_att;
extern int8_t   iot_app_data_optical_current_att_backup;
extern int8_t   iot_app_data_optical_auto_adjust_att;
extern uint16_t iot_app_data_optical_current_adc_value;
extern uint16_t iot_app_data_optical_delta_adc_value;
extern uint32_t iot_app_data_optical_delta_voltage_mv;
extern uint32_t iot_app_data_optical_current_lux;
extern uint16_t iot_app_data_vdd_adc_value;
extern uint16_t iot_app_data_optical_lux_threshold_value;	// adc阈值
extern uint8_t  iot_app_data_display_lux_value_flag ;// 是否显示阈值
extern uint8_t  iot_app_data_display_threshold_value_flag;// 是否刷新阈值显示
extern uint8_t  iot_app_data_output_mode ; // 输出模式切换，0 入光 1遮光
extern uint32_t iot_app_data_optical_current_sta;// 0~ 9999
extern uint8_t  iot_app_data_system_state;
extern uint8_t  iot_app_data_stg_disp_rev_flag;                     // 反相显示标志
extern uint8_t  iot_app_data_stg_disp_acct_flag;                    // 计数功能标志
extern uint8_t  iot_app_data_stg_fun_dtec_flag;                     // 区域检测标志
extern uint16_t iot_app_data_area_detection_high_value;             // 区域检测上限值
extern uint16_t iot_app_data_area_detection_low_value;              // 区域检测下限值
extern uint8_t  iot_app_data_peak_reduction_flag;                   // 饱和消除标志
extern int8_t   iot_app_data_peak_reduction_last_att;               // 进入饱和消除时的ATT值
extern uint8_t  iot_app_data_peak_reduction_finish_flag;            // 饱和消除完毕标志
extern uint8_t iot_app_data_animation;  
extern uint8_t iot_app_data_lock_key_flag;
extern uint8_t iot_app_data_optical_mega_lock_flag;
extern uint8_t iot_app_data_optical_current_mode_record;
extern uint16_t iot_app_data_optical_stg_disp_acct_count;
/*************************************************-*************************************************
*                                             FUNCTION
**************************************************-*****************^******************************/
extern void iot_app_data_flash_erase(void);
extern void iot_app_data_flash_store(void);
extern void iot_app_data_flash_restore(void);
extern void iot_app_data_to_display_string(uint32 data, char *str);

/*************************************************-*************************************************
*                                                END
**************************************************-*****************^******************************/
#ifdef __cplusplus
}
#endif
#endif

