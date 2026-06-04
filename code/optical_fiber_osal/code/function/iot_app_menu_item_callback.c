#include "iot_app_menu_item_callback.h"
//======================================================================
// 函数名称：iot_app_menu_item_value_cb_enter
// 函数功能：数值类菜单进入回调统一入口
//
// 当前支持：
// 1. ATT 设置菜单
// 2. STA 设置菜单
//
// 说明：
// 当前阶段只是做一层分发，不直接改 ATT/STA 原业务逻辑。
//======================================================================
static void iot_app_menu_item_value_cb_enter(void *arg)
{
    iot_app_menu_item_t *item = (iot_app_menu_item_t *)arg;

    if (item == NULL)
    {
        return;
    }

    switch (item->param_id)
    {
        case IOT_APP_MENU_PARAM_ATT:
            iot_app_menu_item_set_att_cb_enter(arg);
            break;

        case IOT_APP_MENU_PARAM_STA:
            iot_app_menu_item_set_sta_cb_enter(arg);
            break;

        default:
            break;
    }
}


//======================================================================
// 函数名称：iot_app_menu_item_value_cb_exit
// 函数功能：数值类菜单退出回调统一入口
//======================================================================
static void iot_app_menu_item_value_cb_exit(void *arg)
{
    iot_app_menu_item_t *item = (iot_app_menu_item_t *)arg;

    if (item == NULL)
    {
        return;
    }

    switch (item->param_id)
    {
        case IOT_APP_MENU_PARAM_ATT:
            iot_app_menu_item_set_att_cb_exit(arg);
            break;

        case IOT_APP_MENU_PARAM_STA:
            iot_app_menu_item_set_sta_cb_exit(arg);
            break;

        default:
            break;
    }
}


//======================================================================
// 函数名称：iot_app_menu_item_value_cb_click_key
// 函数功能：数值类菜单短按调整统一入口
//
// 注意：
// 这个函数对应原来的 cb_click_keys_2。
// cb_click_keys_1 仍然保留 level_2_cb_click_key，用于同级菜单切换。
//======================================================================
static void iot_app_menu_item_value_cb_click_key(void *arg, uint8 keys)
{
    iot_app_menu_item_t *item = (iot_app_menu_item_t *)arg;

    if (item == NULL)
    {
        return;
    }

    switch (item->param_id)
    {
        case IOT_APP_MENU_PARAM_ATT:
            iot_app_menu_item_set_att_cb_click_key(arg, keys);
            break;

        case IOT_APP_MENU_PARAM_STA:
            iot_app_menu_item_set_sta_cb_click_key(arg, keys);
            break;

        default:
            break;
    }
}


//======================================================================
// 函数名称：iot_app_menu_item_value_cb_hold_key
// 函数功能：数值类菜单长按连续调整统一入口
//======================================================================
static void iot_app_menu_item_value_cb_hold_key(void *arg,
                                                uint8 keys,
                                                uint16 *hold_count,
                                                uint32 hold_time)
{
    iot_app_menu_item_t *item = (iot_app_menu_item_t *)arg;

    if (item == NULL)
    {
        return;
    }

    switch (item->param_id)
    {
        case IOT_APP_MENU_PARAM_ATT:
            iot_app_menu_item_set_att_cb_hold_key(arg, keys, hold_count, hold_time);
            break;

        case IOT_APP_MENU_PARAM_STA:
            iot_app_menu_item_set_sta_cb_hold_key(arg, keys, hold_count, hold_time);
            break;

        default:
            break;
    }
}


//======================================================================
// 函数名称：iot_app_menu_item_value_cb_release_key
// 函数功能：数值类菜单按键松开统一入口
//
// 常见用途：
// 1. 结束长按连续调整
// 2. 保存参数
// 3. 恢复显示状态
//======================================================================
static void iot_app_menu_item_value_cb_release_key(void *arg, uint8 keys)
{
    iot_app_menu_item_t *item = (iot_app_menu_item_t *)arg;

    if (item == NULL)
    {
        return;
    }

    switch (item->param_id)
    {
        case IOT_APP_MENU_PARAM_ATT:
            iot_app_menu_item_set_att_cb_release_key(arg, keys);
            break;

        case IOT_APP_MENU_PARAM_STA:
            iot_app_menu_item_set_sta_cb_release_key(arg, keys);
            break;

        default:
            break;
    }
}
