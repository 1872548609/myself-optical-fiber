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
#include "iot_app_display_event.h"

#ifdef __cplusplus
extern "C"
{
#endif

#ifdef _IOT_APP_DISPLAY_H

/* ===== 任务、开机及阈值设置状态 ===== */
uint8_t iot_app_display_task_id;                                               // 任务ID，由OSAL分配，用于内部任务/事件处理
uint8_t iot_app_display_reset_return_count = 0;                                // 功能提示结束倒计数/计数（依业务使用）
uint8_t iot_app_display_key_count = 0;                                         // 菜单按键累计计数

uint8_t iot_app_display_set_default_flag = 0;                                  // 是否恢复出厂设置 0 否 1 是

uint8_t iot_app_display_set_threshold_mode = 0;                                // 0手动，1自动，2最大灵敏度校准
uint8_t iot_app_display_set_threshold_start_flag = 0;                          // 自动阈值采集使能

/* ===== 长按调速及菜单共享状态 ===== */
uint8_t iot_app_display_hold_key_set_value_stage_index = 0;                    // 长按调速阶段索引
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

/* ===== 功能事件与区域检测状态 ===== */
uint8_t iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_NORMAL; // 区分功能事件内的不同事件
uint8_t iot_app_display_event_set_value = IOT_APP_DISPLAY_EVENT_SET_VALUE_NORMAL; // 区分数值设置事件内的不同事件

uint16_t iot_app_display_area_detection_high_value = 500;                      // 区域检测上限值
uint16_t iot_app_display_area_detection_low_value = 250;                       // 区域检测下限值
uint8_t iot_app_display_area_detection_value_target = 0;                       // 区分区域检测的上下限值
uint16_t iot_app_display_area_detection_value = 0;                             // 记录当前限值
uint8_t iot_app_display_area_detection_state = 0;                              // 记录上下限值的切换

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
    display_event_lux_poll();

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

