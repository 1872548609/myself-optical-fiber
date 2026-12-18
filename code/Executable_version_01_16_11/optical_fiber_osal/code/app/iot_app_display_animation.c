/* 开机、饱和消除及STA动画。事件周期由display事件模块管理。 */
#include "main.h"
#include "iot_app_display_internal.h"
#include "iot_app_display_event.h"
#include "iot_app_display_animation.h"

const char iot_app_display_boot_animation_string[] = "        88888888";       // 开机文字
const char iot_app_display_version_number_string[] = "8888T052";               // 版本号
/* ===== STA动画参数与状态 ===== */
#define IOT_APP_DISPLAY_STA_ANIMATION_FRAME_COUNT 17U
#define IOT_APP_DISPLAY_STA_ANIMATION_FLASH_COUNT  6U
#define IOT_APP_DISPLAY_STA_FAILED_SHOW_TICK        4U

static uint8_t iot_app_display_sta_animation_count = 0U;                       // STA当前移动帧索引
static uint8_t iot_app_display_sta_animation_flash_count = 0U;                 // STA末帧闪烁周期计数
static uint8_t iot_app_display_sta_animation_flash_state = 0U;                 // STA末帧显示/熄灭状态
static char    iot_app_display_sta_animation_last_frame[8];                    // STA末帧缓存（8字符）
static uint8_t iot_app_display_sta_failed_show_tick = 0U;                      // STA失败提示剩余周期
/* ===== 饱和消除与STA动画帧 ===== */
char iot_app_display_peak_reduction_string[] = "        ,,,,,,,,||||||||";     // 动画帧
static const char iot_app_display_sta_animation_string[] =
    "       ,,,,,,,,|||||||||";

/* ===== STA动画控制 ===== */
static void iot_app_display_sta_animation_reset(void)
{
    iot_app_display_sta_animation_count = 0U;
    iot_app_display_sta_animation_flash_count = 0U;
    iot_app_display_sta_animation_flash_state = 0U;
    memset(iot_app_display_sta_animation_last_frame,
           ' ',
           sizeof(iot_app_display_sta_animation_last_frame));
}

static void iot_app_display_sta_restore_home(void)
{
    IOT_APP_DISPLAY_EVENT_FUNCTION_STOP();

    /* 恢复主页前彻底退出区域闪烁模式，避免主页数据写入后仍被熄灭。 */
    IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_STOP();
    hal_nixietube_mode_set(HAL_NIXIETUBE_DISPLAY_FLASH_TYPE_NONE);
    hal_nixietube_set_left_area_flash_enable(true);
    hal_nixietube_set_right_area_flash_enable(true);

    iot_app_display_event_function_state =
        IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_NORMAL;
    iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_NORMAL;

    iot_app_data_display_lux_value_flag = 1U;
    iot_app_data_display_threshold_value_flag = 1U;

    /* 立即恢复主页，避免等待两个独立刷新事件。 */
    hal_nixietube_digit_left(
        iot_app_data_optical_lux_threshold_value);
    hal_nixietube_digit_right(
        iot_app_data_optical_current_lux);
}

/* STA开始：关闭主页刷新并启动与饱和消除相同的动画。 */
void iot_app_display_sta_running_show(void)
{
    iot_app_display_sta_animation_reset();

    /*
     * 防止菜单残留的左右区域闪烁继续控制数码管，
     * 否则动画缓冲区已经写入，但扫描层仍可能把区域熄灭。
     */
    IOT_APP_DISPLAY_EVENT_NIXIETUBE_FLASH_STOP();
    hal_nixietube_mode_set(HAL_NIXIETUBE_DISPLAY_FLASH_TYPE_NONE);
    hal_nixietube_set_left_area_flash_enable(true);
    hal_nixietube_set_right_area_flash_enable(true);

    iot_app_data_display_lux_value_flag = 0U;
    iot_app_data_display_threshold_value_flag = 0U;
    iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_STA_RUNNING;

    iot_app_display_event_function_state =
        IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_STA_RUNNING;

    /*
     * 立即显示第一个可见帧，不再先清成8个空格。
     * animation_count保持0，第一次500ms事件会重复第0帧，
     * 因此原来的17帧+6次闪烁超时时长不变。
     */
    memcpy(iot_app_display_sta_animation_last_frame,
           &iot_app_display_sta_animation_string[0],
           sizeof(iot_app_display_sta_animation_last_frame));
    hal_nixietube_string(iot_app_display_sta_animation_last_frame);

    IOT_APP_DISPLAY_EVENT_FUNCTION_PERIOD_START();
}

