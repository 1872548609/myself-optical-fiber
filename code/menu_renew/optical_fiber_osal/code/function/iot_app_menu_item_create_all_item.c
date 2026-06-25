/* ===================== IOT MENU TABLE REFACTOR RAMFIX BEGIN =====================
 * 说明：
 * 1. 只重构菜单树创建方式，不修改原有按键/业务回调函数。
 * 2. 外部仍然使用原来的全局菜单指针，例如 iot_app_menu_item_setting_att。
 * 3. RAMFIX：菜单节点和 children 表改回 osal_mem_alloc 动态分配，避免静态数组占用 .data/.bss，
 *    解决 Keil 链接报错 L6406E: No space in execution regions with .ANY selector。
 * 4. 后续新增菜单项时，优先改 g_iot_app_menu_item_desc[] 和子菜单绑定表。
 */
 
#include "iot_app_menu_item_create_all_item.h"

#define IOT_APP_MENU_ARRAY_SIZE(array) ((int)(sizeof(array) / sizeof((array)[0])))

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


//== 菜单创建
static void iot_app_menu_item_clear_exports(void)      //== 所有菜单项的动态内存清除
{
    iot_app_menu_item_root = NULL;
    iot_app_menu_item_setting_basic = NULL;
    iot_app_menu_item_setting_power = NULL;
    iot_app_menu_item_mode_fine = NULL;
    iot_app_menu_item_mode_high_speed = NULL;
    iot_app_menu_item_mode_mega = NULL;
    iot_app_menu_item_mode_super = NULL;
    iot_app_menu_item_setting_att = NULL;
    iot_app_menu_item_setting_sta = NULL;
    iot_app_menu_item_setting_three = NULL;
    iot_app_menu_item_setting_end = NULL;
    iot_app_menu_item_stg_fun = NULL;
    iot_app_menu_item_stg_fun_dtec = NULL;
    iot_app_menu_item_stg_disp = NULL;
    iot_app_menu_item_stg_disp_rev = NULL;
    iot_app_menu_item_stg_disp_acct = NULL;
    iot_app_menu_item_stg_sys = NULL;
    iot_app_menu_item_setting_end_end = NULL;
}

static iot_app_menu_item_t *iot_app_menu_item_alloc_node(const iot_app_menu_item_desc_t *desc)  //== 动态申请菜单项
{
    iot_app_menu_item_t *item;

    if (desc == NULL)
    {
        return NULL;
    }

    item = (iot_app_menu_item_t *)osal_mem_alloc(sizeof(iot_app_menu_item_t));
    if (item == NULL)
    {
        return NULL;
    }

    memset((uint8 *)item, 0, sizeof(iot_app_menu_item_t));

    item->text = desc->text;
    item->enabled = desc->enabled;
    item->level = desc->level;
    item->mode = desc->mode;
    item->cb_enter = desc->cb_enter;
    item->cb_exit = desc->cb_exit;
    item->cb_click_keys_1 = desc->cb_click_keys_1;
    item->cb_click_keys_2 = desc->cb_click_keys_2;
    item->cb_hold_keys = desc->cb_hold_keys;
    item->cb_release_keys = desc->cb_release_keys;
    item->parent = NULL;
    item->children = NULL;
    item->child_menu = NULL;
    item->children_count = 0;

    if (desc->export_pp != NULL)
    {
        *(desc->export_pp) = item;
    }

    return item;
}

