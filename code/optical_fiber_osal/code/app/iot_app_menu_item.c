#include "main.h"

#ifdef _IOT_APP_MENU_ITEM_H

//======================START==========================
/*
如果需要添加东西自行建立一个模块，调用本身存在的接口，不要修改本身内容
*/


iot_app_menu_t iot_app_menu = {0};
iot_app_menu_item_t* iot_app_menu_item_root;
iot_app_menu_item_t* iot_app_menu_item_setting_basic;
iot_app_menu_item_t* iot_app_menu_item_setting_three;
iot_app_menu_item_t* iot_app_menu_item_setting_power;
iot_app_menu_item_t* iot_app_menu_item_mode_fine;
iot_app_menu_item_t* iot_app_menu_item_mode_high_speed;
iot_app_menu_item_t* iot_app_menu_item_mode_mega;
iot_app_menu_item_t* iot_app_menu_item_mode_super;
iot_app_menu_item_t* iot_app_menu_item_setting_att;
iot_app_menu_item_t* iot_app_menu_item_setting_sta;
iot_app_menu_item_t* iot_app_menu_item_setting_end;
iot_app_menu_item_t* iot_app_menu_item_stg_fun;
iot_app_menu_item_t* iot_app_menu_item_stg_fun_dtec;
iot_app_menu_item_t* iot_app_menu_item_stg_disp;
iot_app_menu_item_t* iot_app_menu_item_stg_disp_rev;
iot_app_menu_item_t* iot_app_menu_item_stg_disp_acct;
iot_app_menu_item_t* iot_app_menu_item_stg_sys;
iot_app_menu_item_t* iot_app_menu_item_setting_end_end;

/*************************************************-*************************************************
*                                             FUNCTIONS
**************************************************-*****************^******************************/

// 创建并初始化一个菜单项
//iot_app_menu_item_t* CreateMenuItem(const char* text, void (*func)(iot_app_menu_item_t*), bool enabled , int level) {
//    iot_app_menu_item_t* item = osal_mem_alloc(sizeof(iot_app_menu_item_t));
//    if (item == NULL) return NULL;
//    
//    strncpy(item->text, text, sizeof(item->text) - 1);
//    item->text[sizeof(item->text) - 1] = '\0';
//    item->cb = func;
//    item->enabled = enabled;
//    item->parent = NULL;
//    item->children = NULL;
//    item->children_count = 0;
//	item->level = level;  // 初始等级设为0 
//	
//    return item;
//}
 
// 为父菜单项添加子菜单项
//void MenuItem_AddChild(iot_app_menu_item_t* parent, iot_app_menu_item_t* child) 
//{
//    if (parent == NULL || child == NULL) return;
//    
//    // 设置子项的父指针
//    child->parent = parent;
//	
//	// 设置子项的等级
//    child->level = parent->level + 1;
//    
//    // 如果父项还没有子项数组，先创建
//    if (parent->children == NULL) {
//        parent->children = osal_mem_alloc(sizeof(iot_app_menu_item_t*));
//        if (parent->children == NULL) return;
//        
//        parent->children[0] = child;
//        parent->children_count = 1;
//    } 
//    else {
//        // 否则重新分配内存以容纳新的子项
//        iot_app_menu_item_t** newChildren = osal_mem_alloc(sizeof(iot_app_menu_item_t*) * (parent->children_count + 1));
//        if (newChildren == NULL) return;
//        
//        // 复制原有子项指针
//        for (int i = 0; i < parent->children_count; i++) {
//            newChildren[i] = parent->children[i];
//        }
//        
//        // 添加新子项
//        newChildren[parent->children_count] = child;
//        parent->children_count++;
//        
//        // 释放旧数组（如果有）
//        if (parent->children != NULL) {
//            osal_mem_free(parent->children);
//        }
//        
//        parent->children = newChildren;
//    }
//}

// 在父菜单项的指定位置插入子菜单项
// position: 插入位置索引（从0开始），如果大于当前子项数量，则追加到末尾
//void MenuItem_InsertChild(iot_app_menu_item_t* parent, iot_app_menu_item_t* child, int position) {
//    if (parent == NULL || child == NULL) return;
//    
//    // 设置子项的父指针
//    child->parent = parent;
//    
//    // 如果位置超出范围，调整为末尾
//    if (position < 0) position = 0;
//    
//    // 情况1：父项还没有子项
//    if (parent->children == NULL || parent->children_count == 0) {
//        parent->children = osal_mem_alloc(sizeof(iot_app_menu_item_t*));
//        if (parent->children == NULL) return;
//        
//        parent->children[0] = child;
//        parent->children_count = 1;
//        return;
//    }
//    
//    // 确保位置不超过子项数量
//    if (position > parent->children_count) {
//        position = parent->children_count;
//    }
//    
//    // 分配新数组（多一个位置）
//    iot_app_menu_item_t** newChildren = osal_mem_alloc(sizeof(iot_app_menu_item_t*) * (parent->children_count + 1));
//    if (newChildren == NULL) return;
//    
//    // 复制插入位置前的子项
//    for (int i = 0; i < position; i++) {
//        newChildren[i] = parent->children[i];
//    }
//    
//    // 插入新子项
//    newChildren[position] = child;
//    
//    // 复制插入位置后的子项
//    for (int i = position; i < parent->children_count; i++) {
//        newChildren[i + 1] = parent->children[i];
//    }
//    
//    // 更新父项信息
//    parent->children_count++;
//    
//    // 释放旧数组
//    if (parent->children != NULL) {
//        osal_mem_free(parent->children);
//    }
//    
//    parent->children = newChildren;
//}
 
// 在父菜单项中查找指定文本的子菜单项
//iot_app_menu_item_t* MenuItem_FindChild(iot_app_menu_item_t* parent, const char* text) {
//    if (parent == NULL || text == NULL || parent->children == NULL) return NULL;
//    
//    for (int i = 0; i < parent->children_count; i++) {
//        if (strcmp(parent->children[i]->text, text) == 0) {
//            return parent->children[i];
//        }
//    }
//    
//    return NULL;
//}