/* STA正常完成、取消、切换模式或关闭总开关时关闭动画。 */
void iot_app_display_sta_running_finish(void)
{
    if ((iot_app_display_event_function_state !=
         IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_STA_RUNNING) &&
        (iot_app_data_system_state !=
         IOT_APP_DATA_SYSTEM_STATE_STA_RUNNING))
    {
        return;
    }

    iot_app_display_sta_animation_reset();
    iot_app_display_sta_restore_home();
}

/* STA失败：包括参考光强非法、比例非法和动画超时。 */
void iot_app_display_sta_failed_show(void)
{
    /* 失败提示覆盖运行动画，因此先复位动画计数。 */
    iot_app_display_sta_animation_reset();

    iot_app_data_display_lux_value_flag = 0U;
    iot_app_data_display_threshold_value_flag = 0U;
    iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_STA_FAILED;

    iot_app_display_sta_failed_show_tick =
        IOT_APP_DISPLAY_STA_FAILED_SHOW_TICK;

    iot_app_display_event_function_state =
        IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_STA_FAILED;

    hal_nixietube_string("STA FAIL");
    IOT_APP_DISPLAY_EVENT_FUNCTION_PERIOD_START();
}

/* 开机动画：移动帧、版本号及主页恢复。 */
void display_animation_boot_tick(void)
{
    char str[8];
    static uint8_t count = 0;
    static uint8_t display = 0;
    if (count == 9)
    {
        memcpy (str, iot_app_display_version_number_string, sizeof(str));
        hal_nixietube_string(str);
        display++;

        if (display == 3)
        {
            count = 0;
            display = 0;
            IOT_APP_DISPLAY_EVENT_DISPLAY_BOOT_ANIMATION_STOP();
            iot_app_data_display_lux_value_flag = 1 ;
            iot_app_data_display_threshold_value_flag = 1;

            iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_NORMAL;

            iot_app_data_animation = 1;

            if (iot_app_data_stg_disp_acct_flag)
            {
                IOT_APP_DISPLAY_EVENT_ACCT_FUNCTION_PERIOD_START();
            }

            // 如果开启区域检测功能时
            if (iot_app_display_stg_fun_dtec_flag)
            {
                // 计数功能与区域检测同时开启时，避免同时抢占设定值区域
                if (!IOT_APP_DISPLAY_EVENT_ACCT_FUNCTION_IS_ACTIVE())
                {
                    hal_nixietube_digit_left(iot_app_display_area_detection_value);
                }
            }
        }
    }
    else
    {
        memcpy (str, &iot_app_display_boot_animation_string[count], sizeof(str));
        hal_nixietube_string(str);
        count++;
    }
}

