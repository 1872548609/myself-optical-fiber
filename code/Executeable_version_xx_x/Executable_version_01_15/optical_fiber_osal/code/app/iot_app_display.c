/**************************************************************************************************
Filename:       iot_app.c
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

#ifdef _IOT_APP_DISPLAY_H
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
/*
 * 瞬时光强显示保持。
 *
 * 两次显示刷新之间，只要光强曾变化超过100 lux，
 * 就把变化最大的那个值显示2个刷新周期。
 */
#define IOT_APP_DISPLAY_TRANSIENT_DIFF_LUX     100U
#define IOT_APP_DISPLAY_TRANSIENT_HOLD_TICK      2U

static uint16_t iot_app_display_lux_window_min = 0xFFFFU;
static uint16_t iot_app_display_lux_window_max = 0U;
static uint16_t iot_app_display_lux_hold_value = 0U;
static uint8_t  iot_app_display_lux_hold_tick = 0U;
/*************************************************-*************************************************
*                                          LOCAL VARIABLES
**************************************************-*****************^******************************/
uint8_t iot_app_display_task_id;                       // 任务ID，由OSAL分配，用于内部任务/事件处理
uint8_t iot_app_display_reset_return_count = 0;
uint8_t iot_app_display_key_count = 0;

const char iot_app_display_boot_animation_string[] = "        88888888";        // 开机文字
const char iot_app_display_version_number_string[] = "8888T046";                // 版本号

uint8_t iot_app_display_set_default_flag = 0; // 是否恢复出厂设置 0 否 1 是

uint8_t iot_app_display_set_threshold_mode = 0; //-- 0手动，1自动，2最大灵敏度校准
uint8_t iot_app_display_set_threshold_start_flag = 0;
/* 
 * STA运行动画、动画超时和失败提示
 *
 *
 * 设计：
 * 1. STA启动后复用饱和消除的 iot_app_display_peak_reduction_string[] 动画帧；
 * 2. FUNCTION事件仍按原工程500ms周期运行；
 * 3. 17帧滚动动画 + 6次末帧闪烁，与饱和消除完全相同；
 * 4. 最后一次闪烁结束时，STA仍在运行才调用 iot_app_optical_sta_timeout()；
 * 5. 超时与参考光强/增益非法共用“STA FAIL”失败出口。
 *
 * 按当前500ms周期计算：
 *     (17 + 6) × 500ms = 11.5s
 *
 * 超时时间由动画帧结束直接触发，不另起独立软件秒表。
 */

#define IOT_APP_DISPLAY_STA_ANIMATION_FRAME_COUNT 17U
#define IOT_APP_DISPLAY_STA_ANIMATION_FLASH_COUNT  6U
#define IOT_APP_DISPLAY_STA_FAILED_SHOW_TICK        4U

static uint8_t iot_app_display_sta_animation_count = 0U;
static uint8_t iot_app_display_sta_animation_flash_count = 0U;
static uint8_t iot_app_display_sta_animation_flash_state = 0U;
static char    iot_app_display_sta_animation_last_frame[8];
static uint8_t iot_app_display_sta_failed_show_tick = 0U;

/*************************************************-*************************************************
*                                          LOCAL VARIABLES
**************************************************-*****************^******************************/
uint8_t iot_app_display_hold_key_set_value_stage_index = 0;
const uint32_t iot_app_display_hold_key_set_value_stage_speed_increments[] = {50, 5, 2, 1};  // 各阶段速度增量，每多少毫秒变化一次
const uint32_t iot_app_display_hold_key_set_value_stage_add_increments[] = {1, 1, 1, 1};        // 各阶段增量         
//static uint32_t iot_app_display_set_value_acc_ms = 0;

uint8_t  iot_app_display_out_mode_flash_state = 0;

uint8_t  iot_app_display_auto_set_threshold_display_value_flag = 0;
uint16_t iot_app_display_auto_set_threshold_max_value = 0;
uint16_t iot_app_display_auto_set_threshold_min_value = 0xffff;

uint32_t iot_app_display_manual_set_threshold_buf[2];
uint8_t  iot_app_display_manual_set_threshold_buf_index = 0;
uint8_t  iot_app_display_manual_set_threshold_value_nearly_flag = 0;
uint8_t  iot_app_display_manual_set_threshold_flash_count = 0;

uint8_t iot_app_display_menu_current_count = 0;             // 表示当前在同一父菜单的页数

uint8_t iot_app_display_stg_disp_flag = 0;                  // disp总标志

uint8_t iot_app_display_stg_fun_dtec_flag = 0;              // 区域检测模式标志


/*
 * ATT 设置界面临时显示 ATT 数值的倒计时。
 *
 * FUNCTION 事件周期为 500 ms：
 * 2 tick ≈ 1 s。
 *
 * 每次短按/长按改变 ATT 后重新置 2。
 */
static uint8_t iot_app_display_att_value_show_tick = 0;
/**************************************************************************************************
 * 
 *                                         饱和消除相关START
 * 
 **************************************************************************************************/
char iot_app_display_peak_reduction_string[] = "        ,,,,,,,,||||||||";      //== 动画帧

/*
 * STA专用同款滑动动画。
 *
 * 原饱和消除字符串前8字节全部为空格，STA启动后的第0帧不可见。
 * 这里将动画整体提前一位，并在尾部补一个“|”，仍保持24字符、17个窗口，
 * 使第0帧就是“       ,”，按下PRESET后立即能看到动画已经启动。
 */
static const char iot_app_display_sta_animation_string[] =
    "       ,,,,,,,,|||||||||";
/**************************************************************************************************
 * 
 *                                         饱和消除相关END
 * 
 **************************************************************************************************/

uint8_t iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_NORMAL;         // 区分功能事件内的不同事件
uint8_t iot_app_display_event_set_value = IOT_APP_DISPLAY_EVENT_SET_VALUE_NORMAL;                   // 区分数值设置事件内的不同事件

uint16_t iot_app_display_area_detection_high_value = 500;   // 区域检测上限值
uint16_t iot_app_display_area_detection_low_value = 250;    // 区域检测下限值
uint8_t iot_app_display_area_detection_value_target = 0;    // 区分区域检测的上下限值
uint16_t iot_app_display_area_detection_value = 0;          // 记录当前限值
uint8_t iot_app_display_area_detection_state = 0;           // 记录上下限值的切换

static void iot_app_display_att_value_show(void);                                   
/*************************************************-*************************************************
*                                             STA FUNCTIONS
**************************************************-*****************^******************************/
static void iot_app_display_sta_animation_reset(void)
{
    iot_app_display_sta_animation_count = 0U;
    iot_app_display_sta_animation_flash_count = 0U;
    iot_app_display_sta_animation_flash_state = 0U;
    memset(iot_app_display_sta_animation_last_frame,
           ' ',
           sizeof(iot_app_display_sta_animation_last_frame));
}

static void iot_app_display_sta_restore_home(void)
{
    IOT_APP_DISPLAY_EVENT_FUNCTION_STOP();

    /* 恢复主页前彻底退出区域闪烁模式，避免主页数据写入后仍被熄灭。 */
    IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_STOP();
    hal_nixietube_mode_set(HAL_NIXIETUBE_DISPLAY_FLASH_TYPE_NONE);
    hal_nixietube_set_left_area_flash_enable(true);
    hal_nixietube_set_right_area_flash_enable(true);

    iot_app_display_event_function_state =
        IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_NORMAL;
    iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_NORMAL;

    iot_app_data_display_lux_value_flag = 1U;
    iot_app_data_display_threshold_value_flag = 1U;

    /* 立即恢复主页，避免等待两个独立刷新事件。 */
    hal_nixietube_digit_left(
        iot_app_data_optical_lux_threshold_value);
    hal_nixietube_digit_right(
        iot_app_data_optical_current_lux);
}

/* STA开始：关闭主页刷新并启动与饱和消除相同的动画。 */
void iot_app_display_sta_running_show(void)
{
    iot_app_display_sta_animation_reset();

    /*
     * 防止菜单残留的左右区域闪烁继续控制数码管，
     * 否则动画缓冲区已经写入，但扫描层仍可能把区域熄灭。
     */
    IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_STOP();
    hal_nixietube_mode_set(HAL_NIXIETUBE_DISPLAY_FLASH_TYPE_NONE);
    hal_nixietube_set_left_area_flash_enable(true);
    hal_nixietube_set_right_area_flash_enable(true);

    iot_app_data_display_lux_value_flag = 0U;
    iot_app_data_display_threshold_value_flag = 0U;
    iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_STA_RUNNING;

    iot_app_display_event_function_state =
        IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_STA_RUNNING;

    /*
     * 立即显示第一个可见帧，不再先清成8个空格。
     * animation_count保持0，第一次500ms事件会重复第0帧，
     * 因此原来的17帧+6次闪烁超时时长不变。
     */
    memcpy(iot_app_display_sta_animation_last_frame,
           &iot_app_display_sta_animation_string[0],
           sizeof(iot_app_display_sta_animation_last_frame));
    hal_nixietube_string(iot_app_display_sta_animation_last_frame);

    IOT_APP_DISPLAY_EVENT_FUNCTION_PERIOD_START();
}

/* STA正常完成、取消、切换模式或关闭总开关时关闭动画。 */
void iot_app_display_sta_running_finish(void)
{
    if ((iot_app_display_event_function_state !=
         IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_STA_RUNNING) &&
        (iot_app_data_system_state !=
         IOT_APP_DATA_SYSTEM_STATE_STA_RUNNING))
    {
        return;
    }

    iot_app_display_sta_animation_reset();
    iot_app_display_sta_restore_home();
}

/* STA失败：包括参考光强非法、比例非法和动画超时。 */
void iot_app_display_sta_failed_show(void)
{
    /* 失败提示覆盖运行动画，因此先复位动画计数。 */
    iot_app_display_sta_animation_reset();

    iot_app_data_display_lux_value_flag = 0U;
    iot_app_data_display_threshold_value_flag = 0U;
    iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_STA_FAILED;

    iot_app_display_sta_failed_show_tick =
        IOT_APP_DISPLAY_STA_FAILED_SHOW_TICK;

    iot_app_display_event_function_state =
        IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_STA_FAILED;

    hal_nixietube_string("STA FAIL");
    IOT_APP_DISPLAY_EVENT_FUNCTION_PERIOD_START();
}
/*************************************************-*************************************************
*                                             FUNCTIONS
**************************************************-*****************^******************************/
#ifdef APM32F051
void TMR2_IRQHandler(void)
{
    hal_nixietube_scan(iot_app_data_stg_disp_rev_flag);
    TMR2->STS = 0;
}
#endif

#ifdef CIU32L051
void TIM4_IRQHandler(void)
{
    hal_nixietube_scan(iot_app_data_stg_disp_rev_flag);
    TIM4->SR = (~(TIM_FLAG_UPDATE));
}
#endif

void iot_app_display_hold_key_set_value_calculate_stage(uint8_t keys, uint16_t *hold_count, uint32_t poll_time)
{
    uint16_t key_hold_count = 0;
    if ((keys & HAL_KEY_LEFT_ADD) && hold_count[HAL_KEY_LEFT_ADD_INDEX] >= (1000/poll_time))
    {
        //-- 长按超过1秒
        key_hold_count = hold_count[HAL_KEY_LEFT_ADD_INDEX];
    }

    else if ((keys & HAL_KEY_RIGHT_SUB) && hold_count[HAL_KEY_RIGHT_SUB_INDEX] >= (1000/poll_time))
    {
        //-- 长按超过1秒
        key_hold_count = hold_count[HAL_KEY_RIGHT_SUB_INDEX];
    }

    if (!key_hold_count)
    {
        return;
    }

    if (key_hold_count >= (6000/poll_time))
    {
        iot_app_display_hold_key_set_value_stage_index = 3;
    }
    else if (key_hold_count >= (4000/poll_time))
    {
        iot_app_display_hold_key_set_value_stage_index = 2;
    }
    else if (key_hold_count >= (2000/poll_time))
    {
        iot_app_display_hold_key_set_value_stage_index = 1;
    }
    else
    {
        iot_app_display_hold_key_set_value_stage_index = 0;
    }
}

 
void iot_app_display_nixietube_flash_stop(void) 
{
    IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_STOP();
    
    //== 确保数码管显示最终状态
	hal_nixietube_mode_set(HAL_NIXIETUBE_DISPLAY_FLASH_TYPE_NONE);
    
    hal_nixietube_set_left_area_flash_enable(true);
    hal_nixietube_set_right_area_flash_enable(true);
}


void iot_app_menu_item_end_end_cb_enter(void *item)
{
    iot_app_menu_item_t *menu_item = (iot_app_menu_item_t*)item;
    iot_app_data_display_lux_value_flag = 0;
    iot_app_data_display_threshold_value_flag = 0;

    hal_nixietube_string(menu_item->text);

    iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_INTOEND_END;
    IOT_APP_DISPLAY_EVENT_FUNCTION_PERIOD_START();
}

void iot_app_menu_item_end_end_cb_exit(void *item)
{
    IOT_APP_DISPLAY_EVENT_FUNCTION_STOP();
    /*
     * 计数模式已开启时，数码管显示权继续交给计数显示事件。
     * 不允许主页光强、阈值刷新插入一帧。
     */
    if (iot_app_data_stg_disp_acct_flag)
    {
        iot_app_data_display_threshold_value_flag = 0;
        iot_app_data_display_lux_value_flag = 0;
    }
    else
    {
        iot_app_data_display_threshold_value_flag = 1;
        iot_app_data_display_lux_value_flag = 1;
    }

    //-- 关闭菜单和切换iot_app_data_system_state为normal必须要成对出现
    iot_app_menu_stop();//关闭菜单
    iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_NORMAL;
    iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_NORMAL;
}

