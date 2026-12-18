/* 菜单回调：页面进入、退出、导航及参数编辑。 */
#include "main.h"
#include "iot_app_display_menu.h"
#include "iot_app_display_internal.h"

#ifdef _IOT_APP_DISPLAY_H

static void iot_app_display_att_value_show(void);

/* 退出菜单确认：进入。 */
void iot_app_menu_item_end_end_cb_enter(void *item)
{
    iot_app_menu_item_t *menu_item = (iot_app_menu_item_t*)item;
    iot_app_data_display_lux_value_flag = 0;
    iot_app_data_display_threshold_value_flag = 0;

    hal_nixietube_string(menu_item->text);

    iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_INTOEND_END;
    IOT_APP_DISPLAY_EVENT_FUNCTION_PERIOD_START();
}

/* 退出菜单确认：退出。 */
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

/* 系统设置：进入。 */
void iot_app_menu_item_stg_sys_cb_enter(void *item)
{
    iot_app_menu_item_t *menu_item = (iot_app_menu_item_t*)item;
    hal_nixietube_string(menu_item->text);
    iot_app_data_display_lux_value_flag = 0;
    iot_app_data_display_threshold_value_flag = 0;
}

/* 系统设置：退出。 */
void iot_app_menu_item_stg_sys_cb_exit(void *item)
{
}

/* 计数显示设置：进入。 */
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

/* 计数显示设置：退出。 */
void iot_app_menu_item_stg_disp_acct_cb_exit(void *item)
{
    hal_nixietube_mode_set(HAL_NIXIETUBE_DISPLAY_FLASH_TYPE_NONE);
    IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_STOP();
}

/* 反向显示设置：进入。 */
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

/* 反向显示设置：退出。 */
void iot_app_menu_item_stg_disp_rev_cb_exit(void *item)
{
    hal_nixietube_mode_set(HAL_NIXIETUBE_DISPLAY_FLASH_TYPE_NONE);
    IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_STOP();
}

/* 显示设置：进入。 */
void iot_app_menu_item_stg_disp_cb_enter(void *item)
{
    iot_app_menu_item_t *menu_item = (iot_app_menu_item_t*)item;
    hal_nixietube_string(menu_item->text);
    iot_app_data_display_lux_value_flag = 0;
    iot_app_data_display_threshold_value_flag = 0;

    menu_item->child_menu = menu_item->children[0];
}

/* 显示设置：退出。 */
void iot_app_menu_item_stg_disp_cb_exit(void *item)
{
    iot_app_menu_item_t *menu_item = (iot_app_menu_item_t*)item;
    iot_app_display_menu_current_count = 0;
    menu_item->child_menu = menu_item->children[0];
}

/* 区域检测设置：进入。 */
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

/* 区域检测设置：退出。 */
void iot_app_menu_item_stg_fun_dtec_cb_exit(void *item)
{
    hal_nixietube_mode_set(HAL_NIXIETUBE_DISPLAY_FLASH_TYPE_NONE);
    IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_STOP();
}

/* 功能设置：进入。 */
void iot_app_menu_item_stg_fun_cb_enter(void *item)
{
    iot_app_menu_item_t *menu_item = (iot_app_menu_item_t*)item;
    hal_nixietube_string(menu_item->text);
    iot_app_data_display_lux_value_flag = 0;
    iot_app_data_display_threshold_value_flag = 0;
}

/* 功能设置：退出。 */
void iot_app_menu_item_stg_fun_cb_exit(void *item)
{
}

/* 退出菜单：进入。 */
void iot_app_menu_item_end_cb_enter(void *item)
{
    iot_app_menu_item_t *menu_item = (iot_app_menu_item_t*)item;

    hal_nixietube_string(menu_item->text);
    hal_nixietube_mode_set(HAL_NIXIETUBE_DISPLAY_FLASH_TYPE_RIGHT_AREA);
    IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_PERIOD_START();
    iot_app_data_display_lux_value_flag = 0;
    iot_app_data_display_threshold_value_flag = 0;
}

/* 退出菜单：退出。 */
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

