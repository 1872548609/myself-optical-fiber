/* OSAL显示事件及瞬时光强统计。每次仅处理一个事件。 */
#include "main.h"
#include "iot_app_display_internal.h"
#include "iot_app_display_event.h"
#include "iot_app_display_animation.h"
#include "iot_app_optical_zero.h"

/* ===== 瞬时光强显示参数与状态 ===== */
#define IOT_APP_DISPLAY_TRANSIENT_DIFF_LUX     100U
#define IOT_APP_DISPLAY_TRANSIENT_HOLD_TICK      2U
/* MEGA数码管右侧光强量化步长：60U=启用，0U=关闭。
 * 仅在最终显示时量化，不改变current_lux、阈值判断、STA、自动设定或极值统计。 */
#define IOT_APP_DISPLAY_MEGA_LUX_QUANT_STEP     60U

#if (IOT_APP_DISPLAY_MEGA_LUX_QUANT_STEP > 9999U)
#error IOT_APP_DISPLAY_MEGA_LUX_QUANT_STEP out of range
#endif

static uint16_t display_event_quantize_lux(uint16_t lux)
{
#if (IOT_APP_DISPLAY_MEGA_LUX_QUANT_STEP > 0U)
    uint32_t quantized;
    if ((iot_app_data_optical_current_mode == IOT_APP_OPTICAL_MODE_MEGA) &&
        (lux > 0U) && (lux < 9999U))
    {
        quantized = (((uint32_t)lux +
                      IOT_APP_DISPLAY_MEGA_LUX_QUANT_STEP / 2U) /
                     IOT_APP_DISPLAY_MEGA_LUX_QUANT_STEP) *
                    IOT_APP_DISPLAY_MEGA_LUX_QUANT_STEP;

        /* 9999只用于真实满量程；非满量程最大为9960（步长60时）。 */
        if (quantized >= 9999U)
        {
            quantized = (9998U / IOT_APP_DISPLAY_MEGA_LUX_QUANT_STEP) *
                        IOT_APP_DISPLAY_MEGA_LUX_QUANT_STEP;
        }
        return (uint16_t)quantized;
    }
#endif
    return lux;
}


static uint16_t iot_app_display_lux_window_min = 0xFFFFU;                      // 当前显示窗口最小光强，0xFFFF表示未采集
static uint16_t iot_app_display_lux_window_max = 0U;                           // 当前显示窗口最大光强
static uint16_t iot_app_display_lux_hold_value = 0U;                           // 待保持显示的极值
static uint8_t  iot_app_display_lux_hold_tick = 0U;                            // 剩余保持刷新次数

const uint32_t iot_app_display_hold_key_set_value_stage_speed_increments[] = {50, 5, 2, 1}; // 各阶段速度增量，每多少毫秒变化一次
const uint32_t iot_app_display_hold_key_set_value_stage_add_increments[] = {1, 1, 1, 1}; // 各阶段增量

/* 轮询记录窗口极值；非主页清除保持状态。 */
void display_event_lux_poll(void)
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
}

/* 长按连续调节参数。 */
static void display_event_set_value(void)
{
    static uint32_t count = 0;

    // STA设置
    if (iot_app_display_event_set_value == IOT_APP_DISPLAY_EVENT_SET_VALUE_SET_STA)
    {
        if (!iot_app_menu_is_active() || iot_app_menu.current != iot_app_menu_item_setting_sta)
        {
            IOT_APP_DISPLAY_EVENT_SET_VALUE_STOP();
            iot_app_display_event_set_value = IOT_APP_DISPLAY_EVENT_SET_VALUE_NORMAL;
            return;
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
}

/* 数码管闪烁。 */
static void display_event_nixietube_flash(void)
{
    static bool flash_state = false;
    flash_state = !flash_state;
    hal_nixietube_set_flash_enable(flash_state);// 根据当前闪烁类型设置显示
}

/* 右侧光强刷新及瞬时保持。 */
static void display_event_lux_refresh(void)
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

        hal_nixietube_digit_right(display_event_quantize_lux(display_lux));

        /*
         * 开始统计下一个显示周期。
         */
        iot_app_display_lux_window_min = current_lux;
        iot_app_display_lux_window_max = current_lux;
    }
}