// 返回当前菜单项的等级
//int Menu_GetCurrentLevel() {
//    if (iot_app_menu.current != NULL) {
//        return iot_app_menu.current->level;
//    }
//    return -1;  // 如果当前菜单项为空，返回-1表示错误
//}
 
/*
* 递归查找菜单项
* current 当前菜单项
* targetText 要查找的菜单文本
* 找到的菜单项指针，未找到则返回 NULL
*/
//static iot_app_menu_item_t* Menu_FindItemRecursive(iot_app_menu_item_t* current, const char* targetText) {
//    if (current == NULL || targetText == NULL) return NULL;

//    // 检查当前菜单是否匹配
//    if (strcmp(current->text, targetText) == 0) {
//        return current;
//    }

//    // 递归查找子菜单
//    if (current->children != NULL) {
//        for (int i = 0; i < current->children_count; i++) {
//            iot_app_menu_item_t* found = Menu_FindItemRecursive(current->children[i], targetText);
//            if (found != NULL) {
//                return found;
//            }
//        }
//    }

//    return NULL;
//}

//char *my_strdup(const char *str) {
//    if (str == NULL) return NULL;
//    size_t len = strlen(str) + 1;
//    char *copy = malloc(len);
//    if (copy) memcpy(copy, str, len);
//    return copy;
//}

/**
* 根据菜单文本导航到指定菜单
* targetText 目标菜单文本（支持绝对路径或相对路径）
* 是否成功切换（true=成功，false=未找到）
*/
//bool Menu_NavigateTo(const char* targetText) 
//{
//    // 检查输入参数是否有效（目标文本和菜单根节点不能为空）
//    if (targetText == NULL || iot_app_menu.root == NULL) return false;
// 
//    // 判断路径是否包含 '/'，若包含则为绝对路径（如 "Root Menu/FinE1234/hsp1234"）
//    if (strchr(targetText, '/') != NULL) {
//        // 复制路径字符串，避免修改原字符串（需手动实现 my_strdup，因 strdup 非标准）
//        char* path = my_strdup(targetText);
//        if (path == NULL) return false; // 分配失败
// 
//        // 使用 strtok 分割路径（首次调用，以 '/' 为分隔符）
//        char* token = strtok(path, "/"); // 如 "A/B/C" → 依次处理 "A"、"B"、"C"
//        // 从根菜单开始导航
//        iot_app_menu_item_t* current = iot_app_menu.root;
// 
//		 // 检查路径的第一级是否是根菜单本身
//        if (token != NULL && strcmp(current->text, token) == 0) {
//            // 路径的第一级是根菜单，继续处理下一级
//            token = strtok(NULL, "/");// 输入：NULL（表示继续分割之前的字符串）
//        } else {
//            // 路径的第一级不是根菜单，说明可能是相对路径或错误路径
//            // 但当前分支是绝对路径处理，所以直接返回失败
//            free(path);
//            return false;
//        }
//		
//        // 循环处理路径中的每一级菜单
//        while (token != NULL && current != NULL) {
//            // 在当前菜单的子菜单中查找与 token 匹配的项
//            iot_app_menu_item_t* found = NULL;
//            for (int i = 0; i < current->children_count; i++) {
//                // 比较子菜单文本是否与当前 token 一致
//                if (strcmp(current->children[i]->text, token) == 0) {
//                    found = current->children[i]; // 找到匹配项
//                    break;
//                }
//            }
// 
//            // 若未找到匹配的子菜单，释放路径内存并返回失败
//            if (found == NULL) {
//                free(path);
//                return false;
//            }
// 
//            // 移动到下一级菜单，并继续分割路径
//            current = found;
//            token = strtok(NULL, "/");
//        }
// 
//        // 释放临时路径字符串
//        free(path);
// 
//        // 若最终找到有效菜单项，更新当前菜单并返回成功
//        if (current != NULL) {
//            iot_app_menu.current = current;
//            return true;
//        }
//    } 
//    else {
//        // 相对路径处理（如 "hsp1234"），从根菜单递归查找目标项
//        iot_app_menu_item_t* found = Menu_FindItemRecursive(iot_app_menu.root, targetText);
//        if (found != NULL) {
//            iot_app_menu.current = found; // 更新当前菜单
//            return true;
//        }
//    }
// 
//    // 所有路径均未找到目标菜单，返回失败
//    return false;
//}

// 进入当前菜单的子菜单（下一级）
void iot_app_menu_enter_child_menu(void) 
{
    if (iot_app_menu.current->children_count == 0)
    {
        return;
    }
    
    // 菜单退出回调
    //Menu_Execute(2);

    //-- 先执行当前菜单退出，然后再在下面执行切换菜单
    if (iot_app_menu.current->enabled && iot_app_menu.current->cb_exit)
    {
        iot_app_menu.current->cb_exit(iot_app_menu.current);
    }
	
    // 如果有记录的子菜单指针，则进入该记录的子菜单
    if (iot_app_menu.current->child_menu != NULL) 
    {
        iot_app_menu.current = iot_app_menu.current->child_menu;
    } 
    // 否则进入第一个子菜单
    else 
    {
        iot_app_menu.current = iot_app_menu.current->children[0];
    }

    //-- 切换菜单后进行一次进入回调函数
    if (iot_app_menu.current->enabled && iot_app_menu.current->cb_enter)
    {
        iot_app_menu.current->cb_enter(iot_app_menu.current);
    }
	
    // 菜单进入回调
    //Menu_Execute(1);
}