/* STA总开关：进入。 */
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

/* STA总开关：退出。 */
void iot_app_menu_item_sta_function_cb_exit(void *item)
{
    (void)item;
    iot_app_display_nixietube_flash_stop();
}

/* STA总开关：短按。 */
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
/* STA目标值设置：进入。 */
void iot_app_menu_item_set_sta_cb_enter(void *item)
{
    iot_app_menu_item_t *menu_item = (iot_app_menu_item_t*)item;
    hal_nixietube_string_by_area(0, 0, menu_item->text);
    iot_app_data_display_lux_value_flag = 0;
    iot_app_display_hold_key_set_value_stage_index = 0;

    iot_app_display_event_set_value = IOT_APP_DISPLAY_EVENT_SET_VALUE_SET_STA;
    IOT_APP_DISPLAY_EVENT_SET_VALUE_PERIOD_START();

}

/* STA目标值设置：退出。 */
void iot_app_menu_item_set_sta_cb_exit(void *item)
{
    iot_app_display_nixietube_flash_stop();
    IOT_APP_DISPLAY_EVENT_SET_VALUE_STOP();
    iot_app_display_event_set_value = IOT_APP_DISPLAY_EVENT_SET_VALUE_NORMAL;
}

/* STA目标值设置：短按。 */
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

/* STA目标值设置：长按。 */
void iot_app_menu_item_set_sta_cb_hold_key(void *item, uint8_t keys, uint16_t *hold_count, uint32_t poll_time)
{
    iot_app_display_hold_key_set_value_calculate_stage(keys, hold_count, poll_time);
}

/* STA目标值设置：释放。 */
void iot_app_menu_item_set_sta_cb_release_key(void *item, uint8_t keys)
{
    if (keys & (HAL_KEY_LEFT_ADD|HAL_KEY_RIGHT_SUB))
    {
        iot_app_display_hold_key_set_value_stage_index = 0;
        iot_app_data_flash_store();
    }
}

/* ATT设置：进入。 */
void iot_app_menu_item_set_att_cb_enter(void *item)
{

//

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

/* ATT设置：退出。 */
void iot_app_menu_item_set_att_cb_exit(void *item)
{
    iot_app_display_nixietube_flash_stop();
    IOT_APP_DISPLAY_EVENT_FUNCTION_STOP();
    iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_NORMAL;
}

/* ATT设置：释放。 */
void iot_app_menu_item_set_att_cb_release_key(void *item, uint8_t keys)
{
    iot_app_data_flash_store();
}
/* ATT设置：短按。 */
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

/* ATT设置：长按。 */
void iot_app_menu_item_set_att_cb_hold_key(void *item,
                                           uint8_t keys,
                                           uint16_t *hold_count,
                                           uint32_t poll_time)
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

/* 功率模式设置：短按。 */
void iot_app_menu_item_setting_power_child_cb_click_key(void *item, uint8_t keys)
{
    if (keys & (HAL_KEY_LEFT_ADD|HAL_KEY_RIGHT_SUB))
    {
        // 记录功率设置
        iot_app_data_flash_store();
    }
}

/* 根菜单：长按。 */
void iot_app_menu_item_root_cb_hold_key(void *item, uint8_t keys, uint16_t *hold_count, uint32_t poll_time)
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

/* 四级菜单：短按。 */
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

/* 三级菜单：短按。 */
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

    {
        // 切换同级菜单
        iot_app_menu_switch_next();
    }
}

/* 二级菜单：短按。 */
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

/* 一级菜单：短按。 */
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

/* 通用菜单：进入。 */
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

/* 通用菜单：退出。 */
void iot_app_menu_item_normal_cb_exit(void *item)
{
    iot_app_display_nixietube_flash_stop();
}

/* 通用菜单：短按。 */
void iot_app_menu_item_normal_cb_click_key(void *item, uint8_t keys)
{

}

/* 通用菜单：长按。 */
void iot_app_menu_item_normal_cb_hold_key(void *item, uint8_t keys, uint16_t *hold_count, uint32_t poll_time)
{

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

#endif