void iot_app_menu_item_stg_sys_cb_enter(void *item)
{
    iot_app_menu_item_t *menu_item = (iot_app_menu_item_t*)item;
	hal_nixietube_string(menu_item->text);
    iot_app_data_display_lux_value_flag = 0;
    iot_app_data_display_threshold_value_flag = 0;
}

void iot_app_menu_item_stg_sys_cb_exit(void *item)
{
}

void iot_app_menu_item_stg_disp_acct_cb_enter(void *item)
{
    iot_app_menu_item_t *menu_item = (iot_app_menu_item_t*)item;
    hal_nixietube_string(menu_item->text);
    iot_app_data_display_lux_value_flag = 0;
    iot_app_data_display_threshold_value_flag = 0;

    iot_app_display_stg_disp_flag = iot_app_data_stg_disp_acct_flag;
    if( iot_app_data_stg_disp_acct_flag)
    {
        hal_nixietube_string_by_area(1,0,"  on");
        IOT_APP_DISPLAY_EVENT_ACCT_FUNCTION_PERIOD_START();
    }
    else
    {
        hal_nixietube_string_by_area(1,0," off");
        iot_app_data_optical_stg_disp_acct_count = 0;
        IOT_APP_DISPLAY_EVENT_ACCT_FUNCTION_STOP();
    }

    hal_nixietube_mode_set(HAL_NIXIETUBE_DISPLAY_FLASH_TYPE_RIGHT_AREA);
    IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_PERIOD_START();
}

void iot_app_menu_item_stg_disp_acct_cb_exit(void *item)
{
    hal_nixietube_mode_set(HAL_NIXIETUBE_DISPLAY_FLASH_TYPE_NONE);
    IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_STOP();
}

void iot_app_menu_item_stg_disp_rev_cb_enter(void *item)
{
    iot_app_menu_item_t *menu_item = (iot_app_menu_item_t*)item;
    hal_nixietube_string(menu_item->text);
    iot_app_data_display_lux_value_flag = 0;
    iot_app_data_display_threshold_value_flag = 0;

    iot_app_display_stg_disp_flag = iot_app_data_stg_disp_rev_flag;
    if(iot_app_data_stg_disp_rev_flag)
    {
        hal_nixietube_string_by_area(1,0,"  on");
    }
    else
    {
        hal_nixietube_string_by_area(1,0," off");
    }

    hal_nixietube_mode_set(HAL_NIXIETUBE_DISPLAY_FLASH_TYPE_RIGHT_AREA);
    IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_PERIOD_START();
}

void iot_app_menu_item_stg_disp_rev_cb_exit(void *item)
{
    hal_nixietube_mode_set(HAL_NIXIETUBE_DISPLAY_FLASH_TYPE_NONE);
    IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_STOP();
}

void iot_app_menu_item_stg_disp_cb_enter(void *item)
{
    iot_app_menu_item_t *menu_item = (iot_app_menu_item_t*)item;
    hal_nixietube_string(menu_item->text);
    iot_app_data_display_lux_value_flag = 0;
    iot_app_data_display_threshold_value_flag = 0;

    menu_item->child_menu = menu_item->children[0];
}

void iot_app_menu_item_stg_disp_cb_exit(void *item)
{
    iot_app_menu_item_t *menu_item = (iot_app_menu_item_t*)item;
    iot_app_display_menu_current_count = 0;
    menu_item->child_menu = menu_item->children[0];
}

void iot_app_menu_item_stg_fun_dtec_cb_enter(void *item)
{
    iot_app_menu_item_t *menu_item = (iot_app_menu_item_t*)item;
    hal_nixietube_string(menu_item->text);
    iot_app_data_display_lux_value_flag = 0;
    iot_app_data_display_threshold_value_flag = 0;

    if(iot_app_display_stg_fun_dtec_flag)
    {
        hal_nixietube_string_by_area(1,0,"area");
    }
    else
    {
        hal_nixietube_string_by_area(1,0," std");
    }

    hal_nixietube_mode_set(HAL_NIXIETUBE_DISPLAY_FLASH_TYPE_RIGHT_AREA);
    IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_PERIOD_START();
}

void iot_app_menu_item_stg_fun_dtec_cb_exit(void *item)
{
    hal_nixietube_mode_set(HAL_NIXIETUBE_DISPLAY_FLASH_TYPE_NONE);
    IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_STOP();
}

void iot_app_menu_item_stg_fun_cb_enter(void *item)
{
    iot_app_menu_item_t *menu_item = (iot_app_menu_item_t*)item;
    hal_nixietube_string(menu_item->text);
    iot_app_data_display_lux_value_flag = 0;
    iot_app_data_display_threshold_value_flag = 0;
}

void iot_app_menu_item_stg_fun_cb_exit(void *item)
{
}

void iot_app_menu_item_end_cb_enter(void *item)
{
    iot_app_menu_item_t *menu_item = (iot_app_menu_item_t*)item;
    
    hal_nixietube_string(menu_item->text);
    hal_nixietube_mode_set(HAL_NIXIETUBE_DISPLAY_FLASH_TYPE_RIGHT_AREA);
    IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_PERIOD_START();
    iot_app_data_display_lux_value_flag = 0;
    iot_app_data_display_threshold_value_flag = 0;
}

void iot_app_menu_item_end_cb_exit(void *item)
{
    /*
     * 计数模式开启时，不恢复主页显示，
     * 防止退出菜单时主页抢先显示一帧。
     */
    if (iot_app_data_stg_disp_acct_flag)
    {
        iot_app_data_display_lux_value_flag = 0;
        iot_app_data_display_threshold_value_flag = 0;
    }
    else
    {
        iot_app_data_display_lux_value_flag = 1;
        iot_app_data_display_threshold_value_flag = 1;
    }

    iot_app_display_nixietube_flash_stop();
}

static void iot_app_display_sta_function_show_state(void)
{
    if (iot_app_optical_sta_function_is_enabled())
    {
        hal_nixietube_string_by_area(1, 0, "  on");
    }
    else
    {
        hal_nixietube_string_by_area(1, 0, " off");
    }
}

void iot_app_menu_item_sta_function_cb_enter(void *item)
{
    iot_app_menu_item_t *menu_item = (iot_app_menu_item_t *)item;

    /* 先写入完整 8 位菜单文本，再用右四位覆盖显示开关状态。 */
    hal_nixietube_string(menu_item->text);
    iot_app_display_sta_function_show_state();

    /* 菜单显示期间禁止主页 Lux/阈值刷新覆盖本菜单。 */
    iot_app_data_display_lux_value_flag = 0U;
    iot_app_data_display_threshold_value_flag = 0U;

    /* 右四位闪烁，提示当前项目可以修改。 */
    hal_nixietube_mode_set(HAL_NIXIETUBE_DISPLAY_FLASH_TYPE_RIGHT_AREA);
    IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_PERIOD_START();
}

void iot_app_menu_item_sta_function_cb_exit(void *item)
{
    (void)item;
    iot_app_display_nixietube_flash_stop();
}

void iot_app_menu_item_sta_function_cb_click_key(void *item,uint8_t keys)
{
    bool sta_enable;

    (void)item;


    /*
     * 左右键都作为切换键
     */
    if (keys & (HAL_KEY_LEFT_ADD | HAL_KEY_RIGHT_SUB))
    {

        /*
         * 读取当前STA状态
         *
         * ON  -> OFF
         * OFF -> ON
         */
        sta_enable = iot_app_optical_sta_function_is_enabled();


        if (sta_enable)
        {
            /*
             * 当前STA开启
             * 关闭STA：
             *  - 停止STA运行
             *  - 关闭映射
             *  - 恢复进入STA前ATT
             */
            iot_app_optical_sta_function_enable(false);
        }
        else
        {
            /*
             * 当前STA关闭
             * 开启STA：
             *  - 建立baseline
             *  - 允许PRESET启动STA
             */
            iot_app_optical_sta_function_enable(true);
        }


        /*
         * 更新显示
         */
        iot_app_display_sta_function_show_state();
    }
}
void iot_app_menu_item_set_sta_cb_enter(void *item)
{
    iot_app_menu_item_t *menu_item = (iot_app_menu_item_t*)item;
    hal_nixietube_string_by_area(0, 0, menu_item->text);
    iot_app_data_display_lux_value_flag = 0;
    iot_app_display_hold_key_set_value_stage_index = 0;

    iot_app_display_event_set_value = IOT_APP_DISPLAY_EVENT_SET_VALUE_SET_STA;
    IOT_APP_DISPLAY_EVENT_SET_VALUE_PERIOD_START();

}

void iot_app_menu_item_set_sta_cb_exit(void *item)
{
    iot_app_display_nixietube_flash_stop();
    IOT_APP_DISPLAY_EVENT_SET_VALUE_STOP();
    iot_app_display_event_set_value = IOT_APP_DISPLAY_EVENT_SET_VALUE_NORMAL;
}

void iot_app_menu_item_set_sta_cb_click_key(void *item, uint8_t keys)
{
    if (keys & HAL_KEY_LEFT_ADD)
    {
        if (++iot_app_data_optical_current_sta > 9999)
        {
            iot_app_data_optical_current_sta = 9999;
        }
        
        // 记录sta
        iot_app_data_flash_store();
    }

    else if (keys & HAL_KEY_RIGHT_SUB)
    {
        if (iot_app_data_optical_current_sta > 10)
        {
            iot_app_data_optical_current_sta--;
        }
        else
        {
            iot_app_data_optical_current_sta = 10;
        }

        // 记录sta
        iot_app_data_flash_store();
    }
}

void iot_app_menu_item_set_sta_cb_hold_key(void *item, uint8_t keys, uint16_t *hold_count, uint32 poll_time)
{
    iot_app_display_hold_key_set_value_calculate_stage(keys, hold_count, poll_time);
}

void iot_app_menu_item_set_sta_cb_release_key(void *item, uint8_t keys)
{
    if (keys & (HAL_KEY_LEFT_ADD|HAL_KEY_RIGHT_SUB))
    {
        iot_app_display_hold_key_set_value_stage_index = 0;
        iot_app_data_flash_store();
    }
}

void iot_app_menu_item_set_att_cb_enter(void *item)
{
//    iot_app_menu_item_t *menu_item = (iot_app_menu_item_t*)item;

//    hal_nixietube_string_by_area(0, 0, menu_item->text);
//    
//    iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_SET_ATT;
//    IOT_APP_DISPLAY_EVENT_FUNCTION_PERIOD_START();

//    iot_app_data_display_lux_value_flag = 0;
        iot_app_menu_item_t *menu_item =
            (iot_app_menu_item_t *)item;

        /*
         * 左侧默认显示 ATT。
         */
        hal_nixietube_string_by_area(
            0,
            0,
            menu_item->text);

        /*
         * 右侧继续显示实时光强。
         */
        iot_app_data_display_lux_value_flag = 1;

        /*
         * 清除 ATT 临时数值显示状态。
         */
        iot_app_display_att_value_show_tick = 0;

        /*
         * 使用原 FUNCTION 500ms 周期，
         * 负责 ATT 数值显示 1 秒后恢复字符。
         */
        iot_app_display_event_function_state =
            IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_SET_ATT;

        IOT_APP_DISPLAY_EVENT_FUNCTION_PERIOD_START();
    
}

void iot_app_menu_item_set_att_cb_exit(void *item)
{
    iot_app_display_nixietube_flash_stop();
    IOT_APP_DISPLAY_EVENT_FUNCTION_STOP();
    iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_NORMAL;
}

void iot_app_menu_item_set_att_cb_release_key(void *item, uint8_t keys)
{
    iot_app_data_flash_store();
}
void iot_app_menu_item_set_att_cb_click_key(void *item, uint8_t keys)
{
    (void)item;

    if (keys & HAL_KEY_LEFT_ADD)
    {
        /* 手动 ATT 改变后，当前模式旧 STA 参考点不再有效。 */
        iot_app_optical_sta_clear_current_mode();

        if (++iot_app_data_optical_current_att > 100)
        {
            iot_app_data_optical_current_att = 100;
        }

        iot_app_data_optical_auto_adjust_att =
            iot_app_data_optical_current_att;

        iot_app_data_flash_store();
        iot_app_display_key_count++;
        
        /*
         * 左侧临时显示 ATT 数值 1 秒。
         */
        iot_app_display_att_value_show();
    }
    else if (keys & HAL_KEY_RIGHT_SUB)
    {
        iot_app_optical_sta_clear_current_mode();

        if (iot_app_data_optical_current_att > 0)
        {
            iot_app_data_optical_current_att--;
        }
        else
        {
            iot_app_data_optical_current_att = 0;
        }

        iot_app_data_optical_auto_adjust_att =
            iot_app_data_optical_current_att;

        iot_app_data_flash_store();
        
         /*
         * 左侧临时显示 ATT 数值 1 秒。
         */
        iot_app_display_att_value_show();
    }
}

