/* Flash参数管理：保存、恢复及擦除。 */
#include "main.h"
#include "iot_app_optical_zero.h"
#include "iot_app_flash.h"

/* ---------------- NV缓存 ---------------- */
static uint32_t g_flash_write_buf[FLASH_NV_COUNT]; /* 保存前从运行变量采集快照，80字节 */
static uint32_t g_flash_read_buf[FLASH_NV_COUNT];  /* NV读取缓存，80字节 */

/* 出厂默认值：仅用于NV初始化，运行中不修改。 */
static uint32_t g_flash_default_buf[FLASH_NV_COUNT] =
{
    IOT_APP_DATA_DEFAULT_ATT, /* NV[00] 偏移0x00：手动显示ATT；默认100 */
    IOT_APP_DATA_DEFAULT_LUX_THRESHOLD, /* NV[01] 偏移0x04：光强检测阈值；默认200 */
    IOT_APP_DATA_DEFAULT_OUTPUT_MODE, /* NV[02] 偏移0x08：输出模式（0入光，1遮光）；默认0 */
    IOT_APP_DATA_DEFAULT_OPTICAL_MODE, /* NV[03] 偏移0x0C：当前功率模式；默认HSP(3) */
    IOT_APP_DATA_DEFAULT_STA, /* NV[04] 偏移0x10：STA目标光强；默认2000 */
    IOT_APP_DATA_DEFAULT_AUTO_ADJUST_ATT, /* NV[05] 偏移0x14：实际自动ATT（有符号）；默认100 */
    IOT_APP_DATA_DEFAULT_STG_DISPLAY_ACCT, /* NV[06] 偏移0x18：检测计数功能开关；默认0 */
    IOT_APP_DATA_DEFAULT_STG_DISPLAY_REV, /* NV[07] 偏移0x1C：数码管反向显示开关；默认0 */
    IOT_APP_DATA_DEFAULT_FUN_DTEC_FLAG, /* NV[08] 偏移0x20：区域检测开关；默认0 */
    IOT_APP_DATA_DEFAULT_DTEC_HIGH_VALUE, /* NV[09] 偏移0x24：区域检测上限；默认500 */
    IOT_APP_DATA_DEFAULT_DTEC_LOW_VALUE, /* NV[10] 偏移0x28：区域检测下限；默认250 */
    IOT_APP_DATA_DEFAULT_PEAK_REDUCTION_FINISH_FLAG, /* NV[11] 偏移0x2C：饱和消除完成标志；默认0 */
    IOT_APP_DATA_DEFAULT_PEAK_REDUCTION_FLAG, /* NV[12] 偏移0x30：饱和消除开关；默认0 */
    IOT_APP_DATA_DEFAULT_PEAK_REDUCTION_LAST_ATT, /* NV[13] 偏移0x34：饱和消除前ATT（有符号）；默认100 */
    IOT_APP_DATA_DEFAULT_LOCK_KEY_FLAG, /* NV[14] 偏移0x38：按键锁定标志；默认0 */
    IOT_APP_DATA_DEFAULT_MEGA_LOCK_FLAG, /* NV[15] 偏移0x3C：MEGA锁定标志；默认0 */
    IOT_APP_DATA_DEFAULT_CURRENT_MODE_RECORD, /* NV[16] 偏移0x40：MEGA锁定前功率模式；默认HSP(3) */
    0U, /* NV[17] 偏移0x44：检测累计次数；默认0 */
    0U, /* NV[18] 偏移0x48：当前生效的软件增益；默认0 */
    0U, /* NV[19] 偏移0x4C：饱和消除前ATT及增益打包记录；默认0 */
};

/* 零点独立NV：索引0/偏移0x00为标定标记，索引1/偏移0x04为零点ADC。 */
static uint32_t g_zero_write_buf[OPTICAL_ZERO_NV_COUNT];
static uint32_t g_zero_read_buf[OPTICAL_ZERO_NV_COUNT];

