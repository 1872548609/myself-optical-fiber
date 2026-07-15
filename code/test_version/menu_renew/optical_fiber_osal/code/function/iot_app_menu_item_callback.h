#ifndef _IOT_APP_MENU_ITEM_CALLBACK_H
#define _IOT_APP_MENU_ITEM_CALLBACK_H

#include "main.h"

//======================================================================
// 菜单类型定义
//
// 当前阶段只是先给菜单加“类型标签”。
// 后续可以根据 type 统一处理目录菜单、模式菜单、数值菜单、动作菜单。
//======================================================================
typedef enum
{
    IOT_APP_MENU_TYPE_LEGACY = 0,   // 旧逻辑菜单，暂时沿用原回调
    IOT_APP_MENU_TYPE_FOLDER,       // 目录菜单，例如 basicset、powerset、threeset
    IOT_APP_MENU_TYPE_OPTION,       // 选项菜单，例如 Fine、HSP、Mega、Super
    IOT_APP_MENU_TYPE_VALUE,        // 数值设置菜单，例如 ATT、STA
    IOT_APP_MENU_TYPE_ACTION        // 动作菜单，例如 End
} iot_app_menu_type_t;


//======================================================================
// 菜单参数ID定义
//
// 当前阶段先只抽 ATT 和 STA。
// 后续新增灵敏度、地址、延时、输出模式等数值菜单时，继续往这里加。
//======================================================================
typedef enum
{
    IOT_APP_MENU_PARAM_NONE = 0,
    IOT_APP_MENU_PARAM_ATT,
    IOT_APP_MENU_PARAM_STA
} iot_app_menu_param_id_t;

#endif
