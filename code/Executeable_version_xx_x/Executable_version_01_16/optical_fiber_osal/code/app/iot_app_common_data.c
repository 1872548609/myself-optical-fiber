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
/*************************************************-*************************************************
*                                               NOTE
**************************************************-*****************^******************************/
//-- source insight use UTF-8 to encode, File->Reload As Encoding...->UTF-8
//-- source insight set default encode, Option->Preferences->Files->Default encoding->UTF-8

/*************************************************-*************************************************
*                                             INCLUDES
**************************************************-*****************^******************************/

/*************************************************-*************************************************
*                                               MACRO
**************************************************-*****************^******************************/

/*************************************************-*************************************************
*                                          CONSTANT DEFINED
**************************************************-*****************^******************************/

/*************************************************-*************************************************
*                                           STRUCT DEFINED
**************************************************-*****************^******************************/

/*************************************************-*************************************************
*                                          GLOBAL VARIABLES
**************************************************-*****************^******************************/
uint16_t iot_app_data_optical_current_adc_value = 0;
uint32_t iot_app_data_optical_current_lux = 0;
uint16_t iot_app_data_optical_lux_threshold_value = 200; // adc阈值
uint16_t iot_app_data_optical_delta_adc_value = 0;
uint32_t iot_app_data_optical_delta_voltage_mv = 0;

uint16_t iot_app_data_vdd_adc_value = 4095;

uint8_t  iot_app_data_output_mode = 0 ; // 输出模式切换，0 入光 1遮光

//== 饱和消除的att相关变量
int8_t   iot_app_data_optical_current_att = 100;                                //-- 0 - 100, 需要存储到flash
int8_t   iot_app_data_optical_auto_adjust_att = 100;                            //--  -40 - 100 需要存储到flash

int8_t   iot_app_data_optical_current_att_backup = 100;

//== 模式变量
uint8_t  iot_app_data_optical_current_mode = IOT_APP_OPTICAL_MODE_HIGH_SPEED;   //-- 需要存储到flash

//== STA模式
uint32_t iot_app_data_optical_current_sta = 0;                                  // 0~ 9999

//== stg设定
uint8_t  iot_app_data_stg_disp_acct_flag = 0;
uint8_t  iot_app_data_stg_disp_rev_flag = 0;
uint8_t  iot_app_data_stg_fun_dtec_flag = 0;

//== 区域
uint16_t iot_app_data_area_detection_high_value = 500;
uint16_t iot_app_data_area_detection_low_value = 250;

//== 包和消除有关变量
uint8_t  iot_app_data_peak_reduction_flag = IOT_APP_DATA_DEFAULT_PEAK_REDUCTION_FLAG;   // 饱和消除标志
int8_t  iot_app_data_peak_reduction_last_att = 100;                                     // 进入饱和消除时的ATT值
uint8_t  iot_app_data_peak_reduction_finish_flag = 0;                                   // 饱和消除完毕标志
uint8_t iot_app_data_lock_key_flag = IOT_APP_DATA_DEFAULT_LOCK_KEY_FLAG;                // 记录当前是否为按键锁定状态

//== 显示变量
uint8_t  iot_app_data_display_lux_value_flag = 0 ;                              // 是否刷新显示adc值
uint8_t  iot_app_data_display_threshold_value_flag = 0;                         // 是否刷新显示阈值

//== 主状态机
uint8_t  iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_NORMAL;          // 主状态 1 运行模式 2 菜单 3 出厂设置

//== 主运行模式下各功能变量
uint8_t iot_app_data_animation = 0;                                             //== 动画完成
uint8_t iot_app_data_optical_mega_lock_flag = 0;            // MEGA锁定标志
uint8_t iot_app_data_optical_current_mode_record = 0;          // 记录当前功率模式
uint16_t iot_app_data_optical_stg_disp_acct_count = 0;           // 计数功能的计数值

/*************************************************-*************************************************
*                                          LOCAL VARIABLES
**************************************************-*****************^******************************/

/*************************************************-*************************************************
*                                          LOCAL VARIABLES
**************************************************-*****************^******************************/

/*************************************************-*************************************************
*                                             FUNCTIONS
**************************************************-*****************^******************************/