static void optical_flash_zero_restore(void)
{
    optical_zero_restore(IOT_APP_OPTICAL_ZERO_FACTORY_ADC, 0U);
    if (osal_nv_item_len(OPTICAL_ZERO_NV_ID) == sizeof(g_zero_read_buf) &&
        osal_nv_read(OPTICAL_ZERO_NV_ID, 0, sizeof(g_zero_read_buf), g_zero_read_buf) == SUCCESS &&
        g_zero_read_buf[0] == OPTICAL_ZERO_NV_MAGIC)
    {
        optical_zero_restore(g_zero_read_buf[1], 1U);
    }
}

/* 任务中写入并读回校验，成功后由标定模块更新运行零点。 */
bool optical_flash_zero_store(uint32_t adc)
{
    if (!optical_zero_valid(adc)) return false;
    g_zero_write_buf[0] = OPTICAL_ZERO_NV_MAGIC; /* NV[0] 已标定标记 */
    g_zero_write_buf[1] = adc;                   /* NV[1] 空载平均ADC */
    if (osal_nv_item_len(OPTICAL_ZERO_NV_ID) == 0U)
        osal_nv_item_init(OPTICAL_ZERO_NV_ID, sizeof(g_zero_write_buf), g_zero_write_buf);
    return osal_nv_item_len(OPTICAL_ZERO_NV_ID) == sizeof(g_zero_write_buf) &&
           osal_nv_write(OPTICAL_ZERO_NV_ID, 0, sizeof(g_zero_write_buf), g_zero_write_buf) == SUCCESS &&
           osal_nv_read(OPTICAL_ZERO_NV_ID, 0, sizeof(g_zero_read_buf), g_zero_read_buf) == SUCCESS &&
           g_zero_read_buf[0] == g_zero_write_buf[0] && g_zero_read_buf[1] == adc;
}

/* ---------------- Flash参数管理 ---------------- */

/* 擦除全部NV页。 */
void iot_app_data_flash_erase(void)
{
    for (uint16_t pg = HAL_NV_PAGE_BEG; pg <= HAL_NV_PAGE_END; pg++)
    {
        HalFlashErase(pg);
    }
}