void iot_app_menu_item_set_att_cb_hold_key(void *item,
                                           uint8_t keys,
                                           uint16_t *hold_count,
                                           uint32 poll_time)
{
    (void)item;

    if ((keys & HAL_KEY_LEFT_ADD) &&
        hold_count[HAL_KEY_LEFT_ADD_INDEX] >= (1000U / poll_time))
    {
        if ((hold_count[HAL_KEY_LEFT_ADD_INDEX] %
             (200U / poll_time)) == 0U)
        {
            iot_app_optical_sta_clear_current_mode();

            if (++iot_app_data_optical_current_att >= 100)
            {
                iot_app_data_optical_current_att = 100;
            }

            iot_app_data_optical_auto_adjust_att =
                iot_app_data_optical_current_att;
                
            /*
             * 左侧临时显示 ATT 数值 1 秒。
             */
            iot_app_display_att_value_show();
        }
    }
    else if ((keys & HAL_KEY_RIGHT_SUB) &&
             hold_count[HAL_KEY_RIGHT_SUB_INDEX] >=
             (1000U / poll_time))
    {
        if ((hold_count[HAL_KEY_RIGHT_SUB_INDEX] %
             (200U / poll_time)) == 0U)
        {
            iot_app_optical_sta_clear_current_mode();

            if (iot_app_data_optical_current_att > 1)
            {
                iot_app_data_optical_current_att--;
            }
            else
            {
                iot_app_data_optical_current_att = 0;
            }

            iot_app_data_optical_auto_adjust_att =
                iot_app_data_optical_current_att;
                
            /*
             * 左侧临时显示 ATT 数值 1 秒。
             */
            iot_app_display_att_value_show();
        }
    }
}


void iot_app_menu_item_setting_power_child_cb_click_key(void *item, uint8_t keys)
{
    if (keys & (HAL_KEY_LEFT_ADD|HAL_KEY_RIGHT_SUB))
    {
        // 记录功率设置
        iot_app_data_flash_store();
    }
}

void iot_app_menu_item_root_cb_hold_key(void *item, uint8_t keys, uint16_t *hold_count, uint32 poll_time)
{
    if ((keys & HAL_KEY_MODE) && hold_count[HAL_KEY_MODE_INDEX] >= (1000/poll_time))
    {
        //-- 长按超过3秒
        
        // 从根菜单进入基础设菜单
        iot_app_menu_enter_child_menu();
        // 从基础设置进入二级设置项
        iot_app_menu_enter_child_menu();
        // 二级设置项进入三级设置项
        iot_app_menu_enter_child_menu();
    }
}

void iot_app_menu_item_level_4_cb_click_key(void *item, uint8_t keys)
{
    if(keys & HAL_KEY_MODE)
    {
        if((iot_app_display_menu_current_count+1)<iot_app_menu.current->parent->children_count)
        {
            iot_app_display_menu_current_count++;
            iot_app_menu_switch_next();
        }
        else
        {
            iot_app_display_menu_current_count = 0;
            iot_app_menu_designative_menu(iot_app_menu_item_setting_end);
        }
    }
    if (keys & (HAL_KEY_RIGHT_SUB|HAL_KEY_LEFT_ADD))
    {
        if (iot_app_menu.current->parent == iot_app_menu_item_stg_disp)
        {
            //改变当前状态位
            iot_app_display_stg_disp_flag = !iot_app_display_stg_disp_flag;
            if (iot_app_menu.current == iot_app_menu_item_stg_disp_rev)
            {
                iot_app_data_stg_disp_rev_flag = iot_app_display_stg_disp_flag;
                iot_app_data_flash_store();
            }
            if( iot_app_menu.current == iot_app_menu_item_stg_disp_acct)
            {
                iot_app_data_stg_disp_acct_flag = iot_app_display_stg_disp_flag;
                if (iot_app_data_stg_disp_acct_flag)
                {
                    IOT_APP_DISPLAY_EVENT_ACCT_FUNCTION_PERIOD_START();
                }
                else
                {
                    //清空计算值
                    iot_app_data_optical_stg_disp_acct_count = 0;
                    IOT_APP_DISPLAY_EVENT_ACCT_FUNCTION_STOP();
                }
                iot_app_data_flash_store();
            }
            if (iot_app_display_stg_disp_flag)
            {
                hal_nixietube_string_by_area(1,0,"  on");
            }
            else
            {
                hal_nixietube_string_by_area(1,0," off");
            }
            hal_nixietube_mode_set(HAL_NIXIETUBE_DISPLAY_FLASH_TYPE_RIGHT_AREA);
            IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_PERIOD_START();
        }

        if (iot_app_menu.current->parent == iot_app_menu_item_stg_fun)
        {
            iot_app_display_stg_fun_dtec_flag = !iot_app_display_stg_fun_dtec_flag;

            iot_app_data_stg_fun_dtec_flag = iot_app_display_stg_fun_dtec_flag;
            iot_app_data_flash_store();

            if(iot_app_display_stg_fun_dtec_flag)
            {
                hal_nixietube_string_by_area(1,0,"area");
            }
            else
            {
                hal_nixietube_string_by_area(1,0," std");
            }
            hal_nixietube_mode_set(HAL_NIXIETUBE_DISPLAY_FLASH_TYPE_RIGHT_AREA);
            IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_PERIOD_START();
        }

    }
}

void iot_app_menu_item_level_3_cb_click_key(void *item, uint8_t keys)
{
    uint8_t enter_child_menu_flag = 0;
    if (keys & HAL_KEY_MODE)
    {
        if (iot_app_menu.current->children_count)
        {
            iot_app_display_menu_current_count = 0;
            iot_app_menu_enter_child_menu();
            enter_child_menu_flag = 1;
        }
        else
        {
            if(iot_app_menu.current->parent == iot_app_menu_item_setting_three)
            {
                iot_app_menu_return_parent_menu(false);
            }
            else
            {
                // 返回父菜单二级设置项
                iot_app_menu_return_parent_menu(true);
            }
        }
    }

    if ((keys & HAL_KEY_MODE) && !enter_child_menu_flag)
    {
        // 切换同级菜单
        iot_app_menu_switch_next();
    }
    if (iot_app_data_optical_mega_lock_flag && (iot_app_menu.current->parent == iot_app_menu_item_setting_power))
    {
        return ;
    }
    if (keys & HAL_KEY_LEFT_ADD)
    {
        // 切换同级菜单
        iot_app_menu_switch_prev();
    }
    else if (keys & HAL_KEY_RIGHT_SUB)
//    else if ((keys & HAL_KEY_RIGHT_SUB) || ((keys & HAL_KEY_MODE) && !enter_child_menu_flag))
    {
        // 切换同级菜单
        iot_app_menu_switch_next();
    }
}

void iot_app_menu_item_level_2_cb_click_key(void *item, uint8_t keys)
{
    if (keys & HAL_KEY_MODE)
    {
        // 下一个同级菜单
        iot_app_menu_switch_next();
    }

    if (keys & (HAL_KEY_LEFT_ADD|HAL_KEY_RIGHT_SUB|HAL_KEY_MODE))
    {
        // 二级设置项进入三级设置项
        iot_app_menu_enter_child_menu();
    }
}

void iot_app_menu_item_level_1_cb_click_key(void *item, uint8_t keys)
{
    if (!(keys & HAL_KEY_MODE))
    {
        return;
    }
    
    // 下一个同级菜单
    iot_app_menu_switch_next();
    
    // 从基础设置进入二级设置项
    iot_app_menu_enter_child_menu();
    
    // 二级设置项进入三级设置项
    iot_app_menu_enter_child_menu();
}


void iot_app_menu_item_normal_cb_enter(void *item)
{
    iot_app_menu_item_t *menu_item = (iot_app_menu_item_t*)item;
    if (iot_app_menu.current->parent == iot_app_menu_item_setting_power)
    {
        if(iot_app_data_optical_mega_lock_flag)                                     // 判断是否锁定MEGA
        {
            hal_nixietube_string(IOT_APP_MENU_ITEM_TEXT_STRING_MODE_MEGA_LOC);
            iot_app_data_optical_current_mode = IOT_APP_OPTICAL_MODE_MEGA;          // 任何模式都改为MEGA
            hal_nixietube_mode_set(HAL_NIXIETUBE_DISPLAY_FLASH_TYPE_NONE);          // 不闪烁
            iot_app_data_display_threshold_value_flag = 0;
            iot_app_data_display_lux_value_flag = 0;
        }
        else
        {
            iot_app_data_display_lux_value_flag = 1;
            hal_nixietube_string_by_area(0, 0, menu_item->text);
            iot_app_data_optical_current_mode = menu_item->mode;
            hal_nixietube_mode_set(HAL_NIXIETUBE_DISPLAY_FLASH_TYPE_LEFT_AREA);
        }
        IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_PERIOD_START();
    }
    
    #ifdef _IOT_APP_OPTICAL_H
       iot_app_optical_set_mode(0, iot_app_data_optical_current_mode);
    #endif
    
}

void iot_app_menu_item_normal_cb_exit(void *item)
{
    iot_app_display_nixietube_flash_stop();
}

void iot_app_menu_item_normal_cb_click_key(void *item, uint8_t keys)
{
    
}

void iot_app_menu_item_normal_cb_hold_key(void *item, uint8_t keys, uint16_t *hold_count, uint32 poll_time)
{
    
}

// 阈值快速变化相关设置
uint8_t iot_app_display_function_threshold_value(uint8_t cur_keys, uint8_t click_keys, uint8_t hold_keys, uint8_t release_keys, uint32_t poll_time_milliseconds)
{
    if (iot_app_display_stg_fun_dtec_flag)
    {
        return 1;
    }
    if (cur_keys & (HAL_KEY_MODE|HAL_KEY_SET))
    {
        return 1;
    }
    
    // 正常速度改变阈值
    if (click_keys)
    {
        if (click_keys & HAL_KEY_LEFT_ADD)
        {
            if (++iot_app_data_optical_lux_threshold_value > IOT_APP_DATA_OPTICAL_LUX_THRESHOLD_MAX_VALUE)
            {
                iot_app_data_optical_lux_threshold_value = IOT_APP_DATA_OPTICAL_LUX_THRESHOLD_MAX_VALUE;
            }

            iot_app_data_flash_store();
        }
        else if (click_keys & HAL_KEY_RIGHT_SUB)
        {
            if (iot_app_data_optical_lux_threshold_value > 0)
            {
                iot_app_data_optical_lux_threshold_value--;
            }

            iot_app_data_flash_store();
        }
        
        return 1;
    }

    // 长按变速改变阈值
    if (hold_keys & (HAL_KEY_LEFT_ADD|HAL_KEY_RIGHT_SUB))
    {
        if (!IOT_APP_DISPLAY_EVENT_SET_VALUE_IS_ACTIVE())
        {
            //== 主页长按设定值前，必须先清掉菜单残留的左右区闪烁状态
            iot_app_display_nixietube_flash_stop();

            //== 主页显示应该恢复左右区正常刷新
            iot_app_data_display_lux_value_flag = 1;
            iot_app_data_display_threshold_value_flag = 1;
        
            iot_app_display_event_set_value = IOT_APP_DISPLAY_EVENT_SET_VALUE_SET_THRESHOLD;
            IOT_APP_DISPLAY_EVENT_SET_VALUE_PERIOD_START();
        }

        //-- 调用此函数算长按阶段状态
        iot_app_display_hold_key_set_value_calculate_stage(hold_keys, hal_key_press_time_count, poll_time_milliseconds);
        
        return 1;
    }

    if (release_keys & (HAL_KEY_LEFT_ADD|HAL_KEY_RIGHT_SUB))
    {
        iot_app_display_hold_key_set_value_stage_index = 0;
        IOT_APP_DISPLAY_EVENT_SET_VALUE_STOP();
        iot_app_display_event_set_value = IOT_APP_DISPLAY_EVENT_SET_VALUE_NORMAL;
        
         //== 释放后也强制恢复主页左右区显示
        iot_app_display_nixietube_flash_stop();
        iot_app_data_display_lux_value_flag = 1;
        iot_app_data_display_threshold_value_flag = 1;
		
		iot_app_data_flash_store();
        
        return 1;
    }
    
    return 0;
}

// 输出模式相关设置
uint8_t iot_app_display_function_set_outmode(uint8_t cur_keys, uint8_t click_keys)
{
    // 进入或退出输出模式
    if ((click_keys & HAL_KEY_MODE) && !(cur_keys & (HAL_KEY_RIGHT_SUB|HAL_KEY_LEFT_ADD|HAL_KEY_SET)))
    {
        if (iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_NORMAL)
        {
            // 进入输出模式设置
            iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_SET_OUTPUT_STATE;
            iot_app_data_display_threshold_value_flag = 0;
            iot_app_data_display_lux_value_flag = 0;
            iot_app_display_reset_return_count = 6;//-- 输出模式闪烁次数
            iot_app_display_out_mode_flash_state = 0;

            iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_OUTMODE;
            IOT_APP_DISPLAY_EVENT_FUNCTION_PERIOD_START();// 启动输出模式切换事件
            
            if (!iot_app_data_output_mode)
            {
                hal_nixietube_string("L-on    ");
            }
            else
            {
                hal_nixietube_string("    D-on");
            }
        }
        else
        {
            // 退出输出模式设置
            iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_NORMAL;
            iot_app_data_display_threshold_value_flag = 1;
            iot_app_data_display_lux_value_flag = 1;
            IOT_APP_DISPLAY_EVENT_FUNCTION_STOP();
            iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_NORMAL;
            //setkeymodechoice = 1;// set恢复校准功能
        }
    }

    if (iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_SET_OUTPUT_STATE)
    {
        //-- 当前为设置输出模式
        if ((click_keys & (HAL_KEY_LEFT_ADD|HAL_KEY_RIGHT_SUB)) &&
            !(cur_keys & (HAL_KEY_PRESET|HAL_KEY_MODE|HAL_KEY_SET)))
        {
            iot_app_display_reset_return_count = 6;

            // 切换输出模式：0 入光输出，1 遮光输出
            iot_app_data_output_mode ^= 1U;

            /*
             * 新增：
             * 当前检测逻辑状态不变，只立即重算物理输出极性。
             *
             * 例如当前已经满足输出条件：
             * 入光输出 -> 遮光输出时，NPN 应立刻关闭；
             * 遮光输出 -> 入光输出时，NPN 应立刻导通。
             */
            iot_app_optical_output_mode_apply_now();

            // 记录输出模式
            iot_app_data_flash_store();

            // 显示新的输出模式
            if(!iot_app_data_output_mode)
            {
                hal_nixietube_string("L-on    ");
            }
            else
            {
                hal_nixietube_string("    D-on");
            }
        }

        return 1;
    }
    else
    {
        return 0;
    }
}