/*************************************************-*************************************************
*                                             FUNCTIONS
**************************************************-*****************^******************************/
void iot_app_data_flash_erase(void)
{
	//osal_nv_delete(IOT_APP_DATA_NV_ID, IOT_APP_DATA_NV_LEN);
    for (uint16_t pg = HAL_NV_PAGE_BEG; pg <= HAL_NV_PAGE_END; pg++)
    {
        HalFlashErase(pg);
    }
}

void iot_app_data_flash_store(void)
{
    uint32_t data[IOT_APP_DATA_NV_LEN/4] = 
    {
        (uint32_t)iot_app_data_optical_current_att,
        (uint32_t)iot_app_data_optical_lux_threshold_value,
        (uint32_t)iot_app_data_output_mode,
        (uint32_t)iot_app_data_optical_current_mode,
        (uint32_t)iot_app_data_optical_current_sta,
        (uint32_t)iot_app_data_optical_auto_adjust_att,
        (uint32_t)iot_app_data_stg_disp_acct_flag,
        (uint32_t)iot_app_data_stg_disp_rev_flag,
        (uint32_t)iot_app_data_stg_fun_dtec_flag,
        (uint32_t)iot_app_data_area_detection_high_value,
        (uint32_t)iot_app_data_area_detection_low_value,
        (uint32_t)iot_app_data_peak_reduction_finish_flag,
        (uint32_t)iot_app_data_peak_reduction_flag,
        (uint32_t)iot_app_data_peak_reduction_last_att,
        (uint32_t)iot_app_data_lock_key_flag,
        (uint32_t)iot_app_data_optical_mega_lock_flag,
        (uint32_t)iot_app_data_optical_current_mode_record,
        (uint32_t)iot_app_data_optical_stg_disp_acct_count,
        (uint32_t)iot_app_optical_peak_gain_get(),    /* data[18]：STA 完成后计算出的显示增益 */
        (uint32_t)iot_app_optical_peak_history_nv_get(),        /* data[19] */
    };

//    if (iot_app_data_optical_mega_lock_flag)
//    {
//        data[3] = (uint32_t)iot_app_data_optical_current_mode_record;
//    }

    osal_nv_write(IOT_APP_DATA_NV_ID, 0, IOT_APP_DATA_NV_LEN, (uint8_t *)data);
} 