/* 按固定索引保存参数；不得调整数组顺序。 */
void iot_app_data_flash_store(void)
{
    /* 每次保存前重新采集实时参数，不能使用上次缓存。 */
    /* NV[00] 偏移0x00：手动显示ATT。 */
    g_flash_write_buf[FLASH_NV_ATT] = (uint32_t)iot_app_data_optical_current_att;
    /* NV[01] 偏移0x04：光强检测阈值。 */
    g_flash_write_buf[FLASH_NV_LUX_THRESHOLD] = (uint32_t)iot_app_data_optical_lux_threshold_value;
    /* NV[02] 偏移0x08：输出模式（0入光，1遮光）。 */
    g_flash_write_buf[FLASH_NV_OUTPUT_MODE] = (uint32_t)iot_app_data_output_mode;
    /* NV[03] 偏移0x0C：当前功率模式。 */
    g_flash_write_buf[FLASH_NV_OPTICAL_MODE] = (uint32_t)iot_app_data_optical_current_mode;
    /* NV[04] 偏移0x10：STA目标光强。 */
    g_flash_write_buf[FLASH_NV_STA] = (uint32_t)iot_app_data_optical_current_sta;
    /* NV[05] 偏移0x14：实际自动ATT（有符号）。 */
    g_flash_write_buf[FLASH_NV_AUTO_ADJUST_ATT] = (uint32_t)iot_app_data_optical_auto_adjust_att;
    /* NV[06] 偏移0x18：检测计数功能开关。 */
    g_flash_write_buf[FLASH_NV_DISPLAY_ACCT] = (uint32_t)iot_app_data_stg_disp_acct_flag;
    /* NV[07] 偏移0x1C：数码管反向显示开关。 */
    g_flash_write_buf[FLASH_NV_DISPLAY_REV] = (uint32_t)iot_app_data_stg_disp_rev_flag;
    /* NV[08] 偏移0x20：区域检测开关。 */
    g_flash_write_buf[FLASH_NV_DTEC_FLAG] = (uint32_t)iot_app_data_stg_fun_dtec_flag;
    /* NV[09] 偏移0x24：区域检测上限。 */
    g_flash_write_buf[FLASH_NV_DTEC_HIGH] = (uint32_t)iot_app_data_area_detection_high_value;
    /* NV[10] 偏移0x28：区域检测下限。 */
    g_flash_write_buf[FLASH_NV_DTEC_LOW] = (uint32_t)iot_app_data_area_detection_low_value;
    /* NV[11] 偏移0x2C：饱和消除完成标志。 */
    g_flash_write_buf[FLASH_NV_PEAK_FINISH] = (uint32_t)iot_app_data_peak_reduction_finish_flag;
    /* NV[12] 偏移0x30：饱和消除开关。 */
    g_flash_write_buf[FLASH_NV_PEAK_FLAG] = (uint32_t)iot_app_data_peak_reduction_flag;
    /* NV[13] 偏移0x34：饱和消除前ATT（有符号）。 */
    g_flash_write_buf[FLASH_NV_PEAK_LAST_ATT] = (uint32_t)iot_app_data_peak_reduction_last_att;
    /* NV[14] 偏移0x38：按键锁定标志。 */
    g_flash_write_buf[FLASH_NV_LOCK_KEY] = (uint32_t)iot_app_data_lock_key_flag;
    /* NV[15] 偏移0x3C：MEGA锁定标志。 */
    g_flash_write_buf[FLASH_NV_MEGA_LOCK] = (uint32_t)iot_app_data_optical_mega_lock_flag;
    /* NV[16] 偏移0x40：MEGA锁定前功率模式。 */
    g_flash_write_buf[FLASH_NV_MODE_RECORD] = (uint32_t)iot_app_data_optical_current_mode_record;
    /* NV[17] 偏移0x44：检测累计次数。 */
    g_flash_write_buf[FLASH_NV_ACCT_COUNT] = (uint32_t)iot_app_data_optical_stg_disp_acct_count;
    /* NV[18] 偏移0x48：当前生效的软件增益。 */
    g_flash_write_buf[FLASH_NV_STA_GAIN] = (uint32_t)iot_app_optical_peak_gain_get();
    /* NV[19] 偏移0x4C：饱和消除前ATT及增益打包记录。 */
    g_flash_write_buf[FLASH_NV_PEAK_HISTORY] = (uint32_t)iot_app_optical_peak_history_nv_get();

    osal_nv_write(IOT_APP_DATA_NV_ID, 0, IOT_APP_DATA_NV_LEN, (uint8_t *)g_flash_write_buf);
}