// set和auto模式相关设置
uint8_t iot_app_display_function_auto_set_threshold(uint8_t cur_keys, uint8_t click_keys, uint8_t hold_keys, uint8_t release_keys, uint32_t poll_time_milliseconds)
{
     uint8_t threshold_result_ready = 0U;

    if (click_keys & HAL_KEY_SET)      //== 短按
    {
        iot_app_display_set_threshold_mode = 0;
        
        iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_SET_AUTO;
    }
    
    if ((hold_keys & HAL_KEY_SET) &&     //== 长按3s
        (hal_key_press_time_count[HAL_KEY_SET_INDEX] >= (3000/poll_time_milliseconds)) &&
        !(cur_keys & (HAL_KEY_MODE|HAL_KEY_RIGHT_SUB|HAL_KEY_LEFT_ADD))&&
        !iot_app_display_set_threshold_start_flag)
    {
        uint16_t current_lux;

        current_lux = iot_app_data_optical_current_lux;


        //-- set按键长按3秒以上，进入自动校准功能
        iot_app_data_display_threshold_value_flag = 0; // 禁用阈值更新

         /*
         * 以AUTO启动瞬间的真实光强初始化最值。
         * 后续由iot_app_display_poll()继续扩展范围。
         */
        iot_app_display_auto_set_threshold_max_value =
            current_lux;

        iot_app_display_auto_set_threshold_min_value =
            current_lux;
            
        // 默认自动校准
        iot_app_display_set_threshold_mode = 1;    //== 自动模式
        
        iot_app_data_display_lux_value_flag = 1;    //== 允许右侧显示当前光强

        iot_app_display_set_threshold_start_flag = 1;      //== 开始自动设置
        
        iot_app_display_auto_set_threshold_display_value_flag = 0;         //== 显示结果清零标准

        iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_SET_AUTO;

        if (!IOT_APP_DISPLAY_EVENT_FUNCTION_IS_ACTIVE())        //== 如果存在自动设置事件
        {
            hal_nixietube_string_by_area(0, 0, " set");
            iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_AUTO_SET_THRESHOLD;
            IOT_APP_DISPLAY_EVENT_FUNCTION_PERIOD_START();
        }
    }

    if (iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_SET_AUTO)
    {
        if (release_keys & HAL_KEY_SET)
        {
            if (iot_app_display_set_threshold_mode)
            {
//                if(iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_SET_AUTO)
//                {
//                    //-- 自动设置阈值，松手时显示阈值，不松手时显示"AUTO"
//                    iot_app_display_auto_set_threshold_display_value_flag = 1;
//                }
                 if (iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_SET_AUTO)
                    {
                        /*
                         * 松开按键时再补采一次当前光强，
                         * 防止最后一个状态刚稳定但尚未被轮询函数采到。
                         */
                        iot_app_display_poll();

                        /*
                         * 立即停止自动采样并冻结结果。
                         *
                         * 原程序在结果闪烁结束时才清除此标志，
                         * 导致松手后移动工件仍会继续修改最大值、
                         * 最小值和最终阈值。
                         */
                        iot_app_display_set_threshold_start_flag = 0U;

                        /*
                         * 显示已经冻结的最终中值。
                         */
                        iot_app_display_auto_set_threshold_display_value_flag = 1U;
                        
                        /*
                         * AUTO 已经产生有效结果。
                         *
                         * mode可能为：
                         * 1 = 最大最小中点
                         * 2 = 当前值上浮7%
                         *
                         * 两种情况都属于有效AUTO结果。
                         */
                        threshold_result_ready = 1U;
                    }
            }
            else
            {
                //-- 手动设置阈值
                iot_app_data_display_threshold_value_flag = 0; // 禁用阈值更新

                iot_app_display_manual_set_threshold_buf[iot_app_display_manual_set_threshold_buf_index++] = iot_app_data_optical_current_lux;

                if (iot_app_display_manual_set_threshold_buf_index == 1)
                {
                    hal_nixietube_string_by_area(0, 0, " set"); // 显示"set"
                }
                else if (iot_app_display_manual_set_threshold_buf_index >= 2)
                {
                    // 计算阈值（两次设置的平均值）
                    iot_app_data_optical_lux_threshold_value = (iot_app_display_manual_set_threshold_buf[0] + iot_app_display_manual_set_threshold_buf[1]) / 2;

                    // 检查两次设置是否接近
                    if (abs(iot_app_display_manual_set_threshold_buf[0] - iot_app_display_manual_set_threshold_buf[1]) < 30) 
                    {
                        iot_app_data_display_lux_value_flag = 0;
                        iot_app_display_manual_set_threshold_value_nearly_flag = 1;
                    } 
                    else 
                    {
                        iot_app_display_manual_set_threshold_value_nearly_flag = 0;
                    }

                    iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_MANUAL_SET_THRESHOLD;
                    IOT_APP_DISPLAY_EVENT_FUNCTION_PERIOD_START();

                    iot_app_display_manual_set_threshold_flash_count = 6;

                    //iot_app_data_flash_store();
                    
                    threshold_result_ready = 1U;
                }
            }
            /*
             * ==========================================================
             * 区域检测模式同步
             * ==========================================================
             *
             * 只有真正产生新的SET/AUTO结果以后才允许修改区域限值。
             *
             * 因此：
             *
             * 第一次两点SET：
             *     threshold_result_ready = 0
             *     不修改Hi/Lo
             *
             * 第二次两点SET：
             *     threshold_result_ready = 1
             *     修改当前Hi/Lo
             *
             * AUTO完成：
             *     threshold_result_ready = 1
             *     修改当前Hi/Lo
             */
            // 当开启区域检测模式时，将设定值赋给当前选择的限值
            if (iot_app_display_stg_fun_dtec_flag &&
                threshold_result_ready)
            {
                if (!iot_app_display_area_detection_value_target)
                {
                    iot_app_display_area_detection_high_value = iot_app_data_optical_lux_threshold_value;
                }
                else
                {
                    iot_app_display_area_detection_low_value = iot_app_data_optical_lux_threshold_value;
                }
                // 如果修改后的两个限值出现数值大小相反时，自动对调
                if (iot_app_display_area_detection_high_value < iot_app_display_area_detection_low_value)
                {
                    uint16_t temp = 0;
                    temp = iot_app_display_area_detection_low_value;
                    iot_app_display_area_detection_low_value = iot_app_display_area_detection_high_value;
                    iot_app_display_area_detection_high_value = temp;
                    
                    /*
                     * 与区域检测手动调节逻辑保持一致。
                     *
                     * 交换Hi/Lo之后同时切换当前选择目标，
                     * 保证刚设置的那个值仍然是当前选中的限值。
                     */
                    iot_app_display_area_detection_value_target =
                        !iot_app_display_area_detection_value_target;
                }
                
                /*
                 * ★关键修改2
                 *
                 * display层同步到真正的数据层。
                 *
                 * 原代码缺少这里，
                 * 所以回NORMAL后会重新被旧data值覆盖。
                 */
                iot_app_data_area_detection_high_value =
                    iot_app_display_area_detection_high_value;

                iot_app_data_area_detection_low_value =
                    iot_app_display_area_detection_low_value;


                /*
                 * 当前区域显示值同步一下。
                 */
                if (!iot_app_display_area_detection_value_target)
                {
                    iot_app_display_area_detection_value =
                        iot_app_display_area_detection_high_value;
                }
                else
                {
                    iot_app_display_area_detection_value =
                        iot_app_display_area_detection_low_value;
                }
            }

             /*
             * ==========================================================
             * Flash保存
             * ==========================================================
             *
             * 两点SET原代码就在第二点完成时立即保存。
             *
             * 现在把保存移动到区域数据同步之后，
             * 这样一次Flash写入同时保存：
             *
             * threshold
             * area high
             * area low
             *
             * 避免先保存threshold，
             * 然后为了area再写一次Flash。
             */
            if ((!iot_app_display_set_threshold_mode) &&
                threshold_result_ready)
            {
                iot_app_data_flash_store();
            }

            /*
             * AUTO这里不额外调用flash_store。
             *
             * 因为你原来的AUTO显示结束位置已经有：
             *
             * iot_app_data_flash_store();
             *
             * 到时候会把AUTO阈值以及刚同步的区域Hi/Lo
             * 一起写入Flash。
             *
             * 避免AUTO一次操作重复擦写Flash。
             */
             
        }

        return 1;
    }

    return 0;
}

//== 显示 ATT 数值
static void iot_app_display_att_value_show(void)
{
    char str[20];

    /*
     * 将当前 ATT 转成显示字符串。
     */
    iot_app_data_to_display_string(
        iot_app_data_optical_current_att,
        str);

    /*
     * 左侧显示 ATT 当前设定值。
     */
    hal_nixietube_string_by_area(
        0,
        0,
        str);

    /*
     * FUNCTION 周期 500ms，
     * 2 次约等于 1 秒。
     *
     * 每次按键都会重新计时。
     */
    iot_app_display_att_value_show_tick = 2;
}
// 菜单相关设置
uint8_t iot_app_display_function_menu(uint8_t cur_keys, uint8_t click_keys, uint8_t hold_keys, uint8_t release_keys, uint32_t poll_time_milliseconds)
{
    if (iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_NORMAL)
    {
        //-- 非菜单模式，判断是否进入菜单模式
        if ((hold_keys & HAL_KEY_MODE) && 
            (hal_key_press_time_count[HAL_KEY_MODE_INDEX] >= (1000/poll_time_milliseconds)) &&
            !(cur_keys & (HAL_KEY_RIGHT_SUB|HAL_KEY_LEFT_ADD|HAL_KEY_SET)))
        {
            // MODE按键长按3秒，进入基础设置
            iot_app_menu_start();
            iot_app_data_display_threshold_value_flag = 0;
            iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_MENU;
            
            return 1;
        }
    }

    if (iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_MENU)
    {
        if (click_keys)
        {
            if (iot_app_menu.current->cb_click_keys_1)
            {
                iot_app_menu.current->cb_click_keys_1(iot_app_menu.current, click_keys);
            }

            if (iot_app_menu.current->cb_click_keys_2)
            {
                iot_app_menu.current->cb_click_keys_2(iot_app_menu.current, click_keys);
            }
        }

        if (hold_keys)
        {
            if (iot_app_menu.current->cb_hold_keys != NULL)
            {
                iot_app_menu.current->cb_hold_keys(iot_app_menu.current, hold_keys, hal_key_press_time_count, poll_time_milliseconds);
            }
        }

        if (release_keys)
        {
            if (iot_app_menu.current->cb_release_keys != NULL)
            {
                iot_app_menu.current->cb_release_keys(iot_app_menu.current, release_keys);
            }
        }

        return 1;
    }
    else
    {
        return 0;
    }
}

/***********************************************************************************************************************
 * @brief  恢复出厂时关闭计数模式
 * @note   必须同时清除：
 *         1. 计数模式使能状态；
 *         2. 当前累计计数值；
 *         3. 菜单显示缓存；
 *         4. 计数显示周期定时事件。
 ***********************************************************************************************************************/
static void iot_app_display_factory_reset_close_acct_mode(void)
{
    /*
     * 先关闭计数使能。
     *
     * 光学处理中的计数累加以该标志为条件，
     * 清零后即使后续仍有触发，也不会继续累加。
     */
    iot_app_data_stg_disp_acct_flag = IOT_APP_DATA_DEFAULT_STG_DISPLAY_ACCT;

    /*
     * 恢复出厂后计数值必须归零。
     */
    iot_app_data_optical_stg_disp_acct_count = 0U;

    /*
     * 清除菜单内的计数模式缓存。
     *
     * 否则运行数据已经关闭，但再次进入菜单时，
     * 仍可能显示上一次残留的 ON 状态。
     */
    iot_app_display_stg_disp_flag = IOT_APP_DATA_DEFAULT_STG_DISPLAY_ACCT;

    /*
     * 停止计数显示/处理周期事件。
     *
     * 这是本次问题的关键：只清 Flash 或数据变量，
     * 已启动的 OSAL 周期定时器不会自动停止。
     */
    IOT_APP_DISPLAY_EVENT_ACCT_FUNCTION_STOP();
}