void iot_app_data_flash_restore(void)
{
    uint32_t read_buf[IOT_APP_DATA_NV_LEN/4];

    memset((uint8_t *)read_buf, 0, sizeof(read_buf));
    
    if (SUCCESS != osal_nv_read(IOT_APP_DATA_NV_ID, 0, IOT_APP_DATA_NV_LEN, (uint8_t *)read_buf))
    {
        uint32_t data[IOT_APP_DATA_NV_LEN/4] = 
        {
            IOT_APP_DATA_DEFAULT_ATT,                         /* data[0]  */
            IOT_APP_DATA_DEFAULT_LUX_THRESHOLD,               /* data[1]  */
            IOT_APP_DATA_DEFAULT_OUTPUT_MODE,                 /* data[2]  */
            IOT_APP_DATA_DEFAULT_OPTICAL_MODE,                /* data[3]  */
            IOT_APP_DATA_DEFAULT_STA,                         /* data[4]  */
            IOT_APP_DATA_DEFAULT_AUTO_ADJUST_ATT,             /* data[5]  */
            IOT_APP_DATA_DEFAULT_STG_DISPLAY_ACCT,            /* data[6]  */
            IOT_APP_DATA_DEFAULT_STG_DISPLAY_REV,             /* data[7]  */
            IOT_APP_DATA_DEFAULT_FUN_DTEC_FLAG,               /* data[8]  */
            IOT_APP_DATA_DEFAULT_DTEC_HIGH_VALUE,             /* data[9]  */
            IOT_APP_DATA_DEFAULT_DTEC_LOW_VALUE,              /* data[10] */
            IOT_APP_DATA_DEFAULT_PEAK_REDUCTION_FINISH_FLAG,  /* data[11] */
            IOT_APP_DATA_DEFAULT_PEAK_REDUCTION_FLAG,         /* data[12] */
            IOT_APP_DATA_DEFAULT_PEAK_REDUCTION_LAST_ATT,     /* data[13] */
            IOT_APP_DATA_DEFAULT_LOCK_KEY_FLAG,               /* data[14] */
            IOT_APP_DATA_DEFAULT_MEGA_LOCK_FLAG,              /* data[15] */
            IOT_APP_DATA_DEFAULT_CURRENT_MODE_RECORD,         /* data[16] */
            0U,                                               /* data[17] */
            0U,                                               /* data[18] */
            0U,                                               /* data[19] */
        };
        
        osal_nv_item_init(IOT_APP_DATA_NV_ID, IOT_APP_DATA_NV_LEN, (uint8_t *)data);
        osal_nv_read(IOT_APP_DATA_NV_ID, 0, IOT_APP_DATA_NV_LEN, (uint8_t *)read_buf);
    }

    iot_app_data_optical_current_att = (int8_t)read_buf[0];
    iot_app_data_optical_lux_threshold_value =  (uint32)read_buf[1];
    iot_app_data_output_mode = (uint8_t)read_buf[2];
    iot_app_data_optical_current_mode = (uint8_t)read_buf[3];
    
    //== 模式恢复
    if (iot_app_data_optical_current_mode >= IOT_APP_OPTICAL_MODE_MAX)
    {
        iot_app_data_optical_current_mode = 0;
    }

    #ifdef _IOT_APP_OPTICAL_H
    iot_app_optical_set_mode(0, iot_app_data_optical_current_mode);
    #endif
    
    switch(iot_app_data_optical_current_mode)
    {
    case IOT_APP_OPTICAL_MODE_FINE:
        {
            iot_app_menu_item_setting_power->child_menu = iot_app_menu_item_mode_fine;
        }
        break;
        
    case IOT_APP_OPTICAL_MODE_HIGH_SPEED:
        {
            iot_app_menu_item_setting_power->child_menu = iot_app_menu_item_mode_high_speed;
        }
        break;
        
    case IOT_APP_OPTICAL_MODE_SUPER:
        {
            iot_app_menu_item_setting_power->child_menu = iot_app_menu_item_mode_super;
        }
        break;
        
    case IOT_APP_OPTICAL_MODE_MEGA:
        {
            iot_app_menu_item_setting_power->child_menu = iot_app_menu_item_mode_mega;
        }
        break;

        default:
        break;
    }

    
    
    iot_app_data_optical_current_sta = (uint32_t)read_buf[4];
    iot_app_data_optical_auto_adjust_att = (int8)read_buf[5];
    iot_app_data_stg_disp_acct_flag = (uint8_t)read_buf[6];
    iot_app_data_stg_disp_rev_flag = (uint8_t)read_buf[7];
    iot_app_data_stg_fun_dtec_flag = (uint8_t)read_buf[8];
    iot_app_data_area_detection_high_value = (uint16_t)read_buf[9];
    iot_app_data_area_detection_low_value = (uint16_t)read_buf[10];
    iot_app_data_peak_reduction_finish_flag = (uint8_t)read_buf[11];
    iot_app_data_peak_reduction_flag = (uint8_t)read_buf[12];
    iot_app_data_peak_reduction_last_att = (int8_t)read_buf[13];
    iot_app_data_lock_key_flag = (uint8_t)read_buf[14];
    iot_app_data_optical_mega_lock_flag = (uint8_t)read_buf[15];
    iot_app_data_optical_current_mode_record = (uint8_t)read_buf[16];
    iot_app_data_optical_stg_disp_acct_count = (uint16_t)read_buf[17];
    
    //== 上电判断恢复设定att与增益
    if (iot_app_data_optical_auto_adjust_att < 0)
    {
        iot_app_data_optical_current_att = 0;
    }
    else
    {
        iot_app_data_optical_current_att = iot_app_data_optical_auto_adjust_att;
    }
    iot_app_optical_set_att(iot_app_data_optical_current_mode,iot_app_data_optical_auto_adjust_att);
    /* data[18]：恢复当前正在生效的软件增益。 */
    iot_app_optical_peak_gain_restore((uint16_t)read_buf[18]);

    /*
     * data[19]：恢复进入饱和消除前的历史 ATT 和历史增益。
     * 这样掉电重启后再次关闭饱和消除，restore_history() 仍有有效备份。
     */
    iot_app_optical_peak_history_nv_restore(read_buf[19]);
}

void iot_app_data_to_display_string(uint32 data, char *str)
{
    // 格式化阈值显示（根据数值大小调整显示格式）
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


/*************************************************-*************************************************
*                                                END
**************************************************-*****************^******************************/
#ifdef __cplusplus
}
#endif
#endif 

