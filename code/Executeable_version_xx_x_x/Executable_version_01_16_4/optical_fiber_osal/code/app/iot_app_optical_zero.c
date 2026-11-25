/* MEGA零点：标定状态机、采样统计及结果提示。 */
#include "main.h"
#include "iot_app_optical_zero.h"
#include "iot_app_optical_att_adjust.h"
#include "iot_app_optical_sta.h"
#include "iot_app_flash.h"

static volatile uint32_t g_zero_adc = IOT_APP_OPTICAL_ZERO_FACTORY_ADC; /* 当前零点 */
static uint8_t g_zero_calibrated = IOT_APP_OPTICAL_ZERO_DEFAULT_CALIBRATED; /* 已标定标志 */
static volatile uint32_t g_zero_snapshot; /* 高8位序号，中12位死区前差值，低12位映射输入 */

uint32_t optical_zero_get(void)
{
    return g_zero_adc;
}

/* 查询当前是否使用手动标定零点。 */
bool optical_zero_is_calibrated(void)
{
    return g_zero_calibrated != 0U;
}
bool optical_zero_valid(uint32_t adc)
{
    uint32_t base = IOT_APP_OPTICAL_ZERO_FACTORY_ADC;
    uint32_t diff = adc >= base ? adc - base : base - adc;
    return adc < IOT_APP_OPTICAL_ZERO_FIRST_ADC && diff <= IOT_APP_OPTICAL_ZERO_MAX_OFFSET;
}
/* 恢复有效标定值，否则使用出厂零点。 */
void optical_zero_restore(uint32_t adc, uint32_t calibrated)
{
    if (calibrated == 1U && optical_zero_valid(adc))
    {
        g_zero_adc = adc;
        g_zero_calibrated = 1U;
    }
    else
    {
        g_zero_adc = IOT_APP_OPTICAL_ZERO_FACTORY_ADC;
        g_zero_calibrated = IOT_APP_OPTICAL_ZERO_DEFAULT_CALIBRATED;
    }
}

/* 调零结算：统一保存公共参数，失败时恢复原运行零点。 */
static bool optical_zero_save(uint32_t adc)
{
    uint32_t old_adc = optical_zero_get();
    bool old_calibrated = optical_zero_is_calibrated();

    if (!optical_zero_valid(adc))
        return false;

    optical_zero_restore(adc, 1U);
    if (iot_app_data_flash_store())
        return true;

    optical_zero_restore(old_adc, old_calibrated);
    return false;
}

/* 中断发布配对采样，任务通过单次32位读取取得一致快照。 */
void optical_zero_capture(uint32_t pre, uint32_t adc)
{
    g_zero_snapshot = ((g_zero_snapshot + 0x01000000UL) & 0xFF000000UL) |
                      ((pre & 0xFFFU) << 12) | (adc & 0xFFFU);
}

#define OPTICAL_ZERO_SAMPLE_MS    5U
#define OPTICAL_ZERO_WAIT_MS      300U
#define OPTICAL_ZERO_SAMPLE_NUM   32U
#define OPTICAL_ZERO_TIMEOUT_MS   1000U
#define OPTICAL_ZERO_FLASH_MS     500U
static uint8_t zero_state = 0U; /* 0空闲 1等待 2采样 3动画 */
static uint8_t zero_combo_latch = 0U; /* 组合键锁存，双键释放后解除 */
static uint8_t g_zero_task_id; /* 显示任务ID */
static uint8_t zero_result = 0U; /* 1 DEL 2 FAIL 3 UNMG */
static uint8_t zero_flash_phase; /* 闪烁阶段 */
static uint8_t zero_count; /* 已采样点数 */
static uint8_t zero_last_seq; /* 上次采样序号 */
static uint8_t zero_old_lux_flag, zero_old_threshold_flag;
static uint16_t zero_elapsed; /* 当前阶段累计时间 */
static uint16_t zero_min, zero_max; /* 死区前差值范围 */
static uint16_t zero_map_min, zero_map_max; /* 映射输入范围 */
static uint32_t zero_sum; /* 映射输入累计值 */
static int8_t zero_att, zero_auto_att;

static void zero_show_result(uint8_t result)
{
    zero_state = 3U;
    zero_result = result;
    zero_flash_phase = 0U;
    zero_elapsed = 0U;
    hal_nixietube_string(result == 1U ? "DEL     " :
                         result == 2U ? "FAIL    " : "UNMG    ");
}

/* 初始化显示任务ID，供调零定时事件使用。 */
void optical_zero_init(uint8_t task_id)
{
    g_zero_task_id = task_id;
}

static void zero_start(void)
{
    if (osal_start_reload_timer(g_zero_task_id, OPTICAL_ZERO_EVT,
                                OPTICAL_ZERO_SAMPLE_MS) != SUCCESS) return;
    zero_old_lux_flag = iot_app_data_display_lux_value_flag;
    zero_old_threshold_flag = iot_app_data_display_threshold_value_flag;
    iot_app_data_display_lux_value_flag = 0U;
    iot_app_data_display_threshold_value_flag = 0U;
    zero_elapsed = 0U;
    zero_count = 0U;
    zero_sum = 0U;
    zero_min = zero_map_min = 0xFFFFU;
    zero_max = zero_map_max = 0U;
    zero_att = iot_app_data_optical_current_att;
    zero_auto_att = iot_app_data_optical_auto_adjust_att;
    zero_state = 1U;
    iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_ZERO_CALIBRATION;
    if (iot_app_data_optical_current_mode != IOT_APP_OPTICAL_MODE_MEGA)
        zero_show_result(3U);
    else if (g_att_search.running || iot_app_optical_sta_is_running())
    {
        zero_show_result(2U);
    }
    else
    {
        /* 进入调零，保持提示直至标定结果显示。 */
        hal_nixietube_string("SEt ZErO");
    }
}