//======================================================================
// 函数名称：iot_app_menu_item_bind_parent
// 函数功能：给指定菜单节点绑定父菜单指针
//
// 参数说明：
// node_map ：菜单节点映射表
//            下标是菜单ID，内容是对应菜单节点指针。
//            例如：node_map[IOT_APP_MENU_NODE_SETTING_ATT]
//                  就是 ATT 菜单节点指针。
//
// desc     ：当前菜单节点的描述信息
//            里面包含当前节点 id 和 parent_id。
//
// 执行逻辑：
// 1. 根据 desc->id 从 node_map 中找到当前菜单节点；
// 2. 根据 desc->parent_id 从 node_map 中找到父菜单节点；
// 3. 把父菜单节点指针写入 item->parent。
//======================================================================
static void iot_app_menu_item_bind_parent(iot_app_menu_item_t **node_map,
                                          const iot_app_menu_item_desc_t *desc)
{
    iot_app_menu_item_t *item;

    /*
     * 参数合法性检查。
     *
     * node_map == NULL：
     *      菜单节点映射表不存在，无法查找节点。
     *
     * desc == NULL：
     *      当前节点描述为空，无法知道当前节点ID和父节点ID。
     *
     * desc->id >= IOT_APP_MENU_NODE_MAX：
     *      当前菜单ID越界，不能作为 node_map 下标使用。
     */
    if ((node_map == NULL) || (desc == NULL) || (desc->id >= IOT_APP_MENU_NODE_MAX))
    {
        return;
    }

    /*
     * 根据当前菜单ID，找到当前菜单节点。
     *
     * 例如：
     * desc->id = IOT_APP_MENU_NODE_SETTING_ATT
     * item = node_map[IOT_APP_MENU_NODE_SETTING_ATT]
     */
    item = node_map[desc->id];

    /*
     * 如果当前菜单节点还没有创建成功，不能继续绑定父节点。
     *
     * 正常情况下，前面 iot_app_menu_item_alloc_node() 创建成功后，
     * node_map[desc->id] 不应该为 NULL。
     */
    if (item == NULL)
    {
        return;
    }

    /*
     * 如果 parent_id 是合法菜单ID，说明当前节点有父菜单。
     *
     * 例如：
     * ATT 的 parent_id 是 IOT_APP_MENU_NODE_SETTING_BASIC，
     * 那么：
     * item->parent = node_map[IOT_APP_MENU_NODE_SETTING_BASIC];
     */
    if (desc->parent_id < IOT_APP_MENU_NODE_MAX)
    {
        item->parent = node_map[desc->parent_id];
    }
    else
    {
        /*
         * 如果 parent_id 不合法，说明当前节点没有父菜单。
         *
         * 根节点 ROOT 一般就是这种情况。
         * 它的 parent_id 通常设置成 IOT_APP_MENU_NODE_MAX，
         * 用来表示“没有父节点”。
         */
        item->parent = NULL;
    }
}
//======================================================================
// 函数名称：iot_app_menu_item_bind_children
// 函数功能：给指定父菜单绑定子菜单数组
//
// 参数说明：
// node_map       ：菜单节点映射表
//                  下标是菜单ID，内容是对应菜单节点指针。
//
// parent_id      ：父菜单ID
//                  例如 IOT_APP_MENU_NODE_SETTING_BASIC。
//
// children_ids   ：子菜单ID数组
//                  例如 basic_children[] =
//                  {
//                      IOT_APP_MENU_NODE_SETTING_POWER,
//                      IOT_APP_MENU_NODE_SETTING_ATT,
//                      IOT_APP_MENU_NODE_SETTING_STA,
//                  };
//
// children_count ：children_ids 数组里的元素数量。
//
// 执行逻辑：
// 1. 通过 parent_id 找到父菜单节点；
// 2. 动态申请一个 children_buf 数组；
// 3. 遍历 children_ids，把有效子菜单节点指针放入 children_buf；
// 4. 把 children_buf 和有效子菜单数量绑定到 parent->children。
//======================================================================
static void iot_app_menu_item_bind_children(iot_app_menu_item_t **node_map,
                                            iot_app_menu_node_id_t parent_id,
                                            const iot_app_menu_node_id_t *children_ids,
                                            int children_count)
{
    int i;
    int valid_count;
    iot_app_menu_item_t *parent;
    iot_app_menu_item_t **children_buf;

    /*
     * 参数合法性检查。
     *
     * node_map == NULL：
     *      菜单节点映射表不存在。
     *
     * parent_id >= IOT_APP_MENU_NODE_MAX：
     *      父菜单ID越界，不能作为 node_map 下标。
     *
     * children_ids == NULL：
     *      没有传入子菜单ID数组。
     *
     * children_count <= 0：
     *      子菜单数量无效，没有必要继续绑定。
     */
    if ((node_map == NULL) ||
        (parent_id >= IOT_APP_MENU_NODE_MAX) ||
        (children_ids == NULL) ||
        (children_count <= 0))
    {
        return;
    }

    /*
     * 根据父菜单ID找到父菜单节点。
     *
     * 例如：
     * parent_id = IOT_APP_MENU_NODE_SETTING_BASIC
     * parent = node_map[IOT_APP_MENU_NODE_SETTING_BASIC]
     */
    parent = node_map[parent_id];

    /*
     * 如果父菜单节点没有创建成功，则不能给它绑定子菜单。
     */
    if (parent == NULL)
    {
        return;
    }

    /*
     * 动态申请子菜单指针数组。
     *
     * 注意：
     * 这里申请的不是子菜单节点本身，
     * 而是“子菜单节点指针数组”。
     *
     * 例如 basic set 有 5 个子菜单，那么申请：
     * sizeof(iot_app_menu_item_t *) * 5
     *
     * children_buf[0] 指向 power 菜单节点
     * children_buf[1] 指向 ATT 菜单节点
     * children_buf[2] 指向 STA 菜单节点
     * ...
     *
     * 这样做的好处：
     * 1. 不使用静态数组，减少 .bss RAM 占用；
     * 2. 每个父菜单按实际子菜单数量申请空间；
     * 3. 后续菜单切换时可以通过 parent->children[index] 找到子菜单。
     */
    children_buf = (iot_app_menu_item_t **)osal_mem_alloc(sizeof(iot_app_menu_item_t *) * children_count);

    /*
     * 如果内存申请失败，则父菜单没有可用子菜单。
     *
     * 这里把 children 和 children_count 清零，
     * 防止后续菜单逻辑访问野指针。
     */
    if (children_buf == NULL)
    {
        parent->children = NULL;
        parent->children_count = 0;
        return;
    }

    /*
     * 清空刚申请的子菜单指针数组。
     *
     * 防止数组里残留随机值。
     */
    memset((uint8 *)children_buf, 0, sizeof(iot_app_menu_item_t *) * children_count);

    /*
     * valid_count 用来统计真正有效的子菜单数量。
     *
     * 因为 children_ids 里可能存在：
     * 1. ID 越界；
     * 2. 对应菜单节点没有创建成功；
     *
     * 所以不能直接使用 children_count 作为最终数量。
     */
    valid_count = 0;

    /*
     * 遍历所有子菜单ID，把有效的子菜单节点指针放入 children_buf。
     */
    for (i = 0; i < children_count; i++)
    {
        /*
         * 子菜单ID越界，跳过。
         *
         * 防止访问 node_map 越界。
         */
        if (children_ids[i] >= IOT_APP_MENU_NODE_MAX)
        {
            continue;
        }

        /*
         * 子菜单节点没有创建成功，跳过。
         *
         * 例如：
         * node_map[children_ids[i]] == NULL
         * 说明这个子菜单ID虽然合法，但是节点没有分配成功。
         */
        if (node_map[children_ids[i]] == NULL)
        {
            continue;
        }

        /*
         * 当前子菜单有效，把它加入父菜单的 children 数组。
         *
         * 注意这里使用 valid_count 作为下标，
         * 而不是直接使用 i。
         *
         * 这样即使中间有无效节点，也不会在 children_buf 中留下空洞。
         */
        children_buf[valid_count] = node_map[children_ids[i]];
        valid_count++;
    }

    /*
     * 把整理好的子菜单数组绑定到父菜单节点。
     *
     * 后续菜单切换、进入子菜单时，会使用：
     * parent->children
     * parent->children_count
     */
    parent->children = children_buf;

    /*
     * 记录有效子菜单数量。
     *
     * 注意：
     * 这里使用 valid_count，而不是 children_count。
     * 因为 children_count 是传入的原始数量，
     * valid_count 才是真正绑定成功的子菜单数量。
     */
    parent->children_count = valid_count;
}