// 恢复出厂模式相关设置
uint8_t iot_app_display_function_set_default(uint8_t cur_keys, uint8_t click_keys, uint8_t hold_keys, uint8_t release_keys, uint32_t poll_time_milliseconds)
{
        // 判断是否进入恢复出厂模式
    if (((hold_keys & (HAL_KEY_PRESET|HAL_KEY_SET)) == (HAL_KEY_PRESET|HAL_KEY_SET)) && 
        (hal_key_press_time_count[HAL_KEY_PRESET_INDEX] >= (3000/poll_time_milliseconds)) &&
        (hal_key_press_time_count[HAL_KEY_PRESET_INDEX] <= (5000/poll_time_milliseconds)) &&
        (hal_key_press_time_count[HAL_KEY_SET_INDEX]  >= (3000/poll_time_milliseconds)) &&
        !(cur_keys & (HAL_KEY_MODE|HAL_KEY_RIGHT_SUB|HAL_KEY_LEFT_ADD)))
    {
        //-- 两个按键同时按下超3秒，进入恢复出厂设置显示
        iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_SET_DEFAULT;

        iot_app_display_set_threshold_start_flag = 0;
        iot_app_display_auto_set_threshold_display_value_flag = 0;

        iot_app_data_display_lux_value_flag = 0 ;

        iot_app_data_display_threshold_value_flag = 0; 

        hal_nixietube_string_by_area(0, 0, " rSt");
        hal_nixietube_string_by_area(1, 0, "    ");

        if (iot_app_display_set_default_flag)
        {
            hal_nixietube_string_by_area(1, 0, "  ok");
        }
        else
        {
            hal_nixietube_string_by_area(1, 0, "  no");
        }

        iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_SET_DEFAULT;
        IOT_APP_DISPLAY_EVENT_FUNCTION_PERIOD_START();

    }
    
    if (iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_SET_DEFAULT)
    {
        //-- 进入了恢复出厂模式
        // ADD/SUB按键
        if (click_keys & (HAL_KEY_LEFT_ADD | HAL_KEY_RIGHT_SUB))
        {
            //-- 任一个按下
            iot_app_display_set_default_flag ^= 1;
        }
        
        // mode按键
        if (click_keys & HAL_KEY_MODE)
        {

            if (iot_app_display_set_default_flag)
            {
               /*
                * 新增：
                * 先关闭当前运行中的计数模式与计数定时事件。
                */
                iot_app_display_factory_reset_close_acct_mode();
            
                iot_app_display_set_default_flag = 0; 

                iot_app_data_flash_erase();
                iot_app_data_flash_restore();
                
                #ifdef _IOT_APP_OPTICAL_H
                iot_app_optical_peak_factory_reset();
                #endif

                // 恢复出厂设置后检测SEL是否拨到M，检测是否锁定MEGA
                if (HAL_KEY6_READ() == SET)
                {
                    iot_app_data_optical_mega_lock_flag = 1;
                    iot_app_data_optical_current_mode = IOT_APP_OPTICAL_MODE_MEGA;
                    iot_app_data_optical_current_mode_record = IOT_APP_OPTICAL_MODE_HIGH_SPEED;
                }
                #ifdef _IOT_APP_OPTICAL_H
                iot_app_optical_set_mode(0, iot_app_data_optical_current_mode);
                #endif 

                iot_app_display_area_detection_value_target = 0;

            }
            iot_app_data_display_lux_value_flag = 1 ;
            iot_app_data_display_threshold_value_flag = 1; 

            IOT_APP_DISPLAY_EVENT_FUNCTION_STOP();
            iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_NORMAL;

            //-- 关闭菜单和切换iot_app_data_system_state为normal必须要成对出现
            iot_app_menu_stop();                                //关闭菜单
            iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_NORMAL;
        }
        
        return 1;
    }
    else
    {
        return 0;
    }
}

// 锁定和解除MEGA相关设置
void iot_app_display_function_mega(uint8_t click_keys)
{
    if (click_keys & HAL_KEY_SW6)
    {
        if (HAL_KEY6_READ() == SET)
        {
            if(iot_app_data_optical_mega_lock_flag == 0)	                                        //判断是否为进入锁定MEGA
            {
                iot_app_data_optical_current_mode_record = iot_app_data_optical_current_mode;       //记录锁定前状态
            }

            iot_app_data_optical_mega_lock_flag = 1;
            iot_app_data_optical_current_mode = IOT_APP_OPTICAL_MODE_MEGA;
        }
        else
        {

            if (iot_app_data_optical_mega_lock_flag == 1)                                            //判断是否为解除MEGA
            {
                iot_app_data_optical_current_mode = iot_app_data_optical_current_mode_record;        //返回锁定前状态
            }

            iot_app_data_optical_mega_lock_flag = 0;
        }
        iot_app_data_flash_store();

        #ifdef _IOT_APP_OPTICAL_H
            iot_app_optical_set_mode(0, iot_app_data_optical_current_mode);
        #endif 

        if (iot_app_menu_is_active())                                                               //如果现在处于功率模式选择界面的话直接修改界面
        {
            iot_app_menu_item_normal_cb_enter((void*)iot_app_menu.current);
        }
    }
}