void optical_zero_process(void)
{
    uint32_t snapshot, average;
    uint16_t adc, pre;
    uint8_t seq;
    
    if (!zero_state) return;
    
    zero_elapsed += OPTICAL_ZERO_SAMPLE_MS;
    
    if (zero_state == 3U)
    {
        if (zero_elapsed < OPTICAL_ZERO_FLASH_MS) return;
        zero_elapsed = 0U;
        ++zero_flash_phase;
        if (zero_flash_phase >= 6U)
        {
            osal_stop_timerEx(g_zero_task_id, OPTICAL_ZERO_EVT);
            zero_state = 0U;
            iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_NORMAL;
            iot_app_data_display_lux_value_flag = zero_old_lux_flag;
            iot_app_data_display_threshold_value_flag = zero_old_threshold_flag;
        }
        else if (zero_flash_phase & 1U) hal_nixietube_string("        ");
        else hal_nixietube_string(zero_result == 1U ? "DEL     " :
                                  zero_result == 2U ? "FAIL    " : "UNMG    ");
        return;
    }
    /* 采样过程保护，存在别的启动就自动取消 。*/
    if ((iot_app_data_optical_current_mode != IOT_APP_OPTICAL_MODE_MEGA) ||
        (iot_app_data_optical_current_att != zero_att) ||
        (iot_app_data_optical_auto_adjust_att != zero_auto_att) ||
        (g_att_search.running || iot_app_optical_sta_is_running())) { zero_show_result(2U); return; }
    
    snapshot = g_zero_snapshot;
    
    /* 获取当前帧序号 */
    seq = (uint8_t)(snapshot >> 24);
    
    /* 等待300ms 。*/
    if (zero_state == 1U)
    {
        if (zero_elapsed >= OPTICAL_ZERO_WAIT_MS)
        {
            zero_state = 2U;
            zero_elapsed = 0U;
            zero_last_seq = seq;
        }
        return;
    }
    
    /* 超时 。*/
    if (zero_elapsed >= OPTICAL_ZERO_TIMEOUT_MS) { zero_show_result(2U); return; }
    
    /* 帧是旧的 。*/
    if (seq == zero_last_seq) return; /* 不重复采集旧数据 */
                      
    /* 更新帧 。*/
    zero_last_seq = seq;
    
    /* 获取数据 。*/
    adc = (uint16_t)(snapshot & 0xFFFU);
    pre = (uint16_t)((snapshot >> 12) & 0xFFFU);
    zero_sum += adc;
    if (pre < zero_min) zero_min = pre;
    if (pre > zero_max) zero_max = pre;
    if (adc < zero_map_min) zero_map_min = adc;
    if (adc > zero_map_max) zero_map_max = adc;
    if (++zero_count < OPTICAL_ZERO_SAMPLE_NUM) return;
    
    average = (zero_sum + OPTICAL_ZERO_SAMPLE_NUM / 2U) / OPTICAL_ZERO_SAMPLE_NUM;
    if (((uint32_t)(zero_max - zero_min) > IOT_APP_OPTICAL_ZERO_MAX_RANGE) ||
        ((uint32_t)(zero_map_max - zero_map_min) > IOT_APP_OPTICAL_ZERO_MAX_RANGE) ||
        !optical_zero_valid(average) || !optical_zero_save(average))
    { zero_show_result(2U); return; }
    
    
    zero_show_result(1U);
}


/* 组合键接管后，双键全部释放前不执行普通按键业务。 */
bool optical_zero_key(uint8_t keys, uint8_t hold_keys,
                      uint32_t ms, bool allowed)
{
    const uint8_t mask = HAL_KEY_PRESET | HAL_KEY_RIGHT_SUB;
    static uint32_t held_ms; /* 双键同时按下的累计时间 */
    static uint8_t triggered; /* 本次组合键已触发或取消 */

    if (!zero_combo_latch && !zero_state && allowed &&
        (keys & mask) == mask)
    {
        zero_combo_latch = 1U;
        triggered = 0U;
        held_ms = 0U;
    }

    if (zero_combo_latch)
    {
        /* 提前松键或界面条件变化：取消本次启动。 */
        if ((keys & mask) != mask || !allowed)
        {
            triggered = 1U;
        }

        if (!triggered && ms)
        {
            held_ms += ms;
            if (held_ms >= 3000U && (hold_keys & mask) == mask)
            {
                triggered = 1U;
                zero_start();
            }
        }

        /* 双键全部释放后解除锁存，释放事件仍由本模块接管。 */
        if (!(keys & mask))
        {
            zero_combo_latch = 0U;
        }
        return true;
    }

    /* 标定及结果提示期间屏蔽普通按键。 */
    return zero_state != 0U;
}