/* 饱和消除：保留FUNCTION事件共用的闪烁状态和计数。 */
void display_animation_peak_tick(uint8_t *state, uint8_t *flash_count)
{
    iot_app_data_display_lux_value_flag = 0;           //  关闭主光强刷新

    iot_app_data_display_threshold_value_flag = 0;     //  关闭阈值刷新

    static char str[8];

    static uint8_t count = 0;                          //  记录当前播放到第几帧。

    if (iot_app_data_peak_reduction_flag)              //  如果启动了饱和消除，播放“饱和消除正在运行”的移动动画
    {
        if (count == 17)     //  完成帧动画
        {
            if (!(++(*flash_count) % 6))                  // 每6个事件周期结束末帧提示
            {
                count = 0;

                (*flash_count) = 0;

                IOT_APP_DISPLAY_EVENT_FUNCTION_STOP();

                iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_NORMAL;

                iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_NORMAL;

                iot_app_data_display_lux_value_flag = 1;

                iot_app_data_display_threshold_value_flag = 1;
            }
            else          //  未闪烁完成继续闪烁
            {
                (*state) = !(*state);
                if ((*state))
                {
                    hal_nixietube_string(str);
                }
                else
                {
                    hal_nixietube_string("        ");
                }
            }
        }
        else  //   饱和消除动画没结束时，一帧一帧刷新
        {
            memcpy (str, &iot_app_display_peak_reduction_string[count], sizeof(str));

            hal_nixietube_string(str);     //  直接刷新

            count++;                     //  下一帧
        }
    }
    else                                //  关闭饱和消除
    {
        if (!(++(*flash_count) % 6))         //  恢复动画初始状态，认为饱和消除已经结束，闪烁 |||||||| 作为完成提示，随后恢复主页。
        {
            count = 0;

            (*flash_count) = 0;

            (*state) = 0;

            iot_app_display_event_function_state = IOT_APP_DISPLAY_EVENT_FUNCTION_STATE_NORMAL;      //  显示选择回正常显示

            IOT_APP_DISPLAY_EVENT_FUNCTION_STOP();                          //  关闭刷新显示事件

            iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_NORMAL;   //  切回主状态

            iot_app_data_display_lux_value_flag = 1;                       //  刷新光强

            iot_app_data_display_threshold_value_flag = 1;                 //  刷新阈值
        }
        else                            //  闪烁显示完成
        {
            (*state) = !(*state);
            if ((*state))
            {
                hal_nixietube_string("|| || ||");
            }
            else
            {
                hal_nixietube_string("        ");
            }
        }
    }
}

/* STA移动帧及末帧确认；返回1表示本次FUNCTION事件结束。 */
uint8_t display_animation_sta_tick(void)
{
    iot_app_data_display_lux_value_flag = 0U;
    iot_app_data_display_threshold_value_flag = 0U;

    if (iot_app_display_sta_animation_count <
        IOT_APP_DISPLAY_STA_ANIMATION_FRAME_COUNT)
    {
        /* 与饱和消除使用完全相同的17帧移动动画。 */
        memcpy(iot_app_display_sta_animation_last_frame,
               &iot_app_display_sta_animation_string[
                   iot_app_display_sta_animation_count],
               sizeof(iot_app_display_sta_animation_last_frame));

        hal_nixietube_string(
            iot_app_display_sta_animation_last_frame);

        iot_app_display_sta_animation_count++;
    }
    else
    {
        /* 与饱和消除相同：末帧闪烁6个500ms周期。 */
        iot_app_display_sta_animation_flash_count++;

        if (iot_app_display_sta_animation_flash_count >=
            IOT_APP_DISPLAY_STA_ANIMATION_FLASH_COUNT)
        {
            /*
             * 动画完整结束就是STA硬超时点。
             * 正常完成存在极小竞态时，只恢复主页，不误报失败。
             */
#ifdef _IOT_APP_OPTICAL_H
            /*
             * 动画结束时统一做最后提交检查：
             * 1. STA仍在运行 -> 超时失败；
             * 2. 实际显示光强 != STA目标 -> 失败；
             * 3. 只有显示值精确等于目标值才正式保存并恢复主页。
             */
            if (iot_app_optical_sta_animation_finish_validate())
            {
                iot_app_display_sta_running_finish();
            }
#else
            iot_app_display_sta_running_finish();
#endif

            /* 防止本次FUNCTION事件继续落入后面的其他显示状态。 */
            return 1U;
        }

        iot_app_display_sta_animation_flash_state =
            !iot_app_display_sta_animation_flash_state;

        if (iot_app_display_sta_animation_flash_state)
        {
            hal_nixietube_string(
                iot_app_display_sta_animation_last_frame);
        }
        else
        {
            hal_nixietube_string("        ");
        }
    }
    return 0U;
}

/* STA失败提示及主页恢复。 */
void display_animation_sta_failed_tick(void)
{
    iot_app_data_display_lux_value_flag = 0U;
    iot_app_data_display_threshold_value_flag = 0U;

    if (iot_app_display_sta_failed_show_tick > 0U)
    {
        iot_app_display_sta_failed_show_tick--;
        hal_nixietube_string("STA FAIL");
    }
    else
    {
        iot_app_display_sta_restore_home();
    }
}

