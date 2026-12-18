/* 按键业务入口：仅处理进入、设置、退出及按键接管。 */
#include "main.h"
#include "iot_app_optical_zero.h"
#include "iot_app_display_entry.h"
#include "iot_app_display_internal.h"

#ifdef _IOT_APP_DISPLAY_H

// 阈值快速变化相关设置
/* 手动阈值：短按调整、长按加速及退出。 */
uint8_t iot_app_display_function_threshold_value(uint8_t cur_keys,
                                                 uint8_t click_keys,
                                                 uint8_t hold_keys,
                                                 uint8_t release_keys,
                                                 uint32_t poll_time_milliseconds)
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

        // 调用此函数算长按阶段状态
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
/* 输出模式：进入设置、切换及保存。 */
uint8_t iot_app_display_function_set_outmode(uint8_t cur_keys,
                                             uint8_t click_keys)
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
            iot_app_display_reset_return_count = 6;// 输出模式闪烁次数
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
        // 当前为设置输出模式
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
/* 自动阈值：两点/自动/最大灵敏度设置及区域阈值处理。 */
uint8_t iot_app_display_function_auto_set_threshold(uint8_t cur_keys,
                                                    uint8_t click_keys,
                                                    uint8_t hold_keys,
                                                    uint8_t release_keys,
                                                    uint32_t poll_time_milliseconds)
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

        // set按键长按3秒以上，进入自动校准功能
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
//                    // 自动设置阈值，松手时显示阈值，不松手时显示"AUTO"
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
                // 手动设置阈值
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

// 菜单相关设置
/* 菜单入口及按键回调分发。 */
uint8_t iot_app_display_function_menu(uint8_t cur_keys,
                                      uint8_t click_keys,
                                      uint8_t hold_keys,
                                      uint8_t release_keys,
                                      uint32_t poll_time_milliseconds)
{
    if (iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_NORMAL)
    {
        // 非菜单模式，判断是否进入菜单模式
        if ((hold_keys & HAL_KEY_MODE) &&
            (hal_key_press_time_count[HAL_KEY_MODE_INDEX] >= (1000/poll_time_milliseconds)) &&
            !(cur_keys & (HAL_KEY_RIGHT_SUB|HAL_KEY_LEFT_ADD|HAL_KEY_SET)))
        {
            // MODE长按1秒，进入基础设置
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

/* 恢复出厂前关闭计数、清除累计值及菜单缓存，并停止计数事件。 */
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
/* 恢复出厂：组合键进入、确认及参数恢复。 */
uint8_t iot_app_display_function_set_default(uint8_t cur_keys,
                                             uint8_t click_keys,
                                             uint8_t hold_keys,
                                             uint8_t release_keys,
                                             uint32_t poll_time_milliseconds)
{
        // 判断是否进入恢复出厂模式
    if (((hold_keys & (HAL_KEY_PRESET|HAL_KEY_SET)) == (HAL_KEY_PRESET|HAL_KEY_SET)) &&
        (hal_key_press_time_count[HAL_KEY_PRESET_INDEX] >= (3000/poll_time_milliseconds)) &&
        (hal_key_press_time_count[HAL_KEY_PRESET_INDEX] <= (5000/poll_time_milliseconds)) &&
        (hal_key_press_time_count[HAL_KEY_SET_INDEX]  >= (3000/poll_time_milliseconds)) &&
        !(cur_keys & (HAL_KEY_MODE|HAL_KEY_RIGHT_SUB|HAL_KEY_LEFT_ADD)))
    {
        // 两个按键同时按下超3秒，进入恢复出厂设置显示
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
        // 进入了恢复出厂模式
        // ADD/SUB按键
        if (click_keys & (HAL_KEY_LEFT_ADD | HAL_KEY_RIGHT_SUB))
        {
            // 任一个按下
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

            // 关闭菜单和切换iot_app_data_system_state为normal必须要成对出现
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
/* MEGA拨动开关：锁定或恢复原功率模式。 */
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
/* 按键锁定：长按计时及锁定状态切换。 */
uint8_t iot_app_display_function_lock(uint8_t hold_keys,
                                      uint32_t poll_time_milliseconds)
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
/* 饱和消除：组合键入口及退出处理。 */
uint8_t iot_app_display_function_peak_reduction(uint8_t cur_keys,
                                                uint8_t hold_keys,
                                                uint32_t poll_time_milliseconds)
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
/* 区域检测：上下限选择、调整及保存。 */
uint8_t iot_app_display_function_area_detection_mode(uint8_t cur_keys,
                                                     uint8_t click_keys,
                                                     uint8_t hold_keys,
                                                     uint8_t release_keys,
                                                     uint32_t poll_time_milliseconds)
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
            // 调用此函数算长按阶段状态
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

/* 调零：界面许可判断及组合键接管。 */
uint8_t iot_app_display_function_zero(uint8_t cur_keys,
                                      uint8_t hold_keys,
                                      uint32_t poll_time_milliseconds)
{
    bool allowed =
        (iot_app_data_system_state == IOT_APP_DATA_SYSTEM_STATE_NORMAL) &&
        !iot_app_data_lock_key_flag &&
        !iot_app_menu_is_active() &&
        (iot_app_display_event_function_state == IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_NORMAL) &&
        (iot_app_display_event_set_value == IOT_APP_DISPLAY_EVENT_SET_VALUE_NORMAL);

    return optical_zero_key(cur_keys, hold_keys,
                            poll_time_milliseconds, allowed);
}


#endif