/* 读取NV；失败时初始化默认值，再恢复硬件和菜单状态。 */
void iot_app_data_flash_restore(void)
{
    optical_flash_zero_restore();

    memset((uint8_t *)g_flash_read_buf, 0, sizeof(g_flash_read_buf));

    if (SUCCESS != osal_nv_read(IOT_APP_DATA_NV_ID, 0, IOT_APP_DATA_NV_LEN, (uint8_t *)g_flash_read_buf))
    {
        osal_nv_item_init(IOT_APP_DATA_NV_ID, IOT_APP_DATA_NV_LEN, (uint8_t *)g_flash_default_buf);
        osal_nv_read(IOT_APP_DATA_NV_ID, 0, IOT_APP_DATA_NV_LEN, (uint8_t *)g_flash_read_buf);
    }

    /* NV[00] 偏移0x00：手动显示ATT。 */
    iot_app_data_optical_current_att = (int8_t)g_flash_read_buf[FLASH_NV_ATT];
    /* NV[01] 偏移0x04：光强检测阈值。 */
    iot_app_data_optical_lux_threshold_value = (uint32)g_flash_read_buf[FLASH_NV_LUX_THRESHOLD];
    /* NV[02] 偏移0x08：输出模式（0入光，1遮光）。 */
    iot_app_data_output_mode = (uint8_t)g_flash_read_buf[FLASH_NV_OUTPUT_MODE];
    /* NV[03] 偏移0x0C：当前功率模式。 */
    iot_app_data_optical_current_mode = (uint8_t)g_flash_read_buf[FLASH_NV_OPTICAL_MODE];
    /* NV[04] 偏移0x10：STA目标光强。 */
    iot_app_data_optical_current_sta = (uint32_t)g_flash_read_buf[FLASH_NV_STA];
    /* NV[05] 偏移0x14：实际自动ATT（有符号）。 */
    iot_app_data_optical_auto_adjust_att = (int8)g_flash_read_buf[FLASH_NV_AUTO_ADJUST_ATT];
    /* NV[06] 偏移0x18：检测计数功能开关。 */
    iot_app_data_stg_disp_acct_flag = (uint8_t)g_flash_read_buf[FLASH_NV_DISPLAY_ACCT];
    /* NV[07] 偏移0x1C：数码管反向显示开关。 */
    iot_app_data_stg_disp_rev_flag = (uint8_t)g_flash_read_buf[FLASH_NV_DISPLAY_REV];
    /* NV[08] 偏移0x20：区域检测开关。 */
    iot_app_data_stg_fun_dtec_flag = (uint8_t)g_flash_read_buf[FLASH_NV_DTEC_FLAG];
    /* NV[09] 偏移0x24：区域检测上限。 */
    iot_app_data_area_detection_high_value = (uint16_t)g_flash_read_buf[FLASH_NV_DTEC_HIGH];
    /* NV[10] 偏移0x28：区域检测下限。 */
    iot_app_data_area_detection_low_value = (uint16_t)g_flash_read_buf[FLASH_NV_DTEC_LOW];
    /* NV[11] 偏移0x2C：饱和消除完成标志。 */
    iot_app_data_peak_reduction_finish_flag = (uint8_t)g_flash_read_buf[FLASH_NV_PEAK_FINISH];
    /* NV[12] 偏移0x30：饱和消除开关。 */
    iot_app_data_peak_reduction_flag = (uint8_t)g_flash_read_buf[FLASH_NV_PEAK_FLAG];
    /* NV[13] 偏移0x34：饱和消除前ATT（有符号）。 */
    iot_app_data_peak_reduction_last_att = (int8_t)g_flash_read_buf[FLASH_NV_PEAK_LAST_ATT];
    /* NV[14] 偏移0x38：按键锁定标志。 */
    iot_app_data_lock_key_flag = (uint8_t)g_flash_read_buf[FLASH_NV_LOCK_KEY];
    /* NV[15] 偏移0x3C：MEGA锁定标志。 */
    iot_app_data_optical_mega_lock_flag = (uint8_t)g_flash_read_buf[FLASH_NV_MEGA_LOCK];
    /* NV[16] 偏移0x40：MEGA锁定前功率模式。 */
    iot_app_data_optical_current_mode_record = (uint8_t)g_flash_read_buf[FLASH_NV_MODE_RECORD];
    /* NV[17] 偏移0x44：检测累计次数。 */
    iot_app_data_optical_stg_disp_acct_count = (uint16_t)g_flash_read_buf[FLASH_NV_ACCT_COUNT];
    /* NV[18] 偏移0x48：当前生效的软件增益。 */
    iot_app_optical_peak_gain_restore((uint16_t)g_flash_read_buf[FLASH_NV_STA_GAIN]);
    /* NV[19] 偏移0x4C：饱和消除前ATT及增益打包记录。 */
    iot_app_optical_peak_history_nv_restore(g_flash_read_buf[FLASH_NV_PEAK_HISTORY]);


    /* 校验功率模式并恢复硬件配置防止上电时菜单异常显示别的。 */
    {
        if (iot_app_data_optical_current_mode >= IOT_APP_OPTICAL_MODE_MAX)
        {
            iot_app_data_optical_current_mode = 0;
        }
        else
        {
            iot_app_optical_set_mode(0, iot_app_data_optical_current_mode);
        }

        switch (iot_app_data_optical_current_mode)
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
    }

    /* 恢复实际ATT；负ATT的手动显示值限制为0。 */
    {
        if (iot_app_data_optical_auto_adjust_att < 0)
        {
            iot_app_data_optical_current_att = 0;
        }
        else
        {
            iot_app_data_optical_current_att = iot_app_data_optical_auto_adjust_att;
        }
        
        iot_app_optical_set_att(iot_app_data_optical_current_mode, iot_app_data_optical_auto_adjust_att);

    }

}