// 返回父菜单（上一级）
// record 是否记录当前子菜单（true=记录，false=不记录）
void iot_app_menu_return_parent_menu(bool record) 
{
    if (iot_app_menu.current->parent == NULL)
    {
        return;
    }
    
	// 菜单退出回调
	//Menu_Execute(2);

    //-- 先执行当前菜单退出，然后再在下面执行切换菜单
    if (iot_app_menu.current->enabled && iot_app_menu.current->cb_exit)
    {
        iot_app_menu.current->cb_exit(iot_app_menu.current);
    }
	
    // 如果需要记录，则更新父菜单的 child_menu
    if (record) 
    {
        iot_app_menu.current->parent->child_menu = iot_app_menu.current;
    }
	
    // 返回父菜单
    iot_app_menu.current = iot_app_menu.current->parent;

    //-- 切换菜单后进行一次进入回调函数
    if (iot_app_menu.current->enabled && iot_app_menu.current->cb_enter)
    {
        iot_app_menu.current->cb_enter(iot_app_menu.current);
    }
    
	// 菜单进入回调
	//Menu_Execute(1);
}

// 切换到指定菜单
void iot_app_menu_designative_menu(iot_app_menu_item_t* item      )
{
	//退出当前菜单
    if (iot_app_menu.current->enabled && iot_app_menu.current->cb_exit)
    {
        iot_app_menu.current->cb_exit(iot_app_menu.current);
    }

	//设定当前菜单为指定菜单
    iot_app_menu.current = item;

	//执行菜单回调
    if (iot_app_menu.current->enabled && iot_app_menu.current->cb_enter)
    {
        iot_app_menu.current->cb_enter(iot_app_menu.current);
    }
}

// 切换到下一个同级菜单
void iot_app_menu_switch_next(void) 
{
    iot_app_menu_item_t *parent = iot_app_menu.current->parent;
    if (parent == NULL) 
    {
        return; // 根菜单没有同级菜单
    }
	
	// 菜单退出回调
	//Menu_Execute(2);

    //-- 先执行当前菜单退出，然后再在下面执行切换菜单
    if (iot_app_menu.current->enabled && iot_app_menu.current->cb_exit)
    {
        iot_app_menu.current->cb_exit(iot_app_menu.current);
    }
 
    for (int i = 0; i < parent->children_count; i++) 
    {
        if (parent->children[i] != iot_app_menu.current) 
        {
            continue;
        }
        
        int next_index = (i + 1) % parent->children_count; // 循环切换
        iot_app_menu.current = parent->children[next_index];
		
		// 菜单进入回调
		//Menu_Execute(1);
		
        //-- 切换菜单后进行一次进入回调函数
        if (iot_app_menu.current->enabled && iot_app_menu.current->cb_enter)
        {
            iot_app_menu.current->cb_enter(iot_app_menu.current);
        }
        
        break;
    }
}

// 切换到上一个同级菜单
void iot_app_menu_switch_prev(void) 
{
    iot_app_menu_item_t *parent = iot_app_menu.current->parent;
    if (parent == NULL) 
    {
        return; // 根菜单没有同级菜单
    }
 
	// 菜单退出回调
	//Menu_Execute(2);

    //-- 先执行当前菜单退出，然后再在下面执行切换菜单
    if (iot_app_menu.current->enabled && iot_app_menu.current->cb_exit)
    {
        iot_app_menu.current->cb_exit(iot_app_menu.current);
    }
	
    for (int i = 0; i < parent->children_count; i++) 
    {
        if (parent->children[i] != iot_app_menu.current) 
        {
            continue;
        }
        
        int next_index = (i - 1 + parent->children_count) % parent->children_count; // 循环切换
        iot_app_menu.current = parent->children[next_index];
		
		// 菜单进入回调
		//Menu_Execute(1);

        //-- 切换菜单后进行一次进入回调函数
        if (iot_app_menu.current->enabled && iot_app_menu.current->cb_enter)
        {
            iot_app_menu.current->cb_enter(iot_app_menu.current);
        }
		
        break;
    }
}

// 获取当前菜单项
//iot_app_menu_item_t* Menu_GetCurrent() 
//{
//    return iot_app_menu.current;
//}

// 执行当前菜单项的回调函数
//void Menu_Execute(char wichcallback) 
//{
//    if (iot_app_menu.current->cb != NULL && iot_app_menu.current->enabled) 
//    {
//        iot_app_menu.current->which_callback = wichcallback;		
//		iot_app_menu.current->cb(iot_app_menu.current);
//    }
//}
//如果需要添加东西自行建立一个模块，调用本身存在的接口，不要修改本身内容
//=========================END============================


// 菜单是否启动
bool iot_app_menu_is_active(void)
{
	return iot_app_menu.running;
}
 
// 停止菜单系统
void iot_app_menu_stop(void) 
{
    if (iot_app_menu.running) 
    {
		iot_app_menu.current = iot_app_menu.root;
        iot_app_menu.running = false;
    }
}

// 启动菜单系统
void iot_app_menu_start(void) 
{
    if (!iot_app_menu.running) 
    {
		iot_app_menu.current = iot_app_menu.root;
        iot_app_menu.running = true;
    }
}

