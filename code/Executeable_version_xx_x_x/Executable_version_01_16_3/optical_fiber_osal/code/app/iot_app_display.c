/**************************************************************************************************
Filename:       iot_app_display.c
Revised:        $Date: 2019-8-20 15:35
Revision:       $Revision: V1.0.0

Description:

Copyright 2021 uwaycon. All rights reserved.

**************************************************-*****************^******************************/
#include "main.h"
#include "iot_app_optical_zero.h"
#include "iot_app_display_entry.h"
#include "iot_app_display_internal.h"

#ifdef __cplusplus
extern "C"
{
#endif

#ifdef _IOT_APP_DISPLAY_H

/*
 * 瞬时光强显示保持。
 *
 * 两次显示刷新之间，只要光强曾变化超过100 lux，
 * 就把变化最大的那个值显示2个刷新周期。
 */

/* ===== 瞬时光强显示参数与状态 ===== */
#define IOT_APP_DISPLAY_TRANSIENT_DIFF_LUX     100U
#define IOT_APP_DISPLAY_TRANSIENT_HOLD_TICK      2U

static uint16_t iot_app_display_lux_window_min = 0xFFFFU;                      // 当前显示窗口最小光强，0xFFFF表示未采集
static uint16_t iot_app_display_lux_window_max = 0U;                           // 当前显示窗口最大光强
static uint16_t iot_app_display_lux_hold_value = 0U;                           // 待保持显示的极值
static uint8_t  iot_app_display_lux_hold_tick = 0U;                            // 剩余保持刷新次数

/* ===== 任务、开机及阈值设置状态 ===== */
uint8_t iot_app_display_task_id;                                               // 任务ID，由OSAL分配，用于内部任务/事件处理
uint8_t iot_app_display_reset_return_count = 0;                                // 功能提示结束倒计数/计数（依业务使用）
uint8_t iot_app_display_key_count = 0;                                         // 菜单按键累计计数

const char iot_app_display_boot_animation_string[] = "        88888888";       // 开机文字
const char iot_app_display_version_number_string[] = "8888T049";               // 版本号

uint8_t iot_app_display_set_default_flag = 0;                                  // 是否恢复出厂设置 0 否 1 是

uint8_t iot_app_display_set_threshold_mode = 0;                                // 0手动，1自动，2最大灵敏度校准
uint8_t iot_app_display_set_threshold_start_flag = 0;                          // 自动阈值采集使能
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

/* ===== STA动画参数与状态 ===== */
#define IOT_APP_DISPLAY_STA_ANIMATION_FRAME_COUNT 17U
#define IOT_APP_DISPLAY_STA_ANIMATION_FLASH_COUNT  6U
#define IOT_APP_DISPLAY_STA_FAILED_SHOW_TICK        4U

static uint8_t iot_app_display_sta_animation_count = 0U;                       // STA当前移动帧索引
static uint8_t iot_app_display_sta_animation_flash_count = 0U;                 // STA末帧闪烁周期计数
static uint8_t iot_app_display_sta_animation_flash_state = 0U;                 // STA末帧显示/熄灭状态
static char    iot_app_display_sta_animation_last_frame[8];                    // STA末帧缓存（8字符）
static uint8_t iot_app_display_sta_failed_show_tick = 0U;                      // STA失败提示剩余周期

/* ===== 长按调速及菜单共享状态 ===== */
uint8_t iot_app_display_hold_key_set_value_stage_index = 0;                    // 长按调速阶段索引
const uint32_t iot_app_display_hold_key_set_value_stage_speed_increments[] = {50, 5, 2, 1}; // 各阶段速度增量，每多少毫秒变化一次
const uint32_t iot_app_display_hold_key_set_value_stage_add_increments[] = {1, 1, 1, 1}; // 各阶段增量

uint8_t  iot_app_display_out_mode_flash_state = 0;                             // 输出模式闪烁状态

uint8_t  iot_app_display_auto_set_threshold_display_value_flag = 0;            // 自动设置结果显示使能
uint16_t iot_app_display_auto_set_threshold_max_value = 0;                     // 自动采集最大光强
uint16_t iot_app_display_auto_set_threshold_min_value = 0xffff;                // 自动采集最小光强，0xFFFF为初始值

uint32_t iot_app_display_manual_set_threshold_buf[2];                          // 两点设置采样缓存
uint8_t  iot_app_display_manual_set_threshold_buf_index = 0;                   // 两点采样索引
uint8_t  iot_app_display_manual_set_threshold_value_nearly_flag = 0;           // 两点光强接近标志
uint8_t  iot_app_display_manual_set_threshold_flash_count = 0;                 // 手动设置结果剩余闪烁计数

uint8_t iot_app_display_menu_current_count = 0;                                // 表示当前在同一父菜单的页数

uint8_t iot_app_display_stg_disp_flag = 0;                                     // disp总标志

uint8_t iot_app_display_stg_fun_dtec_flag = 0;                                 // 区域检测模式标志

/*
 * ATT 设置界面临时显示 ATT 数值的倒计时。
 *
 * FUNCTION 事件周期为 500 ms：
 * 2 tick ≈ 1 s。
 *
 * 每次短按/长按改变 ATT 后重新置 2。
 */
uint8_t iot_app_display_att_value_show_tick = 0;

/* ===== 饱和消除与STA动画帧 ===== */
char iot_app_display_peak_reduction_string[] = "        ,,,,,,,,||||||||";     // 动画帧

/*
 * STA专用同款滑动动画。
 *
 * 原饱和消除字符串前8字节全部为空格，STA启动后的第0帧不可见。
 * 这里将动画整体提前一位，并在尾部补一个“|”，仍保持24字符、17个窗口，
 * 使第0帧就是“       ,”，按下PRESET后立即能看到动画已经启动。
 */
static const char iot_app_display_sta_animation_string[] =
    "       ,,,,,,,,|||||||||";

/* ===== 功能事件与区域检测状态 ===== */
uint8_t iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_NORMAL; // 区分功能事件内的不同事件
uint8_t iot_app_display_event_set_value = IOT_APP_DISPLAY_EVENT_SET_VALUE_NORMAL; // 区分数值设置事件内的不同事件

uint16_t iot_app_display_area_detection_high_value = 500;                      // 区域检测上限值
uint16_t iot_app_display_area_detection_low_value = 250;                       // 区域检测下限值
uint8_t iot_app_display_area_detection_value_target = 0;                       // 区分区域检测的上下限值
uint16_t iot_app_display_area_detection_value = 0;                             // 记录当前限值
uint8_t iot_app_display_area_detection_state = 0;                              // 记录上下限值的切换

/* ===== STA动画控制 ===== */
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

/* ===== 数码管扫描中断 ===== */
void TMR2_IRQHandler(void)
{
    hal_nixietube_scan(iot_app_data_stg_disp_rev_flag);
    TMR2->STS = 0;
}

/* ===== 长按调速与闪烁控制 ===== */
void iot_app_display_hold_key_set_value_calculate_stage(uint8_t keys, uint16_t *hold_count, uint32_t poll_time)
{
    uint16_t key_hold_count = 0;
    if ((keys & HAL_KEY_LEFT_ADD) && hold_count[HAL_KEY_LEFT_ADD_INDEX] >= (1000/poll_time))
    {
        //  长按超过1秒
        key_hold_count = hold_count[HAL_KEY_LEFT_ADD_INDEX];
    }

    else if ((keys & HAL_KEY_RIGHT_SUB) && hold_count[HAL_KEY_RIGHT_SUB_INDEX] >= (1000/poll_time))
    {
        //  长按超过1秒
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

    //  确保数码管显示最终状态
    hal_nixietube_mode_set(HAL_NIXIETUBE_DISPLAY_FLASH_TYPE_NONE);

    hal_nixietube_set_left_area_flash_enable(true);
    hal_nixietube_set_right_area_flash_enable(true);
}

/* ===== 按键识别与业务调度（顺序即优先级） ===== */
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

    //  此处判断按键的状态，单击或长按等等
    for (k = 0; k < 8; k++, key_mask<<=1)
    {
        IOT_WATCHDOG_RESET();

        if (!(key_mask & IOT_APP_DISPLAY_APP_KEY_MASK))
        {
            continue;
        }

        if (cur_keys & key_mask)//  按键按下
        {
            if (hal_key_press_time_count[k] == 2)
            {

                if (key_mask & HAL_KEY_SW6)
                {
                    //  拨动开关，不管打哪一边都需要有检测动作
                    click_keys |= key_mask;
                }
            }
            else if (hal_key_press_time_count[k] >= (1000/poll_time_milliseconds))  // 大于1s触发按键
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
                //  松开时判断按键是否短按，100ms ~ 1s之间都算短按
                click_keys |= key_mask;
            }

            if ((pre_keys & key_mask) && (hal_key_press_time_count[k] >= 2))
            {
                release_keys |= key_mask;
            }

            if ((key_mask & HAL_KEY_SW6) && (hal_key_press_time_count[k] >= 2))
            {
                //  拨动开关，不管打哪一边都需要有检测动作
                click_keys |= key_mask;
            }
        }
    }

    /* 调零优先接管组合键，直至双键全部释放。 */
    if (iot_app_display_function_zero(cur_keys, hold_keys, poll_time_milliseconds))
    {
        return scan_flag;
    }

    //  通过按键状态判断当前的系统状态，主状态，菜单，恢复出厂等
    if ((iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_NORMAL) || (iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_LOCK_KEY))
    {
        //  只有在主模式下才能进行锁按键判断
        if (iot_app_display_function_lock(hold_keys, poll_time_milliseconds))
        {
            //  按键已被锁定，不再执行以下任何的逻辑处理，这里直接拦截，不需要在每个函数里面去判断，减少代码臃肿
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
        //  按键未锁定时，任何模式下都可以触发mega锁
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
        if (iot_app_display_function_peak_reduction(cur_keys, hold_keys, poll_time_milliseconds))
        {
            return scan_flag;
        }
    }

    if ((iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_NORMAL) || (iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_SET_DEFAULT))
    {
        //  两个按键同时按下超3秒，进入恢复出厂设置显示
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
        if (iot_app_display_function_threshold_value(cur_keys, click_keys, hold_keys, release_keys, poll_time_milliseconds))
        {
          return scan_flag;
        }
    }

    return scan_flag;
}

/* ===== TMR2数码管扫描配置 ===== */
void iot_app_display_timer_pwm_init_nixietube_scan(void)
{
    {
        TMR_TimeBase_T TMR_TimeBaseStruct;

        RCM_EnableAPB1PeriphClock(RCM_APB1_PERIPH_TMR2);

        TMR_TimeBaseStruct.clockDivision = TMR_CKD_DIV2;
        TMR_TimeBaseStruct.counterMode = TMR_COUNTER_MODE_UP;
        TMR_TimeBaseStruct.div = 0;
        TMR_TimeBaseStruct.period = 48000;
        TMR_TimeBaseStruct.repetitionCounter = 0;
        TMR_ConfigTimeBase(TMR2, &TMR_TimeBaseStruct);

        /* TMR2更新中断：驱动数码管扫描。 */
        TMR_ClearStatusFlag(TMR2, TMR_INT_UPDATE);                   //  清除产生更新事件的标志位
        TMR_EnableInterrupt(TMR2, TMR_INT_UPDATE);
        NVIC_EnableIRQ(TMR2_IRQn);
        NVIC_EnableIRQRequest(TMR2_IRQn, 1);                        //  设置中断优先级，数字越大优先级越低

        TMR_Enable(TMR2);
    }

}

/* ===== 轮询：瞬态极值与自动阈值采集 ===== */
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

        //  分别更新最大值、最小值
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

        if (diff_value <= 100)
        {
            // 变化范围小：按当前值上浮7%
            iot_app_display_set_threshold_mode = 2;
            threshold_value = (uint32_t)current_lux * 107U / 100U;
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

/* ===== OSAL事件处理 ===== */
uint16_t iot_app_display_process_event(uint8_t task_id, uint16_t events)
{
    (void)task_id; // 显式忽略未引用参数（避免编译器警告）

    /* --- 调零状态机 --- */
    if (events & OPTICAL_ZERO_EVT)
    {
        optical_zero_process();
        return events ^ OPTICAL_ZERO_EVT;
    }

    //  长按设置
    /* --- 长按连续调整参数 --- */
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
            //  1ms轮询一次
            if ((hal_key_press_time_count[HAL_KEY_LEFT_ADD_INDEX]  >= (1000/hal_key_scan_timeout)) ||
                (hal_key_press_time_count[HAL_KEY_RIGHT_SUB_INDEX] >= (1000/hal_key_scan_timeout)))
            {
                if (++count > iot_app_display_hold_key_set_value_stage_speed_increments[iot_app_display_hold_key_set_value_stage_index])
                {
                    count = 0;
                    if (hal_key_press_time_count[HAL_KEY_LEFT_ADD_INDEX] >= (1000/hal_key_scan_timeout))
                    {
                        //  add按键长按
                        iot_app_data_optical_current_sta += iot_app_display_hold_key_set_value_stage_add_increments[iot_app_display_hold_key_set_value_stage_index];
                    }
                    else
                    {
                        //  sub按键长按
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
            //  1ms轮询一次
            if ((hal_key_press_time_count[HAL_KEY_LEFT_ADD_INDEX]  >= (1000/hal_key_scan_timeout)) ||
                (hal_key_press_time_count[HAL_KEY_RIGHT_SUB_INDEX] >= (1000/hal_key_scan_timeout)))
            {
                if (++count > iot_app_display_hold_key_set_value_stage_speed_increments[iot_app_display_hold_key_set_value_stage_index])
                {
                    count = 0;
                    if (hal_key_press_time_count[HAL_KEY_LEFT_ADD_INDEX] >= (1000/hal_key_scan_timeout))
                    {
                        //  add按键长按
                        iot_app_data_optical_lux_threshold_value += iot_app_display_hold_key_set_value_stage_add_increments[iot_app_display_hold_key_set_value_stage_index];
                    }
                    else
                    {
                        //  sub按键长按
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
            //  1ms轮询一次
            if ((hal_key_press_time_count[HAL_KEY_LEFT_ADD_INDEX]  >= (1000/hal_key_scan_timeout)) ||
                (hal_key_press_time_count[HAL_KEY_RIGHT_SUB_INDEX] >= (1000/hal_key_scan_timeout)))
            {
                if (++count > iot_app_display_hold_key_set_value_stage_speed_increments[iot_app_display_hold_key_set_value_stage_index])
                {
                    count = 0;
                    if (hal_key_press_time_count[HAL_KEY_LEFT_ADD_INDEX] >= (1000/hal_key_scan_timeout))
                    {
                        //  add按键长按
                        iot_app_display_area_detection_value += iot_app_display_hold_key_set_value_stage_add_increments[iot_app_display_hold_key_set_value_stage_index];
                    }
                    else
                    {
                        //  sub按键长按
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
    /* --- 数码管闪烁 --- */
    if (events & IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_EVT)
    {
        static bool flash_state = false;
        flash_state = !flash_state;
        hal_nixietube_set_flash_enable(flash_state);// 根据当前闪烁类型设置显示

        return (events ^ IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_EVT);
    }
    // 显示开机动画
    /* --- 开机动画 --- */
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
            count++;
        }

        return (events ^ IOT_APP_DISPLAY_EVENT_DISPLAY_BOOT_ANIMATION_EVT);
    }

    //  刷新光强
    /* --- 右侧光强刷新与瞬态保持 --- */
    if (events & IOT_APP_DISPLAY_EVENT_FLASH_ADC_VALUE_EVT)
    {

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

    //  刷新阈值
    /* --- 左侧阈值刷新 --- */
    if (events & IOT_APP_DISPLAY_EVENT_FLASH_THRESHOLD_VALUE_EVT)
    {
        if (iot_app_data_display_threshold_value_flag) // 如果启用阈值更新
        {
            hal_nixietube_digit_left(iot_app_data_optical_lux_threshold_value); // 显示阈值
        }

        return (events ^ IOT_APP_DISPLAY_EVENT_FLASH_THRESHOLD_VALUE_EVT);
    }

    // 整合部分功能显示
    /* --- 功能界面与动画 --- */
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
                        iot_app_data_flash_store();// 自动设置结果掉电保存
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

                if (!(++flash_count % 6))
                {
                    IOT_APP_DISPLAY_EVENT_FUNCTION_STOP();
                    iot_app_data_display_threshold_value_flag = 1;
                    iot_app_data_display_lux_value_flag = 1;
                    flash_count = 0;
                    state = 0;

                    //  关闭菜单和切换iot_app_data_system_state为normal必须要成对出现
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

            if (state)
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

        /* 饱和消除：启动动画或关闭提示。 */
        if (iot_app_display_event_function_state == IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_PEAK_REDUCTION)    //  500ms进入一次
        {
            iot_app_data_display_lux_value_flag = 0;           //  关闭主光强刷新

            iot_app_data_display_threshold_value_flag = 0;     //  关闭阈值刷新

            static char str[8];

            static uint8_t count = 0;                          //  记录当前播放到第几帧。

            if (iot_app_data_peak_reduction_flag)              //  如果启动了饱和消除，播放“饱和消除正在运行”的移动动画
            {
                if (count == 17)     //  完成帧动画
                {
                    if (!(++flash_count % 6))                  // 每6个事件周期结束末帧提示
                    {
                        count = 0;

                        flash_count = 0;

                        IOT_APP_DISPLAY_EVENT_FUNCTION_STOP();

                        iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_NORMAL;

                        iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_NORMAL;

                        iot_app_data_display_lux_value_flag = 1;

                        iot_app_data_display_threshold_value_flag = 1;
                    }
                    else          //  未闪烁完成继续闪烁
                    {
                        state = !state;
                        if (state)
                        {
                            hal_nixietube_string(str);
                        }
                        else
                        {
                            hal_nixietube_string("        ");
                        }
                    }
                }
                else  //   饱和消除动画没结束时，一帧一帧刷新
                {
                    memcpy (str, &iot_app_display_peak_reduction_string[count], sizeof(str));

                    hal_nixietube_string(str);     //  直接刷新

                    count++;                     //  下一帧
                }
            }
            else                                //  关闭饱和消除
            {
                if (!(++flash_count % 6))         //  恢复动画初始状态，认为饱和消除已经结束，闪烁 |||||||| 作为完成提示，随后恢复主页。
                {
                    count = 0;

                    flash_count = 0;

                    state = 0;

                    iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_NORMAL;      //  显示选择回正常显示

                    IOT_APP_DISPLAY_EVENT_FUNCTION_STOP();                          //  关闭刷新显示事件

                    iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_NORMAL;   //  切回主状态

                    iot_app_data_display_lux_value_flag = 1;                       //  刷新光强

                    iot_app_data_display_threshold_value_flag = 1;                 //  刷新阈值
                }
                else                            //  闪烁显示完成
                {
                    state = !state;
                    if (state)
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

        // 区域检测限值显示
        if (iot_app_display_event_function_state == IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_AREA_DETECTION)
        {
            iot_app_data_display_threshold_value_flag = 0;

            if (!iot_app_display_area_detection_value_target)
            {

                iot_app_display_area_detection_value = iot_app_display_area_detection_high_value;
            }
            else
            {

                iot_app_display_area_detection_value = iot_app_display_area_detection_low_value;
            }
            char str[4];
            if (!iot_app_display_area_detection_value_target)
            {
                memcpy(str,"  Hi", 4);
            }
            else
            {
                memcpy(str,"  Lo", 4);
            }
            iot_app_display_area_detection_state = !iot_app_display_area_detection_state;
            if (iot_app_display_area_detection_state)
            {
                hal_nixietube_string_by_area(0, 0, str);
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
        /* STA运行：移动帧、末帧闪烁及最终结果确认。 */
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
        /* STA失败：提示倒计时结束后恢复主页。 */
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
    /* --- 计数显示 --- */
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

    //  定期存flash
    /* --- 定期Flash保存 --- */
    if (events & IOT_APP_DISPLAY_EVENT_FlASH_EVT)
    {
        //  长按过程避免写flash
        if (IOT_APP_DISPLAY_EVENT_SET_VALUE_IS_ACTIVE())
        {
            return (events ^ IOT_APP_DISPLAY_EVENT_FlASH_EVT);
        }

         iot_app_data_flash_store();

        return (events ^ IOT_APP_DISPLAY_EVENT_FlASH_EVT);
    }

    // 丢弃未知事件
    return 0;
}

/* ===== 显示模块初始化 ===== */
void iot_app_display_init(uint8_t task_id)
{
    iot_app_display_task_id = task_id;
    optical_zero_init(task_id);

    iot_app_display_timer_pwm_init_nixietube_scan();
    HalKeyCallbackRegister(iot_app_display_key_callback);

    IOT_APP_DISPLAY_EVENT_FLASH_ADC_VALUE_PERIOD_START();
    IOT_APP_DISPLAY_EVENT_FLASH_THRESHOLD_VALUE_PERIOD_START();

    iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_BOOT_ANIMATION_START;
    IOT_APP_DISPLAY_EVENT_DISPLAY_BOOT_ANIMATION_START();       // 开机动画事件

    iot_app_menu_item_init();
    IOT_APP_DISPLAY_EVENT_FLASH_PERIOD_START();

}

#ifdef __cplusplus
}
#endif
#endif