/* 左侧阈值刷新。 */
static void display_event_threshold_refresh(void)
{
    if (iot_app_data_display_threshold_value_flag) // 如果启用阈值更新
    {
        hal_nixietube_digit_left(iot_app_data_optical_lux_threshold_value); // 显示阈值
    }
}

/* 功能界面周期处理；保留独立if及原有顺序。 */
static void display_event_function(void)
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
            hal_nixietube_digit_right(display_event_quantize_lux(
                (uint16_t)iot_app_data_optical_current_lux));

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
    if (iot_app_display_event_function_state == IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_PEAK_REDUCTION)
    {
        display_animation_peak_tick(&state, &flash_count);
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
    if (iot_app_display_event_function_state == IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_STA_RUNNING)
    {
        if (display_animation_sta_tick())
        {
            return;
        }
    }

    if (iot_app_display_event_function_state == IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_STA_FAILED)
    {
        display_animation_sta_failed_tick();
    }
}

/* 计数显示。 */
static void display_event_acct(void)
{
    //在主界面显示
    if ((iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_NORMAL))
    {
        iot_app_data_display_lux_value_flag = 0;
        iot_app_data_display_threshold_value_flag = 0;
        hal_nixietube_string(IOT_APP_MENU_ITEM_TEXT_STRING_DISP_ACCT);
        hal_nixietube_digit_right(iot_app_data_optical_stg_disp_acct_count);
    }
}

/* 定期保存；长按时跳过。 */
static void display_event_flash_store(void)
{
    //  长按过程避免写flash
    if (IOT_APP_DISPLAY_EVENT_SET_VALUE_IS_ACTIVE())
    {
        return;
    }

     iot_app_data_flash_store();
}

/* 事件优先级与原工程一致，未处理位交还OSAL。 */
uint16_t iot_app_display_process_event(uint8_t task_id, uint16_t events)
{
    (void)task_id;

    if (events & OPTICAL_ZERO_EVT)
    {
        optical_zero_process();
        return events ^ OPTICAL_ZERO_EVT;
    }

    if (events & IOT_APP_DISPLAY_EVENT_SET_VALUE_EVT)
    {
        display_event_set_value();
        return events ^ IOT_APP_DISPLAY_EVENT_SET_VALUE_EVT;
    }

    if (events & IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_EVT)
    {
        display_event_nixietube_flash();
        return events ^ IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_EVT;
    }

    if (events & IOT_APP_DISPLAY_EVENT_DISPLAY_BOOT_ANIMATION_EVT)
    {
        display_animation_boot_tick();
        return events ^ IOT_APP_DISPLAY_EVENT_DISPLAY_BOOT_ANIMATION_EVT;
    }

    if (events & IOT_APP_DISPLAY_EVENT_FLASH_ADC_VALUE_EVT)
    {
        display_event_lux_refresh();
        return events ^ IOT_APP_DISPLAY_EVENT_FLASH_ADC_VALUE_EVT;
    }

    if (events & IOT_APP_DISPLAY_EVENT_FLASH_THRESHOLD_VALUE_EVT)
    {
        display_event_threshold_refresh();
        return events ^ IOT_APP_DISPLAY_EVENT_FLASH_THRESHOLD_VALUE_EVT;
    }

    if (events & IOT_APP_DISPLAY_EVENT_FUNCTION_EVT)
    {
        display_event_function();
        return events ^ IOT_APP_DISPLAY_EVENT_FUNCTION_EVT;
    }

    if (events & IOT_APP_DISPLAY_EVENT_ACCT_FUNCTION_EVT)
    {
        display_event_acct();
        return events ^ IOT_APP_DISPLAY_EVENT_ACCT_FUNCTION_EVT;
    }

    if (events & IOT_APP_DISPLAY_EVENT_FlASH_EVT)
    {
        display_event_flash_store();
        return events ^ IOT_APP_DISPLAY_EVENT_FlASH_EVT;
    }

    return 0;
}