// 开启和解除按键锁定相关设置
uint8_t iot_app_display_function_lock(uint8_t hold_keys,uint32_t poll_time_milliseconds)
{
    static uint8_t hold_flag = 0;

    // 判断开启或解除按键锁定状态
    if(
        // 同时按下MODE和+并保持3s以上
        (((hold_keys & (HAL_KEY_MODE|HAL_KEY_RIGHT_SUB)) == (HAL_KEY_MODE|HAL_KEY_RIGHT_SUB)) && 
        (hal_key_press_time_count[HAL_KEY_MODE_INDEX] >= (2500/poll_time_milliseconds)) && 
        (hal_key_press_time_count[HAL_KEY_RIGHT_SUB_INDEX] >= (2500/poll_time_milliseconds))) ||
        // 同时按下MODE和-并保持3s以上
        (((hold_keys & (HAL_KEY_MODE|HAL_KEY_LEFT_ADD)) == (HAL_KEY_MODE|HAL_KEY_LEFT_ADD)) && 
        (hal_key_press_time_count[HAL_KEY_MODE_INDEX] >= (2500/poll_time_milliseconds)) && 
        (hal_key_press_time_count[HAL_KEY_LEFT_ADD_INDEX] >= (2500/poll_time_milliseconds)))
        )
    {
        if (!hold_flag)
        {
            hold_flag = 1;

            iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_LOCK_KEY;
            IOT_APP_DISPLAY_EVENT_FUNCTION_PERIOD_START();

            if (iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_NORMAL)
            {
                iot_app_data_lock_key_flag = 1;
                iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_LOCK_KEY;
                iot_app_data_display_threshold_value_flag = 0;
            }
            else
            {
                iot_app_data_lock_key_flag = 0;
                iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_NORMAL;
                iot_app_data_display_threshold_value_flag = 1;
            }
            iot_app_data_flash_store();
	    }
	}
	else
	{
	    hold_flag = 0;
	}

    if (iot_app_data_lock_key_flag || iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_LOCK_KEY || hold_flag)
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

/**************************************************************************************************
 * 
 *                                         饱和消除相关START
 * 
 **************************************************************************************************/
uint8_t iot_app_display_function_peak_reduction(uint8_t cur_keys, uint8_t hold_keys, uint32_t poll_time_milliseconds)
{
    static uint8_t hold_flag = 0;
    
     if (iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_NORMAL)
    {
        if (((hold_keys & (HAL_KEY_SET | HAL_KEY_MODE)) == (HAL_KEY_SET | HAL_KEY_MODE)) && 
        (hal_key_press_time_count[HAL_KEY_SET_INDEX] >= 200/poll_time_milliseconds) &&
        (hal_key_press_time_count[HAL_KEY_MODE_INDEX] >= 200/poll_time_milliseconds) &&
        !(cur_keys & (HAL_KEY_RIGHT_SUB|HAL_KEY_LEFT_ADD)))
        {
            if (!hold_flag)
            {
                hold_flag = 1;
                 
                if(!iot_app_data_peak_reduction_flag)
                {
                    iot_app_data_peak_reduction_flag = 1;    //== 开启/关闭饱和消除功能flag
                    
                    #ifdef _IOT_APP_OPTICAL_H
                    iot_app_optical_peak_reduction_enable(iot_app_data_peak_reduction_flag);    //== 开启饱和消除功能的唯一入口，为了调用处于optical.c的饱和消除功能
                    #endif
                    
                    iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_PEAK_REDUCTION;       //== 进入饱和消除状态
                          
                    iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_PEAK_REDUCTION;   //== 打开显示动画
                    IOT_APP_DISPLAY_EVENT_FUNCTION_PERIOD_START();
                }
                else
                {
                    iot_app_data_peak_reduction_flag = 0;

                    iot_app_optical_peak_reduction_enable(iot_app_data_peak_reduction_flag);    //== 开启饱和消除功能的唯一入口，为了调用处于optical.c的饱和消除功能
                    
                    iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_PEAK_REDUCTION;       //== 进入饱和消除状态
                          
                    iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_PEAK_REDUCTION;   //== 打开显示动画
                    IOT_APP_DISPLAY_EVENT_FUNCTION_PERIOD_START();
                }
                
                
                    
                return 1;
            }
        }
        else
        {
            hold_flag = 0;
        }
    }
    
    if (iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_PEAK_REDUCTION)
    {
        return 1;
    }
    
    return 0;
}
/**************************************************************************************************
 * 
 *                                         饱和消除相关END
 * 
 **************************************************************************************************/
// 区域检测功能相关设置
uint8_t iot_app_display_function_area_detection_mode(uint8_t cur_keys, uint8_t click_keys, uint8_t hold_keys, uint8_t release_keys, uint32_t poll_time_milliseconds)
{
    iot_app_display_stg_fun_dtec_flag = iot_app_data_stg_fun_dtec_flag;
    // 如果没有开启区域检测功能时直接退出
    if (!iot_app_display_stg_fun_dtec_flag)
    {
        return 0;
    }

    // 当前界面为主界面时，按下加或减键进入显示
    if (iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_NORMAL)
    {
        iot_app_data_display_threshold_value_flag = 0;
        iot_app_display_area_detection_high_value = iot_app_data_area_detection_high_value;
        iot_app_display_area_detection_low_value = iot_app_data_area_detection_low_value;
        if (!iot_app_display_area_detection_value_target)
        {
            iot_app_display_area_detection_value = iot_app_display_area_detection_high_value;
        }
        else
        {
            iot_app_display_area_detection_value = iot_app_display_area_detection_low_value;
        }

        // 计数功能与区域检测同时开启时，避免同时抢占设定值区域
//        if (!iot_app_data_stg_disp_acct_flag)
        if (!IOT_APP_DISPLAY_EVENT_ACCT_FUNCTION_IS_ACTIVE())
        {
            hal_nixietube_digit_left(iot_app_display_area_detection_value);
        }
//        hal_nixietube_digit_left(iot_app_display_area_detection_value);

        if (click_keys & (HAL_KEY_RIGHT_SUB | HAL_KEY_LEFT_ADD))
        {
            iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_DETECTION_MODE;

            // 事件闪烁重置
            iot_app_display_reset_return_count = 0;
            iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_AREA_DETECTION;
            IOT_APP_DISPLAY_EVENT_FUNCTION_PERIOD_START();
            return 1;
        }
    }

    // 当前界面为区域检测限值显示界面时，按键执行限值切换和数值变化功能
    if (iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_DETECTION_MODE)
    {
        if (click_keys & (HAL_KEY_RIGHT_SUB | HAL_KEY_LEFT_ADD))
        {
            hal_nixietube_digit_left(iot_app_display_area_detection_value);
            IOT_APP_DISPLAY_EVENT_FUNCTION_STOP();

            if (click_keys & HAL_KEY_RIGHT_SUB)
            {
                if (iot_app_display_area_detection_value > 0)
                {
                    iot_app_display_area_detection_value --;
                }
            }
            else if (click_keys & HAL_KEY_LEFT_ADD)
            {
                if (++iot_app_display_area_detection_value > 9999)
                {
                    iot_app_display_area_detection_value = 9999;
                }
            }
            iot_app_display_reset_return_count = 0;
        }
        if (click_keys & HAL_KEY_MODE)
        {
            // 上下限值切换
            iot_app_display_area_detection_value_target = !iot_app_display_area_detection_value_target;
            // 每次限值切换时，重新赋值
            if (!iot_app_display_area_detection_value_target)
            {
                iot_app_display_area_detection_value = iot_app_display_area_detection_high_value;
            }
            else
            {
                iot_app_display_area_detection_value = iot_app_display_area_detection_low_value;
            }

            // 重值事件
            iot_app_display_reset_return_count = 0;
            // 让事件从Hi或Lo开始显示
            iot_app_display_area_detection_state = 0;
            iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_AREA_DETECTION;
            IOT_APP_DISPLAY_EVENT_FUNCTION_PERIOD_START();
        }

        if (hold_keys & (HAL_KEY_RIGHT_SUB | HAL_KEY_LEFT_ADD))
        {
            // 重置事件
            iot_app_display_reset_return_count = 0;
            IOT_APP_DISPLAY_EVENT_FUNCTION_STOP();
            iot_app_display_event_set_value = IOT_APP_DISPLAY_EVENT_SET_VALUE_SET_AREA_LIMIT_VALUE;
            IOT_APP_DISPLAY_EVENT_SET_VALUE_PERIOD_START();
            //-- 调用此函数算长按阶段状态
            iot_app_display_hold_key_set_value_calculate_stage(hold_keys, hal_key_press_time_count, poll_time_milliseconds);
        }
        
        if (release_keys & (HAL_KEY_LEFT_ADD|HAL_KEY_RIGHT_SUB))
        {
            // 重置事件
            iot_app_display_reset_return_count = 0;
            iot_app_display_hold_key_set_value_stage_index = 0;

            if (!iot_app_display_area_detection_value_target)
            {
                iot_app_display_area_detection_high_value = iot_app_display_area_detection_value;
            }
            else
            {
                iot_app_display_area_detection_low_value = iot_app_display_area_detection_value;
            }
            // 当上限值小于上限值时，将上下限值的数值更换，且切换上下限值
            if (iot_app_display_area_detection_low_value > iot_app_display_area_detection_high_value)
            {
                uint16_t temp = 0;
                temp = iot_app_display_area_detection_low_value;
                iot_app_display_area_detection_low_value = iot_app_display_area_detection_high_value;
                iot_app_display_area_detection_high_value = temp;
                iot_app_display_area_detection_value_target = !iot_app_display_area_detection_value_target;
            }
            // 保存修改值
            iot_app_data_area_detection_high_value = iot_app_display_area_detection_high_value;
            iot_app_data_area_detection_low_value = iot_app_display_area_detection_low_value;
            iot_app_data_flash_store();

            IOT_APP_DISPLAY_EVENT_SET_VALUE_STOP();
            iot_app_display_event_set_value = IOT_APP_DISPLAY_EVENT_SET_VALUE_NORMAL;
            iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_AREA_DETECTION;
            IOT_APP_DISPLAY_EVENT_FUNCTION_PERIOD_START();
        }
        return 1;
    }

    return 0;
}

uint8_t iot_app_display_key_callback(uint8_t cur_keys, uint8_t pre_keys, uint32_t poll_time_milliseconds)
{
    uint8_t  k;
    uint8_t  key_mask = HAL_KEY_1;
    uint8_t  scan_flag = 1;
    uint8_t  click_keys = 0;      // 单击的按键
    uint8_t  hold_keys = 0;       // 长按超过1秒的按键
    uint8_t  release_keys = 0;

    cur_keys &= IOT_APP_DISPLAY_APP_KEY_MASK;
    pre_keys &= IOT_APP_DISPLAY_APP_KEY_MASK;

    //-- 此处判断按键的状态，单击或长按等等
    for (k = 0; k < 8; k++,key_mask<<=1)
    {
        IOT_WATCHDOG_RESET();

        if (!(key_mask & IOT_APP_DISPLAY_APP_KEY_MASK))
        {
            continue;
        }
        
        if (cur_keys & key_mask)//-- 按键按下
        {
            if (hal_key_press_time_count[k] == 2)
            {
                //press_keys |= key_mask;
                
                if (key_mask & HAL_KEY_SW6)
                {
                    //-- 拨动开关，不管打哪一边都需要有检测动作
                    click_keys |= key_mask;
                }
            }
            else if (hal_key_press_time_count[k] >= (1000/poll_time_milliseconds))	// 大于1s触发按键
            {
                hold_keys |= key_mask;
            }
        }
        else
        {
            if ((pre_keys & key_mask) && 
                (hal_key_press_time_count[k] > (100/poll_time_milliseconds)) &&
                (hal_key_press_time_count[k] < (1000/poll_time_milliseconds)))
            {
                //-- 松开时判断按键是否短按，100ms ~ 1s之间都算短按
                click_keys |= key_mask;
            }

            if ((pre_keys & key_mask) && (hal_key_press_time_count[k] >= 2))
            {
                release_keys |= key_mask;
            }

            if ((key_mask & HAL_KEY_SW6) && (hal_key_press_time_count[k] >= 2))
            {
                //-- 拨动开关，不管打哪一边都需要有检测动作
                click_keys |= key_mask;
            }
        }
    }

    //-- 通过按键状态判断当前的系统状态，主状态，菜单，恢复出厂等
    if ((iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_NORMAL) || (iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_LOCK_KEY))
    {
        //-- 只有在主模式下才能进行锁按键判断
        if (iot_app_display_function_lock(hold_keys, poll_time_milliseconds))
        {
            //-- 按键已被锁定，不再执行以下任何的逻辑处理，这里直接拦截，不需要在每个函数里面去判断，减少代码臃肿
            if ((click_keys & (HAL_KEY_PRESET|HAL_KEY_MODE|HAL_KEY_RIGHT_SUB|HAL_KEY_LEFT_ADD|HAL_KEY_SET)) && iot_app_data_lock_key_flag)
            {
                iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_LOCK_KEY;
                iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_LOCK_KEY;
                IOT_APP_DISPLAY_EVENT_FUNCTION_PERIOD_START();
            }

            return scan_flag;
        }
    }

    if (click_keys & HAL_KEY_SW6)
    {
        //-- 按键未锁定时，任何模式下都可以触发mega锁
        iot_app_display_function_mega(click_keys);
    }

    if (iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_NORMAL || iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_MENU)
    {
        // MODE按键长按，进入基础设置
        if (iot_app_display_function_menu(cur_keys, click_keys, hold_keys, release_keys, poll_time_milliseconds))
        {
            return scan_flag;
        }
    }

    if (iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_NORMAL || iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_PEAK_REDUCTION)
    {
        if (iot_app_display_function_peak_reduction(cur_keys,hold_keys, poll_time_milliseconds))
        {
            return scan_flag;
        }
    }

    if ((iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_NORMAL) || (iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_SET_DEFAULT))
    {
        //-- 两个按键同时按下超3秒，进入恢复出厂设置显示
        if (iot_app_display_function_set_default(cur_keys, click_keys, hold_keys, 0, poll_time_milliseconds))
        {
            return scan_flag;
        }
    }

    if (iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_NORMAL || iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_SET_AUTO)
    {
        if (iot_app_display_function_auto_set_threshold(cur_keys, click_keys, hold_keys, release_keys, poll_time_milliseconds))
        {
            return scan_flag;
        }
    }

    if (iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_NORMAL || iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_DETECTION_MODE)
    {
        if (iot_app_display_function_area_detection_mode(cur_keys, click_keys, hold_keys, release_keys, poll_time_milliseconds))
        {
            return scan_flag;
        }
    }

    if (iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_NORMAL || iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_SET_OUTPUT_STATE)
    {
        if (iot_app_display_function_set_outmode(cur_keys, click_keys))
        {
            return scan_flag;
        }
    }

    if (iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_NORMAL)
    {
        if(iot_app_display_function_threshold_value(cur_keys, click_keys, hold_keys, release_keys, poll_time_milliseconds))
        {
          return scan_flag;
        }
    }

    return scan_flag;
}

//== 使能数码管刷新定时器
void iot_app_display_timer_pwm_init_nixietube_scan(void)
{
    #ifdef APM32F051
    {
        TMR_TimeBase_T TMR_TimeBaseStruct;
        
        RCM_EnableAPB1PeriphClock(RCM_APB1_PERIPH_TMR2);

        TMR_TimeBaseStruct.clockDivision = TMR_CKD_DIV2;            
        TMR_TimeBaseStruct.counterMode = TMR_COUNTER_MODE_UP;      
        TMR_TimeBaseStruct.div = 0;                                
        TMR_TimeBaseStruct.period = 48000;                          
        TMR_TimeBaseStruct.repetitionCounter = 0;               
        TMR_ConfigTimeBase(TMR2, &TMR_TimeBaseStruct);

        /* Timer14 Commutation Interrupt */
        TMR_ClearStatusFlag(TMR2,TMR_INT_UPDATE);                   //-- 清除产生更新事件的标志位
        TMR_EnableInterrupt(TMR2, TMR_INT_UPDATE);
        NVIC_EnableIRQ(TMR2_IRQn);
        NVIC_EnableIRQRequest(TMR2_IRQn, 1);                        //-- 设置中断优先级，数字越大优先级越低
        
        TMR_Enable(TMR2);
    }
    #endif

    #ifdef CIU32L051
    {
        std_tim_basic_init_t basic_init_struct = {0};
//        std_tim_output_compare_init_t oc_config_struct = {0};
        
        /* TIM4时钟使能 */
        std_rcc_apb1_clk_enable(RCC_PERIPH_CLK_TIM4);
        
        /* 配置TIM3计数器参数 */
        basic_init_struct.prescaler = 0;
        basic_init_struct.counter_mode = TIM_COUNTER_MODE_UP;
        basic_init_struct.period = 48000;
        basic_init_struct.clock_div = TIM_CLOCK_DTS_DIV1;
        basic_init_struct.auto_reload_preload = TIM_AUTORELOAD_PRE_DISABLE;
        std_tim_init(TIM4, &basic_init_struct);
        std_tim_enable(TIM4);

        std_tim_interrupt_enable(TIM4, TIM_INTERRUPT_UPDATE);
        
        NVIC_SetPriority(TIM4_IRQn, NVIC_PRIO_1);
        NVIC_EnableIRQ(TIM4_IRQn);

        
//        /* 配置通道1输出模式为PWM1模式 */
//        oc_config_struct.output_compare_mode = TIM_OUTPUT_MODE_PWM1;
//        oc_config_struct.output_pol = TIM_OUTPUT_POL_HIGH;
//        oc_config_struct.pulse = TIM_PULSE1_VALUE;
//        std_tim_output_compare_init(TIM3, &oc_config_struct, TIM_CHANNEL_1);
//        
//        /* 配置通道2输出模式为PWM1模式 */
//        oc_config_struct.pulse = TIM_PULSE2_VALUE;
//        std_tim_output_compare_init(TIM3, &oc_config_struct, TIM_CHANNEL_2);
//        
//        /* 配置通道3输出模式为PWM1模式 */
//        oc_config_struct.pulse = TIM_PULSE3_VALUE;
//        std_tim_output_compare_init(TIM3, &oc_config_struct, TIM_CHANNEL_3);
//        
//        /* 配置通道4输出模式为PWM1模式 */
//        oc_config_struct.pulse = TIM_PULSE4_VALUE;
//        std_tim_output_compare_init(TIM3, &oc_config_struct, TIM_CHANNEL_4);
    }
    #endif
}


//== 修改一下自动设定的逻辑，避免第一次min没有被记录录用0xFFFF导致计算异常
void iot_app_display_poll(void)
{ 
    uint16_t current_lux;

    current_lux = iot_app_data_optical_current_lux;

    /*
     * 只在主页允许刷新光强时记录瞬态。
     * 菜单、动画期间清除记录，避免退出菜单后显示旧值。
     */
    if (iot_app_data_display_lux_value_flag)
    {
        if (current_lux < iot_app_display_lux_window_min)
        {
            iot_app_display_lux_window_min = current_lux;
        }

        if (current_lux > iot_app_display_lux_window_max)
        {
            iot_app_display_lux_window_max = current_lux;
        }
    }
    else
    {
        iot_app_display_lux_window_min = current_lux;
        iot_app_display_lux_window_max = current_lux;
        iot_app_display_lux_hold_tick = 0U;
    }



    if (iot_app_display_set_threshold_start_flag)
    {
        uint32_t current_lux = iot_app_data_optical_current_lux;
        uint32_t max_value;
        uint32_t min_value;
        uint32_t diff_value;
        uint32_t threshold_value;

        //== 分别更新最大值、最小值
        if (current_lux >= iot_app_display_auto_set_threshold_max_value)
        {
            iot_app_display_auto_set_threshold_max_value = current_lux;
        }

        if (current_lux <= iot_app_display_auto_set_threshold_min_value)
        {
            iot_app_display_auto_set_threshold_min_value = current_lux;
        }

        max_value = iot_app_display_auto_set_threshold_max_value;
        min_value = iot_app_display_auto_set_threshold_min_value;

        
        if (min_value == 0xFFFF)
        {
            return;
        }

        if (max_value < min_value)
        {
            uint16_t temp = max_value;
            max_value = min_value;
            min_value = temp;
        }

        diff_value = max_value - min_value;

        if (diff_value <= 300)
        {
            // 变化范围小：按当前最大值值上浮7%
            iot_app_display_set_threshold_mode = 2;
            threshold_value = (uint32_t)max_value * 107U / 100U;
        }
        else
        {
            // 变化范围大：取最大最小值中点
            iot_app_display_set_threshold_mode = 1;
            threshold_value = ((uint32_t)max_value + (uint32_t)min_value) / 2U;
        }

        // 阈值上限保护
        if (threshold_value > IOT_APP_DATA_OPTICAL_LUX_THRESHOLD_MAX_VALUE)
        {
            threshold_value = IOT_APP_DATA_OPTICAL_LUX_THRESHOLD_MAX_VALUE;
        }

        iot_app_data_optical_lux_threshold_value = (uint16_t)threshold_value;
    }
}
uint16_t iot_app_display_process_event(uint8_t task_id, uint16_t events)
{
    (void)task_id; // 显式忽略未引用参数（避免编译器警告）

    //== 长按设置
    if (events & IOT_APP_DISPLAY_EVENT_SET_VALUE_EVT)
    {
        static uint32_t count = 0;

        // STA设置
        if (iot_app_display_event_set_value == IOT_APP_DISPLAY_EVENT_SET_VALUE_SET_STA)
        {
            if (!iot_app_menu_is_active() || iot_app_menu.current != iot_app_menu_item_setting_sta)
            {
                IOT_APP_DISPLAY_EVENT_SET_VALUE_STOP();
                iot_app_display_event_set_value = IOT_APP_DISPLAY_EVENT_SET_VALUE_NORMAL;
                return (events ^ IOT_APP_DISPLAY_EVENT_SET_VALUE_EVT);
            }
            //-- 1ms轮询一次
            if ((hal_key_press_time_count[HAL_KEY_LEFT_ADD_INDEX]  >= (1000/hal_key_scan_timeout)) ||
                (hal_key_press_time_count[HAL_KEY_RIGHT_SUB_INDEX] >= (1000/hal_key_scan_timeout)))
            {
                if (++count > iot_app_display_hold_key_set_value_stage_speed_increments[iot_app_display_hold_key_set_value_stage_index])
                {
                    count = 0;
                    if (hal_key_press_time_count[HAL_KEY_LEFT_ADD_INDEX] >= (1000/hal_key_scan_timeout))
                    {
                        //-- add按键长按
                        iot_app_data_optical_current_sta += iot_app_display_hold_key_set_value_stage_add_increments[iot_app_display_hold_key_set_value_stage_index];
                    }
                    else
                    {
                        //-- sub按键长按
                        if (iot_app_data_optical_current_sta > iot_app_display_hold_key_set_value_stage_add_increments[iot_app_display_hold_key_set_value_stage_index])
                        {
                            iot_app_data_optical_current_sta -= iot_app_display_hold_key_set_value_stage_add_increments[iot_app_display_hold_key_set_value_stage_index];
                        }
                        else
                        {
                            iot_app_data_optical_current_sta = 0;
                        }
                    }
                    
                    if (iot_app_data_optical_current_sta > IOT_APP_DATA_OPTICAL_LUX_THRESHOLD_MAX_VALUE)
                    {
                        iot_app_data_optical_current_sta = IOT_APP_DATA_OPTICAL_LUX_THRESHOLD_MAX_VALUE;
                    }
                }
            }
            else
            {
                count = 0;
            }

           hal_nixietube_digit_right(iot_app_data_optical_current_sta);
        }

        // 阈值设置
        if (iot_app_display_event_set_value == IOT_APP_DISPLAY_EVENT_SET_VALUE_SET_THRESHOLD)
        {
            //-- 1ms轮询一次
            if ((hal_key_press_time_count[HAL_KEY_LEFT_ADD_INDEX]  >= (1000/hal_key_scan_timeout)) ||
                (hal_key_press_time_count[HAL_KEY_RIGHT_SUB_INDEX] >= (1000/hal_key_scan_timeout)))
            {
                if (++count > iot_app_display_hold_key_set_value_stage_speed_increments[iot_app_display_hold_key_set_value_stage_index])
                {
                    count = 0;
                    if (hal_key_press_time_count[HAL_KEY_LEFT_ADD_INDEX] >= (1000/hal_key_scan_timeout))
                    {
                        //-- add按键长按
                        iot_app_data_optical_lux_threshold_value += iot_app_display_hold_key_set_value_stage_add_increments[iot_app_display_hold_key_set_value_stage_index];
                    }
                    else
                    {
                        //-- sub按键长按
                        if (iot_app_data_optical_lux_threshold_value > iot_app_display_hold_key_set_value_stage_add_increments[iot_app_display_hold_key_set_value_stage_index])
                        {
                            iot_app_data_optical_lux_threshold_value -= iot_app_display_hold_key_set_value_stage_add_increments[iot_app_display_hold_key_set_value_stage_index];
                        }
                        else
                        {
                            iot_app_data_optical_lux_threshold_value = 0;
                        }
                    }
                    
                    if (iot_app_data_optical_lux_threshold_value > IOT_APP_DATA_OPTICAL_LUX_THRESHOLD_MAX_VALUE)
                    {
                        iot_app_data_optical_lux_threshold_value = IOT_APP_DATA_OPTICAL_LUX_THRESHOLD_MAX_VALUE;
                    }
                }
            }
            else
            {
                count = 0;
            }
           
        }

        // 区域检测限值设置
        if (iot_app_display_event_set_value == IOT_APP_DISPLAY_EVENT_SET_VALUE_SET_AREA_LIMIT_VALUE)
        {
            //-- 1ms轮询一次
            if ((hal_key_press_time_count[HAL_KEY_LEFT_ADD_INDEX]  >= (1000/hal_key_scan_timeout)) ||
                (hal_key_press_time_count[HAL_KEY_RIGHT_SUB_INDEX] >= (1000/hal_key_scan_timeout)))
            {
                if (++count > iot_app_display_hold_key_set_value_stage_speed_increments[iot_app_display_hold_key_set_value_stage_index])
                {
                    count = 0;
                    if (hal_key_press_time_count[HAL_KEY_LEFT_ADD_INDEX] >= (1000/hal_key_scan_timeout))
                    {
                        //-- add按键长按
                        iot_app_display_area_detection_value += iot_app_display_hold_key_set_value_stage_add_increments[iot_app_display_hold_key_set_value_stage_index];
                    }
                    else
                    {
                        //-- sub按键长按
                        if (iot_app_display_area_detection_value > iot_app_display_hold_key_set_value_stage_add_increments[iot_app_display_hold_key_set_value_stage_index])
                        {
                            iot_app_display_area_detection_value -= iot_app_display_hold_key_set_value_stage_add_increments[iot_app_display_hold_key_set_value_stage_index];
                        }
                        else
                        {
                            iot_app_display_area_detection_value = 0;
                        }
                    }
                    
                    if (iot_app_display_area_detection_value > 9999)
                    {
                        iot_app_display_area_detection_value = 9999;
                    }
                }
            }
            else
            {
                count = 0;
            }

            hal_nixietube_digit_left(iot_app_display_area_detection_value);

        }

        
        
       return (events ^ IOT_APP_DISPLAY_EVENT_SET_VALUE_EVT);
    }

    // 数码管闪烁
    if (events & IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_EVT) 
    {
        static bool flash_state = false;
        flash_state = !flash_state;
        hal_nixietube_set_flash_enable(flash_state);// 根据当前闪烁类型设置显示

        return (events ^ IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_EVT);
    }
    // 显示开机动画
    if (events & IOT_APP_DISPLAY_EVENT_DISPLAY_BOOT_ANIMATION_EVT)
    {
        char str[8];
        static uint8_t count = 0;
        static uint8_t display = 0;
        if (count == 9)
        {
            memcpy (str, iot_app_display_version_number_string, sizeof(str));
            hal_nixietube_string(str);
            display++;

            if (display == 3)
            {
                count = 0;
                display = 0;
                IOT_APP_DISPLAY_EVENT_DISPLAY_BOOT_ANIMATION_STOP();
                iot_app_data_display_lux_value_flag = 1 ;
                iot_app_data_display_threshold_value_flag = 1;

                iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_NORMAL;
                
                iot_app_data_animation = 1;

                if (iot_app_data_stg_disp_acct_flag)
                {
                    IOT_APP_DISPLAY_EVENT_ACCT_FUNCTION_PERIOD_START();
                }

                // 如果开启区域检测功能时
                if (iot_app_display_stg_fun_dtec_flag)
                {
                    // 计数功能与区域检测同时开启时，避免同时抢占设定值区域
                    if (!IOT_APP_DISPLAY_EVENT_ACCT_FUNCTION_IS_ACTIVE())
                    {
                        hal_nixietube_digit_left(iot_app_display_area_detection_value);
                    }
                }
            }
        }
        else
        {
            memcpy (str, &iot_app_display_boot_animation_string[count], sizeof(str));
            hal_nixietube_string(str);
            count ++;
        }

        return (events ^ IOT_APP_DISPLAY_EVENT_DISPLAY_BOOT_ANIMATION_EVT);
    }

    //== 刷新光强
    if (events & IOT_APP_DISPLAY_EVENT_FLASH_ADC_VALUE_EVT)
    {
//        // 定时器事件处理，刷新adc显示
//        if (iot_app_data_display_lux_value_flag)
//        {
//            //-- 70ms勉强能看，对比测试友商程序，大概为100ms-200ms刷新一次
//            hal_nixietube_digit_right(iot_app_data_optical_current_lux);   
//        }

//        return events ^ IOT_APP_DISPLAY_EVENT_FLASH_ADC_VALUE_EVT;
         
        if (iot_app_data_display_lux_value_flag)
        {
            uint16_t current_lux;
            uint16_t window_range;
            uint16_t distance_to_min;
            uint16_t distance_to_max;
            uint16_t display_lux;

            current_lux = iot_app_data_optical_current_lux;

            /*
             * 防止尚未进行第一次poll时，min仍为0xFFFF。
             */
            if (iot_app_display_lux_window_min == 0xFFFFU)
            {
                iot_app_display_lux_window_min = current_lux;
                iot_app_display_lux_window_max = current_lux;
            }

            window_range =
                iot_app_display_lux_window_max -
                iot_app_display_lux_window_min;

            /*
             * 两次显示刷新之间出现过明显变化。
             */
            if (window_range >=
                IOT_APP_DISPLAY_TRANSIENT_DIFF_LUX)
            {
                /*
                 * 选择距离当前值更远的极值。
                 *
                 * 短暂遮光后恢复：选择最小值；
                 * 短暂增强后恢复：选择最大值。
                 */
                distance_to_min =
                    (current_lux >= iot_app_display_lux_window_min) ?
                    (current_lux -
                     iot_app_display_lux_window_min) :
                    0U;

                distance_to_max =
                    (iot_app_display_lux_window_max >= current_lux) ?
                    (iot_app_display_lux_window_max -
                     current_lux) :
                    0U;

                if (distance_to_min >= distance_to_max)
                {
                    iot_app_display_lux_hold_value =
                        iot_app_display_lux_window_min;
                }
                else
                {
                    iot_app_display_lux_hold_value =
                        iot_app_display_lux_window_max;
                }

                iot_app_display_lux_hold_tick =
                    IOT_APP_DISPLAY_TRANSIENT_HOLD_TICK;
            }

            /*
             * 有瞬态记录时保持显示，没有时正常显示实时光强。
             */
            if (iot_app_display_lux_hold_tick > 0U)
            {
                display_lux =
                    iot_app_display_lux_hold_value;

                iot_app_display_lux_hold_tick--;
            }
            else
            {
                display_lux = current_lux;
            }

            hal_nixietube_digit_right(display_lux);

            /*
             * 开始统计下一个显示周期。
             */
            iot_app_display_lux_window_min = current_lux;
            iot_app_display_lux_window_max = current_lux;
        }

        return events ^
            IOT_APP_DISPLAY_EVENT_FLASH_ADC_VALUE_EVT;

    }

    //== 刷新阈值
    if(events & IOT_APP_DISPLAY_EVENT_FLASH_THRESHOLD_VALUE_EVT)
    {
        if (iot_app_data_display_threshold_value_flag) // 如果启用阈值更新
        {
            hal_nixietube_digit_left(iot_app_data_optical_lux_threshold_value); // 显示阈值
        }   

        return (events ^ IOT_APP_DISPLAY_EVENT_FLASH_THRESHOLD_VALUE_EVT);
    }

    // 整合部分功能显示
    if (events & IOT_APP_DISPLAY_EVENT_FUNCTION_EVT)
    {
        static uint8_t state = 0;
        static uint8_t flash_count = 0;

        // 手动设置阈值显示
        if (iot_app_display_event_function_state == IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_MANUAL_SET_THRESHOLD)
        {
            state = !state; // 切换闪烁状态

            if (!state) // 闪烁间隔显示
            {
                if (iot_app_display_manual_set_threshold_value_nearly_flag)
                {
                    hal_nixietube_string("        "); // 两次接近显示空格
                }
                else
                {
                    hal_nixietube_string_by_area(0, 0, "    ");
                }
            }
            else // 显示阈值或横线
            {
                if (iot_app_display_manual_set_threshold_value_nearly_flag)
                {
                    hal_nixietube_string("--------"); // 两次接近显示横线
                }
                else
                {
                    char str[20];
                    iot_app_data_to_display_string(iot_app_data_optical_lux_threshold_value, str);
                    hal_nixietube_string_by_area(0, 0, str);
                }
            }

            if (iot_app_display_manual_set_threshold_flash_count > 0) // 闪烁6次
            {
                iot_app_display_manual_set_threshold_flash_count--;
            }
            else // 闪烁结束
            {
                iot_app_data_display_lux_value_flag = 1;
                iot_app_data_display_threshold_value_flag = 1; // 启用阈值更新
                // 因为设定值和光强值的刷新时间不一致，所以会产生先后显示，这里强制刷新光强值
                hal_nixietube_digit_right(iot_app_data_optical_current_lux);

                iot_app_display_manual_set_threshold_buf_index = 0;
                iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_NORMAL;
                iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_NORMAL;
                IOT_APP_DISPLAY_EVENT_FUNCTION_STOP();
            }
        }

        // 自动设置阈值显示
        if (iot_app_display_event_function_state == IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_AUTO_SET_THRESHOLD)
        {
            state = !state; // 切换闪烁状态

            if (state)
            {
                if (iot_app_display_auto_set_threshold_display_value_flag) // 如果需要显示阈值
                {
                    if (flash_count < 3) // 显示6次
                    {
                        flash_count++;
                        char str[20];
                        iot_app_data_to_display_string(iot_app_data_optical_lux_threshold_value, str);
                        hal_nixietube_string_by_area(0, 0, str);
                    }
                    else // 显示结束
                    {
                        flash_count = 0;
                        state = 0;
                        iot_app_data_display_threshold_value_flag = 1; // 启用阈值更新
                        iot_app_display_set_threshold_start_flag = 0;
                        IOT_APP_DISPLAY_EVENT_FUNCTION_STOP();
                        iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_NORMAL;
                        iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_NORMAL;
                        iot_app_data_flash_store();//== 自动设置掉点保存
                    }
                }
                else // 显示"auto"
                {
                    hal_nixietube_string_by_area(0, 0, "auto");
                }
            }
            else // 清除显示
            {
                hal_nixietube_string_by_area(0, 0, "    ");
            }
        }

        // 输出模式选择显示
        if (iot_app_display_event_function_state == IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_OUTMODE)
        {
            if (iot_app_display_reset_return_count > 0)
            {
                iot_app_display_reset_return_count--;           // 闪烁计数
            }
            else 
            {
                // 闪烁结束
                iot_app_data_display_threshold_value_flag = 1;  // 启用阈值更新
                iot_app_data_display_lux_value_flag = 1;        // 启用ADC更新
                IOT_APP_DISPLAY_EVENT_FUNCTION_STOP();
                iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_NORMAL;
                iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_NORMAL;
            }

            iot_app_display_out_mode_flash_state = !iot_app_display_out_mode_flash_state; // 切换闪烁状态

            if (!iot_app_display_out_mode_flash_state) // 闪烁间隔清除显示
            {
                hal_nixietube_string("        ");
            }
            else // 显示当前输出模式
            {
                if (!iot_app_data_output_mode)
                {
                    hal_nixietube_string_by_area(0, 0, "L-on");
                }
                else
                {
                    hal_nixietube_string_by_area(1, 0, "D-on");
                }
            }
        }

        // 恢复出厂设置显示
        if (iot_app_display_event_function_state == IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_SET_DEFAULT)
        {
            state = !state;                                         // 切换闪烁状态

            hal_nixietube_string_by_area(0, 0, "    ");             // 清除显示
            hal_nixietube_string_by_area(0, 0, " rst");

            if (state)
            {
                if (iot_app_display_set_default_flag)
                {
                    hal_nixietube_string_by_area(1, 0, "  ok");
                }
                else
                {
                    hal_nixietube_string_by_area(1, 0, "  no");
                }
            }
            else
            {
                hal_nixietube_string_by_area(1, 0, "    ");     // 清除显示
            }
        }

        // ATT设置显示
        if (iot_app_display_event_function_state == IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_SET_ATT)
        {
//            char str[20];
//            state = !state;

//            hal_nixietube_string_by_area(0, 0, "    ");

//            if (state)
//            {
//                hal_nixietube_string_by_area(0, 0, iot_app_menu.current->text);
//            }
//            else
//            {
//                iot_app_data_to_display_string(iot_app_data_optical_current_att, str);
//                hal_nixietube_string_by_area(0, 0, str);
//            }
            if (iot_app_display_att_value_show_tick > 0)
            {
                iot_app_display_att_value_show_tick--;

                /*
                 * 倒计时结束，恢复 ATT 字符。
                 */
                if (iot_app_display_att_value_show_tick == 0)
                {
                    hal_nixietube_string_by_area(
                        0,
                        0,
                        iot_app_menu.current->text);
                }
            }

        }

        // 退出菜单显示
        if (iot_app_display_event_function_state == IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_INTOEND_END)
        {
            if (iot_app_menu_is_active())
            {
                state = !state;

                if (state)
                {
                    hal_nixietube_string(iot_app_menu.current->text);	
                }
                else
                {
                    hal_nixietube_string("        ");
                }
                
                if(!(++flash_count % 6))
                {
                    IOT_APP_DISPLAY_EVENT_FUNCTION_STOP();
                    iot_app_data_display_threshold_value_flag = 1;
                    iot_app_data_display_lux_value_flag = 1;
                    flash_count = 0;
                    state = 0;

                    //-- 关闭菜单和切换iot_app_data_system_state为normal必须要成对出现
                    iot_app_menu_stop();//关闭菜单
                    iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_NORMAL;
                    iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_NORMAL;
                }
            }
        }

        // 按键锁定开启和解除显示
        if (iot_app_display_event_function_state == IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_LOCK_KEY)
        {
            if (!(++flash_count % 6))         //闪烁3次
            {
                IOT_APP_DISPLAY_EVENT_FUNCTION_STOP();
                iot_app_data_display_threshold_value_flag = 1;
                iot_app_data_display_lux_value_flag = 1;
                flash_count = 0;
                state = 0;
            }
            else
            {
                iot_app_data_display_threshold_value_flag = 0;
                iot_app_data_display_lux_value_flag = 0;
            }

            if(state)
            {
                if (iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_LOCK_KEY)    //开启按键锁定
                {
                    hal_nixietube_string(IOT_APP_DISPLAY_LOCK);
                }
                else                                                                    //解除按键锁定
                {
                    hal_nixietube_string(IOT_APP_DISPLAY_UNLOCK);
                }
            }
            else
            {
                hal_nixietube_string("        ");
            }
            state = !state;
        }

        /**************************************************************************************************
         * 
         *                                         饱和消除相关START
         * 
         **************************************************************************************************/
        if (iot_app_display_event_function_state == IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_PEAK_REDUCTION)    //== 500ms进入一次
        {
            iot_app_data_display_lux_value_flag = 0;           //== 关闭主光强刷新
            
            iot_app_data_display_threshold_value_flag = 0;     //== 关闭阈值刷新
            
            static char str[8];
            
            static uint8_t count = 0;                          //== 记录当前播放到第几帧。

            if (iot_app_data_peak_reduction_flag)              //== 如果启动了饱和消除，播放“饱和消除正在运行”的移动动画
            {
                if (count == 17)     //== 完成帧动画                      
                {
                    if (!(++flash_count % 6))                  //== 闪烁5次完成结算饱和消除           
                    {
                        count = 0;
                        
                        flash_count = 0;
                        
                        IOT_APP_DISPLAY_EVENT_FUNCTION_STOP();
                        
                        iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_NORMAL;
                        
                        iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_NORMAL;
                        
                        iot_app_data_display_lux_value_flag = 1;
                        
                        iot_app_data_display_threshold_value_flag = 1;
                    }
                    else          //== 未闪烁完成继续闪烁
                    {
                        state = !state;
                        if(state)
                        {
                            hal_nixietube_string(str);
                        }
                        else
                        {
                            hal_nixietube_string("        ");
                        }
                    }
                }
                else  //==  饱和消除动画没结束时，一帧一帧刷新
                {
                    memcpy (str,&iot_app_display_peak_reduction_string[count],sizeof(str));
                    
                    hal_nixietube_string(str);     //== 直接刷新
                    
                    count ++;                     //== 下一帧
                }
            }
            else                                //== 关闭饱和消除
            {
                if (!(++flash_count % 6))         //== 恢复动画初始状态，认为饱和消除已经结束，闪烁 |||||||| 作为完成提示，随后恢复主页。
                {
                    count = 0;
                    
                    flash_count = 0;
                    
                    state = 0;
                    
                    iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_NORMAL;      //== 显示选择回正常显示
                    
                    IOT_APP_DISPLAY_EVENT_FUNCTION_STOP();                          //== 关闭刷新显示事件
      
                    iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_NORMAL;   //== 切回主状态
                    
                    iot_app_data_display_lux_value_flag = 1;                       //== 刷新光强
                    
                    iot_app_data_display_threshold_value_flag = 1;                 //== 刷新阈值
                }
                else                            //== 闪烁显示完成
                {
                    state = !state;
                    if(state)
                    {
                        hal_nixietube_string("|| || ||");
                    }
                    else
                    {
                        hal_nixietube_string("        ");
                    }
                }
            }
        }
        /**************************************************************************************************
         * 
         *                                         饱和消除相关END
         * 
         **************************************************************************************************/
        // 区域检测限值显示
        if (iot_app_display_event_function_state == IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_AREA_DETECTION)
        {
            iot_app_data_display_threshold_value_flag = 0;
//            iot_app_data_display_lux_value_flag = 0;
            if (!iot_app_display_area_detection_value_target)
            {
//                iot_app_display_area_detection_high_value = iot_app_data_area_detection_high_value;
                iot_app_display_area_detection_value = iot_app_display_area_detection_high_value;
            }
            else
            {
//                iot_app_display_area_detection_low_value = iot_app_data_area_detection_low_value;
                iot_app_display_area_detection_value = iot_app_display_area_detection_low_value;
            }
            char str[4];
            if (!iot_app_display_area_detection_value_target)
            {
                memcpy(str,"  Hi",4);
            }
            else
            {
                memcpy(str,"  Lo",4);
            }
            iot_app_display_area_detection_state = !iot_app_display_area_detection_state;
            if (iot_app_display_area_detection_state)
            {
                hal_nixietube_string_by_area(0,0,str);
            }
            else
            {
                hal_nixietube_digit_left(iot_app_display_area_detection_value);
            }
            if (!(++iot_app_display_reset_return_count % 6))
            {
                iot_app_display_reset_return_count = 0;
                IOT_APP_DISPLAY_EVENT_FUNCTION_STOP();
                iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_NORMAL;
                iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_NORMAL;
            }
        }
        if (iot_app_display_event_function_state ==
            IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_STA_RUNNING)
        {
            iot_app_data_display_lux_value_flag = 0U;
            iot_app_data_display_threshold_value_flag = 0U;

            if (iot_app_display_sta_animation_count <
                IOT_APP_DISPLAY_STA_ANIMATION_FRAME_COUNT)
            {
                /* 与饱和消除使用完全相同的17帧移动动画。 */
                memcpy(iot_app_display_sta_animation_last_frame,
                       &iot_app_display_sta_animation_string[
                           iot_app_display_sta_animation_count],
                       sizeof(iot_app_display_sta_animation_last_frame));

                hal_nixietube_string(
                    iot_app_display_sta_animation_last_frame);

                iot_app_display_sta_animation_count++;
            }
            else
            {
                /* 与饱和消除相同：末帧闪烁6个500ms周期。 */
                iot_app_display_sta_animation_flash_count++;

                if (iot_app_display_sta_animation_flash_count >=
                    IOT_APP_DISPLAY_STA_ANIMATION_FLASH_COUNT)
                {
                    /*
                     * 动画完整结束就是STA硬超时点。
                     * 正常完成存在极小竞态时，只恢复主页，不误报失败。
                     */
        #ifdef _IOT_APP_OPTICAL_H
                    /*
                     * 动画结束时统一做最后提交检查：
                     * 1. STA仍在运行 -> 超时失败；
                     * 2. 实际显示光强 != STA目标 -> 失败；
                     * 3. 只有显示值精确等于目标值才正式保存并恢复主页。
                     */
                    if (iot_app_optical_sta_animation_finish_validate())
                    {
                        iot_app_display_sta_running_finish();
                    }
        #else
                    iot_app_display_sta_running_finish();
        #endif

                    /* 防止本次FUNCTION事件继续落入后面的其他显示状态。 */
                    return (events ^ IOT_APP_DISPLAY_EVENT_FUNCTION_EVT);
                }

                iot_app_display_sta_animation_flash_state =
                    !iot_app_display_sta_animation_flash_state;

                if (iot_app_display_sta_animation_flash_state)
                {
                    hal_nixietube_string(
                        iot_app_display_sta_animation_last_frame);
                }
                else
                {
                    hal_nixietube_string("        ");
                }
            }
        }
        if (iot_app_display_event_function_state ==
            IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_STA_FAILED)
        {
            iot_app_data_display_lux_value_flag = 0U;
            iot_app_data_display_threshold_value_flag = 0U;

            if (iot_app_display_sta_failed_show_tick > 0U)
            {
                iot_app_display_sta_failed_show_tick--;
                hal_nixietube_string("STA FAIL");
            }
            else
            {
                iot_app_display_sta_restore_home();
            }
        }

        
        
        return (events ^ IOT_APP_DISPLAY_EVENT_FUNCTION_EVT);
    }

    // 计数功能事件
    if (events & IOT_APP_DISPLAY_EVENT_ACCT_FUNCTION_EVT)
    {
        //在主界面显示
        if ((iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_NORMAL))
        {
            iot_app_data_display_lux_value_flag = 0;
            iot_app_data_display_threshold_value_flag = 0;
            hal_nixietube_string(IOT_APP_MENU_ITEM_TEXT_STRING_DISP_ACCT);
            hal_nixietube_digit_right(iot_app_data_optical_stg_disp_acct_count);
        }
		
        return (events ^ IOT_APP_DISPLAY_EVENT_ACCT_FUNCTION_EVT);
    }

    
    //== 定期存flash
    if(events & IOT_APP_DISPLAY_EVENT_FlASH_EVT)
    {
        //== 长按过程避免写flash
        if(IOT_APP_DISPLAY_EVENT_SET_VALUE_IS_ACTIVE())
        {
            return (events ^ IOT_APP_DISPLAY_EVENT_FlASH_EVT);
        }
        
        
         iot_app_data_flash_store();
        
        return (events ^ IOT_APP_DISPLAY_EVENT_FlASH_EVT);
    }
    
    // 丢弃未知事件
    return 0;
}


void iot_app_display_init(uint8_t task_id)
{
    iot_app_display_task_id = task_id;

    iot_app_display_timer_pwm_init_nixietube_scan();
    HalKeyCallbackRegister(iot_app_display_key_callback);

    IOT_APP_DISPLAY_EVENT_FLASH_ADC_VALUE_PERIOD_START();
    IOT_APP_DISPLAY_EVENT_FLASH_THRESHOLD_VALUE_PERIOD_START();

    iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_BOOT_ANIMATION_START;
    IOT_APP_DISPLAY_EVENT_DISPLAY_BOOT_ANIMATION_START();       // 开机动画事件

    iot_app_menu_item_init();
    IOT_APP_DISPLAY_EVENT_FLASH_PERIOD_START();


}

/*************************************************-*************************************************
*                                                END
**************************************************-*****************^******************************/
#ifdef __cplusplus
}
#endif
#endif 