// 统一创建菜单树，返回树根 ，注册回调
//======================================================================
// 函数名称：iot_app_menu_create_all_item
// 函数功能：统一创建整个菜单树，并完成菜单节点、父节点、子节点和回调函数绑定
//
// 设计说明：
// 1. 以前每个菜单项都要手动 osal_mem_alloc、memset、绑定回调、绑定父子关系，代码很长且容易漏。
// 2. 现在改成“表驱动”方式：
//      - g_iot_app_menu_item_desc[] 负责描述每个菜单节点的属性；
//      - xxx_children[] 负责描述每个父菜单下面有哪些子菜单；
//      - node_map[] 负责把“菜单ID”映射成真正创建出来的菜单节点指针。
// 3. 菜单节点仍然通过 osal_mem_alloc 动态申请，避免静态数组占用过多 .bss RAM。
//======================================================================
void iot_app_menu_create_all_item(void)
{
    int i;

    /*
     * node_map 是“菜单ID -> 菜单节点指针”的临时映射表。
     *
     * 例如：
     * node_map[IOT_APP_MENU_NODE_SETTING_BASIC] = iot_app_menu_item_setting_basic;
     * node_map[IOT_APP_MENU_NODE_SETTING_ATT]   = iot_app_menu_item_setting_att;
     *
     * 注意：
     * 1. node_map 是函数内部局部变量，存放在栈上。
     * 2. node_map 只在创建菜单树过程中临时使用。
     * 3. 真正的菜单节点内存由 osal_mem_alloc 申请，不在 node_map 里面。
     */
    iot_app_menu_item_t *node_map[IOT_APP_MENU_NODE_MAX];

    /*
     * 菜单节点描述表。
     *
     * 这张表只描述“有哪些菜单项”和“每个菜单项的基本属性”。
     * 不在这里直接创建菜单，也不在这里直接建立父子指针。
     *
     * 字段含义：
     * id         ：当前菜单节点ID，用来唯一标识菜单项。
     * parent_id  ：父菜单节点ID，用来后面绑定 parent 指针。
     * export_pp  ：外部全局菜单指针的地址，用来兼容原来的代码。
     * text       ：菜单显示文本。
     * enabled    ：是否启用该菜单项。
     * level      ：菜单层级，用于区分一级、二级、三级、四级菜单。
     * mode       ：模式参数，主要给 Fine/HSP/Mega/Super 这类模式菜单使用。
     * enter      ：进入该菜单时执行的回调。
     * exit       ：退出该菜单时执行的回调。
     * key1       ：按键1短按回调，通常用于切换/返回/上一个。
     * key2       ：按键2短按回调，通常用于确认/进入/修改。
     * hold       ：长按回调。
     * release    ：松开回调，常用于长按调参结束后保存参数。
     *
     * static const 的好处：
     * 1. const 数据通常放在 Flash/RO 区，不会像普通静态数组一样大量占用 RAM。
     * 2. 菜单结构清晰，后续新增菜单项只需要在这里增加一项。
     */
    static const iot_app_menu_item_desc_t g_iot_app_menu_item_desc[] =
    {
        /*
         * 根菜单节点。
         *
         * parent_id 使用 IOT_APP_MENU_NODE_MAX 表示没有父菜单。
         * 根菜单本身通常不显示给用户，它是整个菜单树的入口。
         * hold 回调绑定 iot_app_menu_item_root_cb_hold_key，
         * 表示在正常界面长按按键时进入菜单系统。
         */
        { IOT_APP_MENU_NODE_ROOT,
          IOT_APP_MENU_NODE_MAX,
          &iot_app_menu_item_root,
          IOT_APP_MENU_ITEM_TEXT_STRING_ROOT,
          true,
          0,
          0,
          IOT_APP_MENU_TYPE_FOLDER,
          IOT_APP_MENU_PARAM_NONE,
          NULL,
          NULL,
          NULL,
          NULL,
          iot_app_menu_item_root_cb_hold_key,
          NULL },

        /*
         * 一级菜单：basic set
         *
         * 父节点是 ROOT。
         * key1 绑定 level_1 回调，表示一级菜单下按键1的统一处理方式。
         */
        { IOT_APP_MENU_NODE_SETTING_BASIC,
          IOT_APP_MENU_NODE_ROOT,
          &iot_app_menu_item_setting_basic,
          IOT_APP_MENU_ITEM_TEXT_STRING_SETTING_BASE,
          true,
          1,
          0,
          IOT_APP_MENU_TYPE_FOLDER,
          IOT_APP_MENU_PARAM_NONE,
          NULL,
          NULL,
          iot_app_menu_item_level_1_cb_click_key,
          NULL,
          NULL,
          NULL },

        /*
         * 二级菜单：power set
         *
         * 父节点是 basic set。
         * 下面会挂 Fine / HSP / Mega / Super 四个子菜单。
         */
        { IOT_APP_MENU_NODE_SETTING_POWER,
          IOT_APP_MENU_NODE_SETTING_BASIC,
          &iot_app_menu_item_setting_power,
          IOT_APP_MENU_ITEM_TEXT_STRING_SETTING_POWER,
          true,
          2,
          0,
          IOT_APP_MENU_TYPE_FOLDER,
          IOT_APP_MENU_PARAM_NONE,
          NULL,
          NULL,
          iot_app_menu_item_level_2_cb_click_key,
          NULL,
          NULL,
          NULL },

        /*
         * 三级菜单：Fine 模式
         *
         * 父节点是 power set。
         * mode 字段绑定 IOT_APP_OPTICAL_MODE_FINE。
         *
         * enter/exit 使用普通模式菜单回调：
         * - 进入时显示当前菜单或者准备模式选择状态；
         * - 退出时恢复或者确认相关显示状态。
         *
         * key1 使用 level_3 菜单统一切换逻辑。
         * key2 使用 power 子菜单专用确认逻辑，用来真正设置光纤工作模式。
         */
        { IOT_APP_MENU_NODE_MODE_FINE,
          IOT_APP_MENU_NODE_SETTING_POWER,
          &iot_app_menu_item_mode_fine,
          IOT_APP_MENU_ITEM_TEXT_STRING_MODE_FINE,
          true,
          3,
          IOT_APP_OPTICAL_MODE_FINE,
          IOT_APP_OPTICAL_MODE_FINE,
          IOT_APP_MENU_TYPE_OPTION,
          iot_app_menu_item_normal_cb_enter,
          iot_app_menu_item_normal_cb_exit,
          iot_app_menu_item_level_3_cb_click_key,
          iot_app_menu_item_setting_power_child_cb_click_key,
          NULL,
          NULL },

        // 三级菜单：High Speed 模式，逻辑和 Fine 一样，只是 mode 不同。
        { IOT_APP_MENU_NODE_MODE_HIGH_SPEED,
          IOT_APP_MENU_NODE_SETTING_POWER,
          &iot_app_menu_item_mode_high_speed,
          IOT_APP_MENU_ITEM_TEXT_STRING_MODE_HIGH_SPEED,
          true,
          3,
          IOT_APP_OPTICAL_MODE_HIGH_SPEED,
          IOT_APP_MENU_TYPE_OPTION,
          IOT_APP_MENU_PARAM_NONE,
          iot_app_menu_item_normal_cb_enter,
          iot_app_menu_item_normal_cb_exit,
          iot_app_menu_item_level_3_cb_click_key,
          iot_app_menu_item_setting_power_child_cb_click_key,
          NULL,
          NULL },

        // 三级菜单：Mega 模式，逻辑和 Fine 一样，只是 mode 不同。
        { IOT_APP_MENU_NODE_MODE_MEGA,
          IOT_APP_MENU_NODE_SETTING_POWER,
          &iot_app_menu_item_mode_mega,
          IOT_APP_MENU_ITEM_TEXT_STRING_MODE_MEGA,
          true,
          3,
          IOT_APP_OPTICAL_MODE_MEGA,
           IOT_APP_MENU_TYPE_OPTION,
          IOT_APP_MENU_PARAM_NONE,
          iot_app_menu_item_normal_cb_enter,
          iot_app_menu_item_normal_cb_exit,
          iot_app_menu_item_level_3_cb_click_key,
          iot_app_menu_item_setting_power_child_cb_click_key,
          NULL,
          NULL },

        // 三级菜单：Super 模式，逻辑和 Fine 一样，只是 mode 不同。
        { IOT_APP_MENU_NODE_MODE_SUPER,
          IOT_APP_MENU_NODE_SETTING_POWER,
          &iot_app_menu_item_mode_super,
          IOT_APP_MENU_ITEM_TEXT_STRING_MODE_SUPER,
          true,
          3,
          IOT_APP_OPTICAL_MODE_SUPER,
           IOT_APP_MENU_TYPE_OPTION,
          IOT_APP_MENU_PARAM_NONE,
          iot_app_menu_item_normal_cb_enter,
          iot_app_menu_item_normal_cb_exit,
          iot_app_menu_item_level_3_cb_click_key,
          iot_app_menu_item_setting_power_child_cb_click_key,
          NULL,
          NULL },

        /*
         * 二级菜单：ATT 设置
         *
         * ATT 属于数值设置类菜单。
         * enter   ：进入 ATT 设置界面时调用。
         * exit    ：退出 ATT 设置界面时调用。
         * key1    ：二级菜单通用切换逻辑。
         * key2    ：ATT 单次按键调整逻辑。
         * hold    ：ATT 长按连续调整逻辑。
         * release ：ATT 松开按键后的处理，一般用于保存或停止连续调整。
         */
        { IOT_APP_MENU_NODE_SETTING_ATT,
          IOT_APP_MENU_NODE_SETTING_BASIC,
          &iot_app_menu_item_setting_att,
          IOT_APP_MENU_ITEM_TEXT_STRING_SET_ATT,
          true,
          2,
          0,
          IOT_APP_MENU_TYPE_VALUE,
          IOT_APP_MENU_PARAM_ATT,
          iot_app_menu_item_set_att_cb_enter,
          iot_app_menu_item_set_att_cb_exit,
          iot_app_menu_item_level_2_cb_click_key,
          iot_app_menu_item_set_att_cb_click_key,
          iot_app_menu_item_set_att_cb_hold_key,
          iot_app_menu_item_set_att_cb_release_key },

        /*
         * 二级菜单：STA 设置
         *
         * STA 和 ATT 一样，也是数值设置类菜单。
         * 保留独立回调，避免这次重构改变原有业务行为。
         */
        { IOT_APP_MENU_NODE_SETTING_STA,
          IOT_APP_MENU_NODE_SETTING_BASIC,
          &iot_app_menu_item_setting_sta,
          IOT_APP_MENU_ITEM_TEXT_STRING_SET_STA,
          true,
          2,
          0,
          IOT_APP_MENU_TYPE_VALUE,
          IOT_APP_MENU_PARAM_ATT,
          iot_app_menu_item_set_sta_cb_enter,
          iot_app_menu_item_set_sta_cb_exit,
          iot_app_menu_item_level_2_cb_click_key,
          iot_app_menu_item_set_sta_cb_click_key,
          iot_app_menu_item_set_sta_cb_hold_key,
          iot_app_menu_item_set_sta_cb_release_key },

        /*
         * 二级菜单：three set
         *
         * 这是一个目录型菜单，下面继续挂 End、Fun、Disp、Sys 等三级菜单。
         */
        { IOT_APP_MENU_NODE_SETTING_THREE,
          IOT_APP_MENU_NODE_SETTING_BASIC,
          &iot_app_menu_item_setting_three,
          IOT_APP_MENU_ITEM_TEXT_STRING_SETTING_THREE,
          true,
          2,
          0,
          IOT_APP_MENU_TYPE_FOLDER,
          IOT_APP_MENU_PARAM_NONE,
          NULL,
          NULL,
          iot_app_menu_item_level_2_cb_click_key,
          NULL,
          NULL,
          NULL },

        /*
         * 三级菜单：End
         *
         * 父节点是 three set。
         * 用于退出或者结束某一级菜单。
         */
        { IOT_APP_MENU_NODE_SETTING_END,
          IOT_APP_MENU_NODE_SETTING_THREE,
          &iot_app_menu_item_setting_end,
          IOT_APP_MENU_ITEM_TEXT_STRING_END,
          true,
          3,
          0,
          IOT_APP_MENU_TYPE_ACTION,
          IOT_APP_MENU_PARAM_NONE,
          iot_app_menu_item_end_cb_enter,
          iot_app_menu_item_end_cb_exit,
          iot_app_menu_item_level_3_cb_click_key,
          NULL,
          NULL,
          NULL },

        /*
         * 三级菜单：STG-Fun
         *
         * 功能设置目录。
         * 下面挂 STG-Fun-DTEC。
         */
        { IOT_APP_MENU_NODE_STG_FUN,
          IOT_APP_MENU_NODE_SETTING_THREE,
          &iot_app_menu_item_stg_fun,
          IOT_APP_MENU_ITEM_TEXT_STRING_FUN,
          true,
          3,
          0,
          IOT_APP_MENU_TYPE_FOLDER,
          IOT_APP_MENU_PARAM_NONE,
          iot_app_menu_item_stg_fun_cb_enter,
          iot_app_menu_item_stg_fun_cb_exit,
          iot_app_menu_item_level_3_cb_click_key,
          NULL,
          NULL,
          NULL },

        /*
         * 四级菜单：STG-Fun-DTEC
         *
         * 父节点是 STG-Fun。
         */
        { IOT_APP_MENU_NODE_STG_FUN_DTEC,
          IOT_APP_MENU_NODE_STG_FUN,
          &iot_app_menu_item_stg_fun_dtec,
          IOT_APP_MENU_ITEM_TEXT_STRING_FUN_DTEC,
          true,
          4,
          0,
          IOT_APP_MENU_TYPE_ACTION,
          IOT_APP_MENU_PARAM_NONE,
          iot_app_menu_item_stg_fun_dtec_cb_enter,
          iot_app_menu_item_stg_fun_dtec_cb_exit,
          iot_app_menu_item_level_4_cb_click_key,
          NULL,
          NULL,
          NULL },

        /*
         * 三级菜单：STG-DISP
         *
         * 显示设置目录。
         * 下面挂 REV 和 ACCt。
         */
        { IOT_APP_MENU_NODE_STG_DISP,
          IOT_APP_MENU_NODE_SETTING_THREE,
          &iot_app_menu_item_stg_disp,
          IOT_APP_MENU_ITEM_TEXT_STRING_DISP,
          true,
          3,
          0,
          IOT_APP_MENU_TYPE_FOLDER,
          IOT_APP_MENU_PARAM_NONE,
          iot_app_menu_item_stg_disp_cb_enter,
          iot_app_menu_item_stg_disp_cb_exit,
          iot_app_menu_item_level_3_cb_click_key,
          NULL,
          NULL,
          NULL },

        /*
         * 四级菜单：STG-DISP-REV
         *
         * 显示翻转/反显相关设置。
         */
        { IOT_APP_MENU_NODE_STG_DISP_REV,
          IOT_APP_MENU_NODE_STG_DISP,
          &iot_app_menu_item_stg_disp_rev,
          IOT_APP_MENU_ITEM_TEXT_STRING_DISP_REV,
          true,
          4,
          0,
          IOT_APP_MENU_TYPE_ACTION,
          IOT_APP_MENU_PARAM_NONE,
          iot_app_menu_item_stg_disp_rev_cb_enter,
          iot_app_menu_item_stg_disp_rev_cb_exit,
          iot_app_menu_item_level_4_cb_click_key,
          NULL,
          NULL,
          NULL },

        /*
         * 四级菜单：STG-DISP-ACCt
         *
         * 显示累计/计数相关设置。
         */
        { IOT_APP_MENU_NODE_STG_DISP_ACCT,
          IOT_APP_MENU_NODE_STG_DISP,
          &iot_app_menu_item_stg_disp_acct,
          IOT_APP_MENU_ITEM_TEXT_STRING_DISP_ACCT,
          true,
          4,
          0,
          IOT_APP_MENU_TYPE_ACTION,
          IOT_APP_MENU_PARAM_NONE,
          iot_app_menu_item_stg_disp_acct_cb_enter,
          iot_app_menu_item_stg_disp_acct_cb_exit,
          iot_app_menu_item_level_4_cb_click_key,
          NULL,
          NULL,
          NULL },

        /*
         * 三级菜单：STG-SYS
         *
         * 系统设置目录。
         */
        { IOT_APP_MENU_NODE_STG_SYS,
          IOT_APP_MENU_NODE_SETTING_THREE,
          &iot_app_menu_item_stg_sys,
          IOT_APP_MENU_ITEM_TEXT_STRING_SYS,
          true,
          3,
          0,
          IOT_APP_MENU_TYPE_ACTION,
          IOT_APP_MENU_PARAM_NONE,
          iot_app_menu_item_stg_sys_cb_enter,
          iot_app_menu_item_stg_sys_cb_exit,
          iot_app_menu_item_level_3_cb_click_key,
          NULL,
          NULL,
          NULL },

        /*
         * 二级菜单：End End
         *
         * basic set 下的结束/退出项。
         */
        { IOT_APP_MENU_NODE_SETTING_END_END,
          IOT_APP_MENU_NODE_SETTING_BASIC,
          &iot_app_menu_item_setting_end_end,
          IOT_APP_MENU_ITEM_TEXT_STRING_END_END,
          true,
          2,
          0,
          IOT_APP_MENU_TYPE_ACTION,
          IOT_APP_MENU_PARAM_NONE,
          iot_app_menu_item_end_end_cb_enter,
          iot_app_menu_item_end_end_cb_exit,
          iot_app_menu_item_level_2_cb_click_key,
          NULL,
          NULL,
          NULL },
    };

    /*
     * root 的子菜单列表。
     *
     * root
     *  └── basic set
     */
    static const iot_app_menu_node_id_t root_children[] =
    {
        IOT_APP_MENU_NODE_SETTING_BASIC,
    };

    /*
     * basic set 的子菜单列表。
     *
     * basic set
     *  ├── power set
     *  ├── ATT set
     *  ├── STA set
     *  ├── three set
     *  └── End End
     */
    static const iot_app_menu_node_id_t basic_children[] =
    {
        IOT_APP_MENU_NODE_SETTING_POWER,
        IOT_APP_MENU_NODE_SETTING_ATT,
        IOT_APP_MENU_NODE_SETTING_STA,
        IOT_APP_MENU_NODE_SETTING_THREE,
        IOT_APP_MENU_NODE_SETTING_END_END,
    };

    /*
     * power set 的子菜单列表。
     *
     * power set
     *  ├── Fine
     *  ├── High Speed
     *  ├── Mega
     *  └── Super
     */
    static const iot_app_menu_node_id_t power_children[] =
    {
        IOT_APP_MENU_NODE_MODE_FINE,
        IOT_APP_MENU_NODE_MODE_HIGH_SPEED,
        IOT_APP_MENU_NODE_MODE_MEGA,
        IOT_APP_MENU_NODE_MODE_SUPER,
    };

    /*
     * three set 的子菜单列表。
     *
     * three set
     *  ├── End
     *  ├── Fun
     *  ├── DISP
     *  └── SYS
     */
    static const iot_app_menu_node_id_t three_children[] =
    {
        IOT_APP_MENU_NODE_SETTING_END,
        IOT_APP_MENU_NODE_STG_FUN,
        IOT_APP_MENU_NODE_STG_DISP,
        IOT_APP_MENU_NODE_STG_SYS,
    };

    /*
     * Fun 的子菜单列表。
     *
     * Fun
     *  └── DTEC
     */
    static const iot_app_menu_node_id_t fun_children[] =
    {
        IOT_APP_MENU_NODE_STG_FUN_DTEC,
    };

    /*
     * DISP 的子菜单列表。
     *
     * DISP
     *  ├── REV
     *  └── ACCt
     */
    static const iot_app_menu_node_id_t disp_children[] =
    {
        IOT_APP_MENU_NODE_STG_DISP_REV,
        IOT_APP_MENU_NODE_STG_DISP_ACCT,
    };

    /*
     * 防止重复初始化。
     *
     * 如果 root 已经创建过，说明菜单树已经初始化完成。
     * 这里直接 return，避免重复申请内存，导致内存泄漏。
     */
    if (iot_app_menu_item_root != NULL)
    {
        return;
    }

    /*
     * 清空所有对外导出的菜单项指针。
     *
     * 例如：
     * iot_app_menu_item_root = NULL;
     * iot_app_menu_item_setting_basic = NULL;
     * iot_app_menu_item_setting_att = NULL;
     *
     * 这样可以保证后面重新创建时不会残留旧指针。
     */
    iot_app_menu_item_clear_exports();

    /*
     * 清空 node_map。
     *
     * node_map 是临时映射表，必须先清零，
     * 防止未创建的菜单ID位置残留随机指针。
     */
    memset((uint8 *)node_map, 0, sizeof(node_map));

    /*
     * 第一步：根据菜单描述表创建所有菜单节点。
     *
     * iot_app_menu_item_alloc_node() 内部应该完成：
     * 1. osal_mem_alloc 申请菜单节点内存；
     * 2. memset 清零；
     * 3. 填充 text、enabled、level、mode、回调函数等字段；
     * 4. 把创建好的节点写回 export_pp 指向的全局菜单指针；
     * 5. 返回创建好的菜单节点指针。
     *
     * 创建成功后，保存到 node_map[id] 中。
     */
    for (i = 0; i < IOT_APP_MENU_ARRAY_SIZE(g_iot_app_menu_item_desc); i++)
    {
        /*
         * 防止 id 越界。
         *
         * 只有合法的菜单ID才能作为 node_map 下标。
         */
        if (g_iot_app_menu_item_desc[i].id < IOT_APP_MENU_NODE_MAX)
        {
            node_map[g_iot_app_menu_item_desc[i].id] =
                iot_app_menu_item_alloc_node(&g_iot_app_menu_item_desc[i]);
        }
    }

    /*
     * 第二步：绑定每个菜单节点的父节点。
     *
     * 这一步会根据 desc.parent_id 找到父节点：
     * node->parent = node_map[parent_id];
     *
     * root 的 parent_id 是 IOT_APP_MENU_NODE_MAX，
     * 通常表示没有父节点。
     */
    for (i = 0; i < IOT_APP_MENU_ARRAY_SIZE(g_iot_app_menu_item_desc); i++)
    {
        iot_app_menu_item_bind_parent(node_map, &g_iot_app_menu_item_desc[i]);
    }

    /*
     * 第三步：绑定每个父菜单的 children 数组。
     *
     * 绑定后，菜单核心逻辑才能知道：
     * 1. 当前菜单有哪些子菜单；
     * 2. 子菜单数量是多少；
     * 3. 按确认键时应该进入哪个子菜单；
     * 4. 按切换键时应该在同级菜单中如何循环。
     */

    // 绑定 root -> basic set
    iot_app_menu_item_bind_children(node_map,
                                    IOT_APP_MENU_NODE_ROOT,
                                    root_children,
                                    IOT_APP_MENU_ARRAY_SIZE(root_children));

    // 绑定 basic set -> power / ATT / STA / three / End End
    iot_app_menu_item_bind_children(node_map,
                                    IOT_APP_MENU_NODE_SETTING_BASIC,
                                    basic_children,
                                    IOT_APP_MENU_ARRAY_SIZE(basic_children));

    // 绑定 power set -> Fine / HSP / Mega / Super
    iot_app_menu_item_bind_children(node_map,
                                    IOT_APP_MENU_NODE_SETTING_POWER,
                                    power_children,
                                    IOT_APP_MENU_ARRAY_SIZE(power_children));

    // 绑定 three set -> End / Fun / DISP / SYS
    iot_app_menu_item_bind_children(node_map,
                                    IOT_APP_MENU_NODE_SETTING_THREE,
                                    three_children,
                                    IOT_APP_MENU_ARRAY_SIZE(three_children));

    // 绑定 Fun -> DTEC
    iot_app_menu_item_bind_children(node_map,
                                    IOT_APP_MENU_NODE_STG_FUN,
                                    fun_children,
                                    IOT_APP_MENU_ARRAY_SIZE(fun_children));

    // 绑定 DISP -> REV / ACCt
    iot_app_menu_item_bind_children(node_map,
                                    IOT_APP_MENU_NODE_STG_DISP,
                                    disp_children,
                                    IOT_APP_MENU_ARRAY_SIZE(disp_children));
}

/* ====================== IOT MENU TABLE REFACTOR RAMFIX END ====================== */