// 统一创建菜单树，返回树根 ，注册回调
void iot_app_menu_create_all_item(void) 
{
    // 创建根项
    iot_app_menu_item_root = osal_mem_alloc(sizeof(iot_app_menu_item_t));
    memset((uint8*)iot_app_menu_item_root, 0, sizeof(iot_app_menu_item_t));
    iot_app_menu_item_root->text = IOT_APP_MENU_ITEM_TEXT_STRING_ROOT;
    iot_app_menu_item_root->enabled = true;
    iot_app_menu_item_root->level = 0;
    iot_app_menu_item_root->cb_enter = NULL;
    iot_app_menu_item_root->cb_exit  = NULL;
    iot_app_menu_item_root->cb_click_keys_1 = NULL;
    iot_app_menu_item_root->cb_click_keys_2 = NULL;
    iot_app_menu_item_root->cb_hold_keys    = iot_app_menu_item_root_cb_hold_key;
    iot_app_menu_item_root->parent = NULL;
    iot_app_menu_item_root->children = NULL;
    iot_app_menu_item_root->children_count = 0;

    // 1.基础设置
    iot_app_menu_item_setting_basic = osal_mem_alloc(sizeof(iot_app_menu_item_t));
    memset((uint8*)iot_app_menu_item_setting_basic, 0, sizeof(iot_app_menu_item_t));
    iot_app_menu_item_setting_basic->text = IOT_APP_MENU_ITEM_TEXT_STRING_SETTING_BASE;
    iot_app_menu_item_setting_basic->enabled = true;
    iot_app_menu_item_setting_basic->level = 1;
    iot_app_menu_item_setting_basic->cb_enter = NULL;
    iot_app_menu_item_setting_basic->cb_exit  = NULL;
    iot_app_menu_item_setting_basic->cb_click_keys_1 = iot_app_menu_item_level_1_cb_click_key;
    iot_app_menu_item_setting_basic->cb_click_keys_2 = NULL;
    iot_app_menu_item_setting_basic->cb_hold_keys    = NULL;
    iot_app_menu_item_setting_basic->parent = iot_app_menu_item_root;  // 父菜单是根菜单
    iot_app_menu_item_setting_basic->children = NULL;
    iot_app_menu_item_setting_basic->children_count = 0;

        // 1.1功率设置
        iot_app_menu_item_setting_power = osal_mem_alloc(sizeof(iot_app_menu_item_t));
        memset((uint8*)iot_app_menu_item_setting_power, 0, sizeof(iot_app_menu_item_t));
        iot_app_menu_item_setting_power->text = IOT_APP_MENU_ITEM_TEXT_STRING_SETTING_POWER;
        iot_app_menu_item_setting_power->enabled = true;
        iot_app_menu_item_setting_power->level = 2;
        iot_app_menu_item_setting_power->cb_enter = NULL;
        iot_app_menu_item_setting_power->cb_exit = NULL;
        iot_app_menu_item_setting_power->cb_click_keys_1 = iot_app_menu_item_level_2_cb_click_key;
        iot_app_menu_item_setting_power->cb_click_keys_2 = NULL;
        iot_app_menu_item_setting_power->cb_hold_keys    = NULL;
        iot_app_menu_item_setting_power->parent = iot_app_menu_item_setting_basic;  // 父菜单是basic_setting
        iot_app_menu_item_setting_power->children = NULL;
        iot_app_menu_item_setting_power->children_count = 0;

            // 1.1.1fine模式
            iot_app_menu_item_mode_fine = osal_mem_alloc(sizeof(iot_app_menu_item_t));
            memset((uint8*)iot_app_menu_item_mode_fine, 0, sizeof(iot_app_menu_item_t));
            iot_app_menu_item_mode_fine->text = IOT_APP_MENU_ITEM_TEXT_STRING_MODE_FINE;
            iot_app_menu_item_mode_fine->enabled = true;
            iot_app_menu_item_mode_fine->level = 3;
            iot_app_menu_item_mode_fine->mode = IOT_APP_OPTICAL_MODE_FINE;
            iot_app_menu_item_mode_fine->cb_enter = iot_app_menu_item_normal_cb_enter;
            iot_app_menu_item_mode_fine->cb_exit  = iot_app_menu_item_normal_cb_exit;
            iot_app_menu_item_mode_fine->cb_click_keys_1 = iot_app_menu_item_level_3_cb_click_key;
            iot_app_menu_item_mode_fine->cb_click_keys_2 = iot_app_menu_item_setting_power_child_cb_click_key;
            iot_app_menu_item_mode_fine->cb_hold_keys    = NULL;
            iot_app_menu_item_mode_fine->parent   = iot_app_menu_item_setting_power;  
            iot_app_menu_item_mode_fine->children = NULL;
            iot_app_menu_item_mode_fine->children_count = 0;

            // 1.1.2highspeed模式
            iot_app_menu_item_mode_high_speed = osal_mem_alloc(sizeof(iot_app_menu_item_t));
            memset((uint8*)iot_app_menu_item_mode_high_speed, 0, sizeof(iot_app_menu_item_t));
            iot_app_menu_item_mode_high_speed->text = IOT_APP_MENU_ITEM_TEXT_STRING_MODE_HIGH_SPEED;
            iot_app_menu_item_mode_high_speed->enabled = true;
            iot_app_menu_item_mode_high_speed->level = 3;
            iot_app_menu_item_mode_high_speed->mode = IOT_APP_OPTICAL_MODE_HIGH_SPEED;
            iot_app_menu_item_mode_high_speed->cb_enter = iot_app_menu_item_normal_cb_enter;
            iot_app_menu_item_mode_high_speed->cb_exit  = iot_app_menu_item_normal_cb_exit;
            iot_app_menu_item_mode_high_speed->cb_click_keys_1 = iot_app_menu_item_level_3_cb_click_key;
            iot_app_menu_item_mode_high_speed->cb_click_keys_2 = iot_app_menu_item_setting_power_child_cb_click_key;
            iot_app_menu_item_mode_high_speed->cb_hold_keys    = NULL;
            iot_app_menu_item_mode_high_speed->parent = iot_app_menu_item_setting_power; 
            iot_app_menu_item_mode_high_speed->children = NULL;
            iot_app_menu_item_mode_high_speed->children_count = 0;

            //1.1.3 mega模式
            iot_app_menu_item_mode_mega = osal_mem_alloc(sizeof(iot_app_menu_item_t));
            memset((uint8*)iot_app_menu_item_mode_mega, 0, sizeof(iot_app_menu_item_t));
            iot_app_menu_item_mode_mega->text = IOT_APP_MENU_ITEM_TEXT_STRING_MODE_MEGA;
            iot_app_menu_item_mode_mega->enabled = true;
            iot_app_menu_item_mode_mega->level = 3;
            iot_app_menu_item_mode_mega->mode = IOT_APP_OPTICAL_MODE_MEGA;
            iot_app_menu_item_mode_mega->cb_enter = iot_app_menu_item_normal_cb_enter;
            iot_app_menu_item_mode_mega->cb_exit  = iot_app_menu_item_normal_cb_exit;
            iot_app_menu_item_mode_mega->cb_click_keys_1 = iot_app_menu_item_level_3_cb_click_key;
            iot_app_menu_item_mode_mega->cb_click_keys_2 = iot_app_menu_item_setting_power_child_cb_click_key;
            iot_app_menu_item_mode_mega->cb_hold_keys    = NULL;
            iot_app_menu_item_mode_mega->parent = iot_app_menu_item_setting_power;  
            iot_app_menu_item_mode_mega->children = NULL;
            iot_app_menu_item_mode_mega->children_count = 0;

            //1.1.4 super模式
            iot_app_menu_item_mode_super = osal_mem_alloc(sizeof(iot_app_menu_item_t));
            memset((uint8*)iot_app_menu_item_mode_super, 0, sizeof(iot_app_menu_item_t));
            iot_app_menu_item_mode_super->text = IOT_APP_MENU_ITEM_TEXT_STRING_MODE_SUPER;
            iot_app_menu_item_mode_super->enabled = true;
            iot_app_menu_item_mode_super->level = 3;
            iot_app_menu_item_mode_super->mode = IOT_APP_OPTICAL_MODE_SUPER;
            iot_app_menu_item_mode_super->cb_enter = iot_app_menu_item_normal_cb_enter;
            iot_app_menu_item_mode_super->cb_exit  = iot_app_menu_item_normal_cb_exit;
            iot_app_menu_item_mode_super->cb_click_keys_1 = iot_app_menu_item_level_3_cb_click_key;
            iot_app_menu_item_mode_super->cb_click_keys_2 = iot_app_menu_item_setting_power_child_cb_click_key;
            iot_app_menu_item_mode_super->cb_hold_keys    = NULL;
            iot_app_menu_item_mode_super->parent = iot_app_menu_item_setting_power;  
            iot_app_menu_item_mode_super->children = NULL;
            iot_app_menu_item_mode_super->children_count = 0;

            // 分配功率设置的子菜单数组
            iot_app_menu_item_setting_power->children = osal_mem_alloc(sizeof(iot_app_menu_item_t*) * 4);
            iot_app_menu_item_setting_power->children[0] = iot_app_menu_item_mode_fine;
            iot_app_menu_item_setting_power->children[1] = iot_app_menu_item_mode_high_speed;
            iot_app_menu_item_setting_power->children[2] = iot_app_menu_item_mode_mega;
            iot_app_menu_item_setting_power->children[3] = iot_app_menu_item_mode_super;
            iot_app_menu_item_setting_power->children_count = 4;

        // 1.2 ATT设置
        iot_app_menu_item_setting_att = osal_mem_alloc(sizeof(iot_app_menu_item_t));
        memset((uint8*)iot_app_menu_item_setting_att, 0, sizeof(iot_app_menu_item_t));
        iot_app_menu_item_setting_att->text = IOT_APP_MENU_ITEM_TEXT_STRING_SET_ATT;
        iot_app_menu_item_setting_att->enabled = true;
        iot_app_menu_item_setting_att->level = 2;
        iot_app_menu_item_setting_att->cb_enter = iot_app_menu_item_set_att_cb_enter;
        iot_app_menu_item_setting_att->cb_exit  = iot_app_menu_item_set_att_cb_exit;
        iot_app_menu_item_setting_att->cb_click_keys_1 = iot_app_menu_item_level_2_cb_click_key;
        iot_app_menu_item_setting_att->cb_click_keys_2 = iot_app_menu_item_set_att_cb_click_key;
        iot_app_menu_item_setting_att->cb_hold_keys    = iot_app_menu_item_set_att_cb_hold_key;
        iot_app_menu_item_setting_att->cb_release_keys = iot_app_menu_item_set_att_cb_release_key;
        iot_app_menu_item_setting_att->parent = iot_app_menu_item_setting_basic;  // 父菜单是basic_setting
        iot_app_menu_item_setting_att->children = NULL;
        iot_app_menu_item_setting_att->children_count = 0;

        // 1.2.1 STA设置
        iot_app_menu_item_setting_sta = osal_mem_alloc(sizeof(iot_app_menu_item_t));
        memset((uint8*)iot_app_menu_item_setting_sta, 0, sizeof(iot_app_menu_item_t));
        iot_app_menu_item_setting_sta->text = IOT_APP_MENU_ITEM_TEXT_STRING_SET_STA;
        iot_app_menu_item_setting_sta->enabled = true;
        iot_app_menu_item_setting_sta->level = 2;
        iot_app_menu_item_setting_sta->cb_enter = iot_app_menu_item_set_sta_cb_enter;
        iot_app_menu_item_setting_sta->cb_exit  = iot_app_menu_item_set_sta_cb_exit;
        iot_app_menu_item_setting_sta->cb_click_keys_1 = iot_app_menu_item_level_2_cb_click_key;
        iot_app_menu_item_setting_sta->cb_click_keys_2 = iot_app_menu_item_set_sta_cb_click_key;
        iot_app_menu_item_setting_sta->cb_hold_keys    = iot_app_menu_item_set_sta_cb_hold_key;
        iot_app_menu_item_setting_sta->cb_release_keys = iot_app_menu_item_set_sta_cb_release_key;
        iot_app_menu_item_setting_sta->parent = iot_app_menu_item_setting_basic;  // 父菜单是basic_setting
        iot_app_menu_item_setting_sta->children = NULL;
        iot_app_menu_item_setting_sta->children_count = 0;
		
		//1.3 有关灵敏度设置的菜单
//		iot_app_menu_item_t* about_setting = osal_mem_alloc(sizeof(iot_app_menu_item_t));
//		strcpy(about_setting->text, "aboutset");
//		about_setting->cb = onItem1Click;  
//		about_setting->enabled = true;
//		about_setting->parent = iot_app_menu_item_setting_basic;
//		about_setting->children = NULL;
//		about_setting->children_count = 0;
//		about_setting->level = 2;
			
//			// 1.3.1 标志灵敏度设置
//			iot_app_menu_item_t* sensitivity_mode = osal_mem_alloc(sizeof(iot_app_menu_item_t));
//			strcpy(sensitivity_mode->text, " SET std");
//			sensitivity_mode->cb = onItem1Click;
//			sensitivity_mode->enabled = true;
//			sensitivity_mode->parent = about_setting;  
//			sensitivity_mode->children = NULL;
//			sensitivity_mode->children_count = 0;
//			sensitivity_mode->level = 3;
//			
//			// 1.3.1 百分比校准
//			iot_app_menu_item_t* percentage_mode = osal_mem_alloc(sizeof(iot_app_menu_item_t));
//			strcpy(percentage_mode->text, " SETSETP");
//			percentage_mode->cb = onItem1Click;
//			percentage_mode->enabled = true;
//			percentage_mode->parent = about_setting;  
//			percentage_mode->children = NULL;
//			percentage_mode->children_count = 0;
//			percentage_mode->level = 3;
//			
//			// 1.3.1 零点迁移
//			iot_app_menu_item_t* zeroshift_mode = osal_mem_alloc(sizeof(iot_app_menu_item_t));
//			strcpy(zeroshift_mode->text, " SETOSET");
//			zeroshift_mode->cb = onItem1Click;
//			zeroshift_mode->enabled = true;
//			zeroshift_mode->parent = about_setting;  
//			zeroshift_mode->children = NULL;
//			zeroshift_mode->children_count = 0;
//			zeroshift_mode->level = 3;

//			// 分配功率设置的子菜单数组
//			about_setting->children = osal_mem_alloc(sizeof(iot_app_menu_item_t*) * 3);
//			about_setting->children[0] = sensitivity_mode;
//			about_setting->children[1] = percentage_mode;
//			about_setting->children[2] = zeroshift_mode;
//			about_setting->children_count = 3;

        //1.4 有关三大模式设置的菜单
        iot_app_menu_item_setting_three = osal_mem_alloc(sizeof(iot_app_menu_item_t));
        memset((uint8*)iot_app_menu_item_setting_three, 0, sizeof(iot_app_menu_item_t));
        iot_app_menu_item_setting_three->text = IOT_APP_MENU_ITEM_TEXT_STRING_SETTING_THREE;
        iot_app_menu_item_setting_three->enabled = true;
        iot_app_menu_item_setting_three->level = 2;
        iot_app_menu_item_setting_three->cb_enter = NULL;
        iot_app_menu_item_setting_three->cb_exit  = NULL;
        iot_app_menu_item_setting_three->cb_click_keys_1 = iot_app_menu_item_level_2_cb_click_key;
        iot_app_menu_item_setting_three->cb_click_keys_2 = NULL;
        iot_app_menu_item_setting_three->cb_hold_keys    = NULL;
        iot_app_menu_item_setting_three->parent = iot_app_menu_item_setting_basic;
        iot_app_menu_item_setting_three->children = NULL;
        iot_app_menu_item_setting_three->children_count = 0;

            //1.4.1 End设置
            iot_app_menu_item_setting_end = osal_mem_alloc(sizeof(iot_app_menu_item_t));
            memset((uint8*)iot_app_menu_item_setting_end, 0, sizeof(iot_app_menu_item_t));
            iot_app_menu_item_setting_end->text = IOT_APP_MENU_ITEM_TEXT_STRING_END;
            iot_app_menu_item_setting_end->enabled = true;
            iot_app_menu_item_setting_end->level = 3;
            iot_app_menu_item_setting_end->cb_enter = iot_app_menu_item_end_cb_enter;
            iot_app_menu_item_setting_end->cb_exit	= iot_app_menu_item_end_cb_exit;
            iot_app_menu_item_setting_end->cb_click_keys_1 = iot_app_menu_item_level_3_cb_click_key;
            iot_app_menu_item_setting_end->cb_click_keys_2 = NULL;
            iot_app_menu_item_setting_end->cb_hold_keys    = NULL;
            iot_app_menu_item_setting_end->parent = iot_app_menu_item_setting_three;
            iot_app_menu_item_setting_end->children = NULL;
            iot_app_menu_item_setting_end->children_count = 0;

            //1.4.2 检测设置模式
            iot_app_menu_item_stg_fun = osal_mem_alloc(sizeof(iot_app_menu_item_t));
            memset((uint8*)iot_app_menu_item_stg_fun, 0, sizeof(iot_app_menu_item_t));
            iot_app_menu_item_stg_fun->text = IOT_APP_MENU_ITEM_TEXT_STRING_FUN;
            iot_app_menu_item_stg_fun->enabled = true;
            iot_app_menu_item_stg_fun->level = 3;
            iot_app_menu_item_stg_fun->cb_enter = iot_app_menu_item_stg_fun_cb_enter;
            iot_app_menu_item_stg_fun->cb_exit  = iot_app_menu_item_stg_fun_cb_exit;
            iot_app_menu_item_stg_fun->cb_click_keys_1 = iot_app_menu_item_level_3_cb_click_key;
            iot_app_menu_item_stg_fun->cb_click_keys_2 = NULL;
            iot_app_menu_item_stg_fun->cb_hold_keys    = NULL;
            iot_app_menu_item_stg_fun->parent = iot_app_menu_item_setting_three;
            iot_app_menu_item_stg_fun->children = NULL;
            iot_app_menu_item_stg_fun->children_count = 0;

                //1.4.2.1 区域检测模式
                iot_app_menu_item_stg_fun_dtec = osal_mem_alloc(sizeof(iot_app_menu_item_t));
                memset((uint8*)iot_app_menu_item_stg_fun_dtec, 0, sizeof(iot_app_menu_item_t));
                iot_app_menu_item_stg_fun_dtec->text = IOT_APP_MENU_ITEM_TEXT_STRING_FUN_DTEC;
                iot_app_menu_item_stg_fun_dtec->enabled = true;
                iot_app_menu_item_stg_fun_dtec->level = 3;
                iot_app_menu_item_stg_fun_dtec->cb_enter = iot_app_menu_item_stg_fun_dtec_cb_enter;
                iot_app_menu_item_stg_fun_dtec->cb_exit  = iot_app_menu_item_stg_fun_dtec_cb_exit;
                iot_app_menu_item_stg_fun_dtec->cb_click_keys_1 = iot_app_menu_item_level_4_cb_click_key;
                iot_app_menu_item_stg_fun_dtec->cb_click_keys_2 = NULL;
                iot_app_menu_item_stg_fun_dtec->cb_hold_keys    = NULL;
                iot_app_menu_item_stg_fun_dtec->parent = iot_app_menu_item_stg_fun;
                iot_app_menu_item_stg_fun_dtec->children = NULL;
                iot_app_menu_item_stg_fun_dtec->children_count = 0;

                iot_app_menu_item_stg_fun->children = osal_mem_alloc(sizeof(iot_app_menu_item_t*) * 1);
                iot_app_menu_item_stg_fun->children[0] = iot_app_menu_item_stg_fun_dtec;
                iot_app_menu_item_stg_fun->children_count = 1;

            //1.4.3 显示设置模式
            iot_app_menu_item_stg_disp = osal_mem_alloc(sizeof(iot_app_menu_item_t));
            memset((uint8*)iot_app_menu_item_stg_disp, 0, sizeof(iot_app_menu_item_t));
            iot_app_menu_item_stg_disp->text = IOT_APP_MENU_ITEM_TEXT_STRING_DISP;
            iot_app_menu_item_stg_disp->enabled = true;
            iot_app_menu_item_stg_disp->level = 3;
            iot_app_menu_item_stg_disp->cb_enter = iot_app_menu_item_stg_disp_cb_enter;
            iot_app_menu_item_stg_disp->cb_exit  = iot_app_menu_item_stg_disp_cb_exit;
            iot_app_menu_item_stg_disp->cb_click_keys_1 = iot_app_menu_item_level_3_cb_click_key;
            iot_app_menu_item_stg_disp->cb_click_keys_2 = NULL;
            iot_app_menu_item_stg_disp->cb_hold_keys    = NULL;
            iot_app_menu_item_stg_disp->parent = iot_app_menu_item_setting_three;
            iot_app_menu_item_stg_disp->children = NULL;
            iot_app_menu_item_stg_disp->children_count = 0;

                //1.4.3.1 反相显示
                iot_app_menu_item_stg_disp_rev = osal_mem_alloc(sizeof(iot_app_menu_item_t));
                memset((uint8*)iot_app_menu_item_stg_disp_rev, 0, sizeof(iot_app_menu_item_t));
                iot_app_menu_item_stg_disp_rev->text = IOT_APP_MENU_ITEM_TEXT_STRING_DISP_REV;
                iot_app_menu_item_stg_disp_rev->enabled = true;
                iot_app_menu_item_stg_disp_rev->level = 4;
                iot_app_menu_item_stg_disp_rev->cb_enter = iot_app_menu_item_stg_disp_rev_cb_enter;
                iot_app_menu_item_stg_disp_rev->cb_exit  = iot_app_menu_item_stg_disp_rev_cb_exit;
                iot_app_menu_item_stg_disp_rev->cb_click_keys_1 = iot_app_menu_item_level_4_cb_click_key;
                iot_app_menu_item_stg_disp_rev->cb_click_keys_2 = NULL;
                iot_app_menu_item_stg_disp_rev->cb_hold_keys    = NULL;
                iot_app_menu_item_stg_disp_rev->parent = iot_app_menu_item_stg_disp;
                iot_app_menu_item_stg_disp_rev->children = NULL;
                iot_app_menu_item_stg_disp_rev->children_count = 0;

                //1.4.3.2 计数功能
                iot_app_menu_item_stg_disp_acct = osal_mem_alloc(sizeof(iot_app_menu_item_t));
                memset((uint8*)iot_app_menu_item_stg_disp_acct, 0, sizeof(iot_app_menu_item_t));
                iot_app_menu_item_stg_disp_acct->text = IOT_APP_MENU_ITEM_TEXT_STRING_DISP_ACCT;
                iot_app_menu_item_stg_disp_acct->enabled = true;
                iot_app_menu_item_stg_disp_acct->level = 4;
                iot_app_menu_item_stg_disp_acct->cb_enter = iot_app_menu_item_stg_disp_acct_cb_enter;
                iot_app_menu_item_stg_disp_acct->cb_exit  = iot_app_menu_item_stg_disp_acct_cb_exit;
                iot_app_menu_item_stg_disp_acct->cb_click_keys_1 = iot_app_menu_item_level_4_cb_click_key;
                iot_app_menu_item_stg_disp_acct->cb_click_keys_2 = NULL;
                iot_app_menu_item_stg_disp_acct->cb_hold_keys    = NULL;
                iot_app_menu_item_stg_disp_acct->parent = iot_app_menu_item_stg_disp;
                iot_app_menu_item_stg_disp_acct->children = NULL;
                iot_app_menu_item_stg_disp_acct->children_count = 0;

                iot_app_menu_item_stg_disp->children = osal_mem_alloc(sizeof(iot_app_menu_item_t*) * 2);
                iot_app_menu_item_stg_disp->children[0] = iot_app_menu_item_stg_disp_rev;
                iot_app_menu_item_stg_disp->children[1] = iot_app_menu_item_stg_disp_acct;
                iot_app_menu_item_stg_disp->children_count = 2;

            //1.4.4 系统设置模式
            iot_app_menu_item_stg_sys = osal_mem_alloc(sizeof(iot_app_menu_item_t));
            memset((uint8*)iot_app_menu_item_stg_sys, 0, sizeof(iot_app_menu_item_t));
            iot_app_menu_item_stg_sys->text = IOT_APP_MENU_ITEM_TEXT_STRING_SYS;
            iot_app_menu_item_stg_sys->enabled = true;
            iot_app_menu_item_stg_sys->level = 3;
            iot_app_menu_item_stg_sys->cb_enter = iot_app_menu_item_stg_sys_cb_enter;
            iot_app_menu_item_stg_sys->cb_exit	= iot_app_menu_item_stg_sys_cb_exit;
            iot_app_menu_item_stg_sys->cb_click_keys_1 = iot_app_menu_item_level_3_cb_click_key;
            iot_app_menu_item_stg_sys->cb_click_keys_2 = NULL;
            iot_app_menu_item_stg_sys->cb_hold_keys    = NULL;
            iot_app_menu_item_stg_sys->parent = iot_app_menu_item_setting_three;
            iot_app_menu_item_stg_sys->children = NULL;
            iot_app_menu_item_stg_sys->children_count = 0;

            //分配三大模式设置的子菜单数组
            iot_app_menu_item_setting_three->children = osal_mem_alloc(sizeof(iot_app_menu_item_t*) * 4);
            iot_app_menu_item_setting_three->children[0] = iot_app_menu_item_setting_end;
            iot_app_menu_item_setting_three->children[1] = iot_app_menu_item_stg_fun;
            iot_app_menu_item_setting_three->children[2] = iot_app_menu_item_stg_disp;
            iot_app_menu_item_setting_three->children[3] = iot_app_menu_item_stg_sys;
            iot_app_menu_item_setting_three->children_count = 4;

//			// 1.4.1检测设置
//			iot_app_menu_item_t* check_setting = osal_mem_alloc(sizeof(iot_app_menu_item_t));
//			strcpy(check_setting->text, "stg- Fun");
//			check_setting->cb = onItem1Click;
//			check_setting->enabled = true;
//			check_setting->parent = iot_app_menu_item_setting_end;
//			check_setting->children = NULL;
//			check_setting->children_count = 0;
//			check_setting->level = 3;

//			// 1.4.2显示设置
//			iot_app_menu_item_t* disp_setting = osal_mem_alloc(sizeof(iot_app_menu_item_t));
//			strcpy(disp_setting->text, "stg-disp");
//			disp_setting->cb = onItem1Click;
//			disp_setting->enabled = true;
//			disp_setting->parent = iot_app_menu_item_setting_end;
//			disp_setting->children = NULL;
//			disp_setting->children_count = 0;
//			disp_setting->level = 3;

//			// 1.4.3系统设置
//			iot_app_menu_item_t* sys_setting = osal_mem_alloc(sizeof(iot_app_menu_item_t));
//			strcpy(sys_setting->text, "stg- SYS");
//			sys_setting->cb = onItem1Click;
//			sys_setting->enabled = true;
//			sys_setting->parent = iot_app_menu_item_setting_end;
//			sys_setting->children = NULL;
//			sys_setting->children_count = 0;
//			sys_setting->level = 3;	
//			
//			// 分配三大模式设置的子菜单数组
//			iot_app_menu_item_setting_end->children = osal_mem_alloc(sizeof(iot_app_menu_item_t*) * 3);
//			iot_app_menu_item_setting_end->children[0] = check_setting;
//			iot_app_menu_item_setting_end->children[1] = disp_setting;
//			iot_app_menu_item_setting_end->children[2] = sys_setting;
//			iot_app_menu_item_setting_end->children_count = 3;

        //1.5 结束项
        iot_app_menu_item_setting_end_end = osal_mem_alloc(sizeof(iot_app_menu_item_t));
        memset((uint8*)iot_app_menu_item_setting_end_end, 0, sizeof(iot_app_menu_item_t));
        iot_app_menu_item_setting_end_end->text = IOT_APP_MENU_ITEM_TEXT_STRING_END_END;
        iot_app_menu_item_setting_end_end->enabled = true;
        iot_app_menu_item_setting_end_end->level = 2;
        iot_app_menu_item_setting_end_end->cb_enter = iot_app_menu_item_end_end_cb_enter;
        iot_app_menu_item_setting_end_end->cb_exit  = iot_app_menu_item_end_end_cb_exit;
        iot_app_menu_item_setting_end_end->cb_click_keys_1 = iot_app_menu_item_level_2_cb_click_key;
        iot_app_menu_item_setting_end_end->cb_click_keys_2 = NULL;
        iot_app_menu_item_setting_end_end->cb_hold_keys    = NULL;
        iot_app_menu_item_setting_end_end->parent = iot_app_menu_item_setting_basic;
        iot_app_menu_item_setting_end_end->children = NULL;
        iot_app_menu_item_setting_end_end->children_count = 0;

	// 分配基础设置的子菜单数组
//	iot_app_menu_item_setting_basic->children = osal_mem_alloc(sizeof(iot_app_menu_item_t*) * 5);
//	iot_app_menu_item_setting_basic->children[0] = iot_app_menu_item_setting_power;
//	iot_app_menu_item_setting_basic->children[1] = iot_app_menu_item_setting_att;
//	iot_app_menu_item_setting_basic->children[2] = about_setting;
//	iot_app_menu_item_setting_basic->children[3] = iot_app_menu_item_setting_end;
//	iot_app_menu_item_setting_basic->children[4] = iot_app_menu_item_setting_end_end;
//	iot_app_menu_item_setting_basic->children_count = 5;
    iot_app_menu_item_setting_basic->children = osal_mem_alloc(sizeof(iot_app_menu_item_t*) * 5);
    iot_app_menu_item_setting_basic->children[0] = iot_app_menu_item_setting_power;
    iot_app_menu_item_setting_basic->children[1] = iot_app_menu_item_setting_att;
    iot_app_menu_item_setting_basic->children[2] = iot_app_menu_item_setting_sta;
    iot_app_menu_item_setting_basic->children[3] = iot_app_menu_item_setting_three;
    iot_app_menu_item_setting_basic->children[4] = iot_app_menu_item_setting_end_end;
    iot_app_menu_item_setting_basic->children_count = 5;


    // 分配根项子菜单数组
    iot_app_menu_item_root->children = osal_mem_alloc(sizeof(iot_app_menu_item_t*) * 1);
    iot_app_menu_item_root->children[0] = iot_app_menu_item_setting_basic;
    iot_app_menu_item_root->children_count = 1;
}

void iot_app_menu_item_init(void) 
{
    iot_app_menu_create_all_item();// 动态创建菜单，所有菜单都在这个函数里编辑好
    
    iot_app_menu.root    = iot_app_menu_item_root;
    iot_app_menu.current = iot_app_menu_item_root;
    
    iot_app_menu.running = false;
}


#endif


