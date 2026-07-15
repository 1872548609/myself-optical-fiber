#include "main.h"

#ifdef _IOT_APP_MENU_ITEM_H

//======================START==========================
/*
如果需要添加东西自行建立一个模块，调用本身存在的接口，不要修改本身内容
*/

/*************************************************-*************************************************
*                                             FUNCTIONS
**************************************************-*****************^******************************/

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



void iot_app_menu_item_init(void) 
{
    iot_app_menu_create_all_item();// 动态创建菜单，所有菜单都在这个函数里编辑好
    
    iot_app_menu.root    = iot_app_menu_item_root;
    iot_app_menu.current = iot_app_menu_item_root;
    
    iot_app_menu.running = false;
}


#endif


