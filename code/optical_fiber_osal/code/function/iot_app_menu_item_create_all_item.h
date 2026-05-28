#ifndef _IOT_APP_MENU_ITEM_CREATE_ALL_ITEM_H
#define _IOT_APP_MENU_ITEM_CREATE_ALL_ITEM_H

#include "main.h"


typedef enum
{
    IOT_APP_MENU_NODE_ROOT = 0,
    IOT_APP_MENU_NODE_SETTING_BASIC,
    IOT_APP_MENU_NODE_SETTING_POWER,
    IOT_APP_MENU_NODE_MODE_FINE,
    IOT_APP_MENU_NODE_MODE_HIGH_SPEED,
    IOT_APP_MENU_NODE_MODE_MEGA,
    IOT_APP_MENU_NODE_MODE_SUPER,
    IOT_APP_MENU_NODE_SETTING_ATT,
    IOT_APP_MENU_NODE_SETTING_STA,
    IOT_APP_MENU_NODE_SETTING_THREE,
    IOT_APP_MENU_NODE_SETTING_END,
    IOT_APP_MENU_NODE_STG_FUN,
    IOT_APP_MENU_NODE_STG_FUN_DTEC,
    IOT_APP_MENU_NODE_STG_DISP,
    IOT_APP_MENU_NODE_STG_DISP_REV,
    IOT_APP_MENU_NODE_STG_DISP_ACCT,
    IOT_APP_MENU_NODE_STG_SYS,
    IOT_APP_MENU_NODE_SETTING_END_END,

    IOT_APP_MENU_NODE_MAX        //== 必须在最后表示最大值
} iot_app_menu_node_id_t;


//== 映射菜单项结构
typedef struct
{
    iot_app_menu_node_id_t id;
    iot_app_menu_node_id_t parent_id;
    iot_app_menu_item_t **export_pp;
    char *text;
    bool enabled;
    int level;
    uint8 mode;
    
    uint8 type;      /* 菜单类型：目录/模式选项/数值设置/动作项 */
    uint8 param_id;  /* 数值类菜单绑定的参数ID，例如 ATT/STA */
    
    void (*cb_enter)(void *);
    void (*cb_exit)(void *);
    void (*cb_click_keys_1)(void *, uint8);
    void (*cb_click_keys_2)(void *, uint8);
    void (*cb_hold_keys)(void *, uint8, uint16 *, uint32);
    void (*cb_release_keys)(void *, uint8);
    
} iot_app_menu_item_desc_t;



#endif
