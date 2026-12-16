/* MEGA零点：标定状态机、采样统计及结果提示。 */
#include "main.h"
#include "iot_app_optical_zero.h"
#include "iot_app_optical_att_adjust.h"
#include "iot_app_optical_sta.h"
#include "iot_app_flash.h"

static volatile uint32_t g_zero_adc = IOT_APP_OPTICAL_ZERO_FACTORY_ADC;     /* 当前零点 */
static uint8_t g_zero_calibrated = IOT_APP_OPTICAL_ZERO_DEFAULT_CALIBRATED; /* 已标定标志 */
static volatile uint32_t g_zero_snapshot;                                   /* 高8位保留，中12位死区前差值，低12位映射输入 */

/* 获取当前生效的零点，供光强映射、显示平滑及Flash保存使用。 */
uint32_t optical_zero_get(void)
{
    return g_zero_adc;
}

/* 查询当前是否使用手动标定零点。 */
bool optical_zero_is_calibrated(void)
{
    return g_zero_calibrated != 0U;
}
/* 检查候选零点：必须低于第一段终点，且相对出厂基准的绝对偏差不超过上限。 */
bool optical_zero_valid(uint32_t adc)
{
    /* 出厂基准与候选值的绝对差，避免无符号减法下溢。 */
    uint32_t base = IOT_APP_OPTICAL_ZERO_FACTORY_ADC;
    uint32_t diff = adc >= base ? adc - base : base - adc;
    return adc < IOT_APP_OPTICAL_ZERO_FIRST_ADC && diff <= IOT_APP_OPTICAL_ZERO_MAX_OFFSET;
}
/* 恢复有效标定值，否则使用出厂零点。 */
void optical_zero_restore(uint32_t adc, uint32_t calibrated)
{
    /* 只有标定标志为1且零点合法时才恢复手动标定值。 */
    if (calibrated == 1U && optical_zero_valid(adc))
    {
        g_zero_adc = adc;
        g_zero_calibrated = 1U;
    }
    else
    {
        /* 无有效标定记录时恢复出厂默认值。 */
        g_zero_adc = IOT_APP_OPTICAL_ZERO_FACTORY_ADC;
        g_zero_calibrated = IOT_APP_OPTICAL_ZERO_DEFAULT_CALIBRATED;
    }
}

/* 调零结算：统一保存公共参数，失败时恢复原运行零点。 */
static bool optical_zero_save(uint32_t adc)
{
    /* 备份当前运行零点和标定标志，供保存失败时恢复。 */
    uint32_t old_adc = optical_zero_get();
    bool old_calibrated = optical_zero_is_calibrated();

    if (!optical_zero_valid(adc))
        return false;

    /* 先更新运行参数，再调用统一Flash保存接口采集全部参数。 */
    optical_zero_restore(adc, 1U);
    if (iot_app_data_flash_store())
        /* 组合键已接管，本次按键事件不再交给普通业务。 */
        return true;

    /* 保存失败仅恢复RAM运行参数，不代表Flash一定未改变。 */
    optical_zero_restore(old_adc, old_calibrated);
    return false;
}

/* 中断发布配对采样，任务通过单次32位读取取得一致快照。 */
void optical_zero_capture(uint32_t pre, uint32_t adc)
{
    /* 持续覆盖最新采样，两个ADC差值各保留低12位。 */
    g_zero_snapshot = ((pre & 0xFFFU) << 12) | (adc & 0xFFFU);
}

#define OPTICAL_ZERO_SAMPLE_MS    5U    /* 周期事件间隔（ms） */
#define OPTICAL_ZERO_WAIT_MS      300U  /* 启动后稳定等待时间（ms） */
#define OPTICAL_ZERO_SAMPLE_NUM   32U   /* 定时抽样数量 */
#define OPTICAL_ZERO_TIMEOUT_MS   1000U /* 采样阶段超时（ms） */
#define OPTICAL_ZERO_FLASH_MS     500U  /* 结果亮灭切换间隔（ms） */
static uint8_t zero_state = 0U;         /* 0空闲 1等待 2采样 3动画 */
static uint8_t zero_combo_latch = 0U;   /* 组合键锁存，双键释放后解除 */
static uint8_t g_zero_task_id;          /* 显示任务ID */
static uint8_t zero_result = 0U;        /* 1 DEL 2 FAIL 3 UNMG */
/* 失败编号：0定时器，1 ATT搜索，2 STA运行，3模式变化，
 * 4手动ATT变化，5自动ATT变化，6采样超时，7死区前波动，
 * 8映射ADC波动，9零点非法，10 Flash保存。 */
static uint8_t zero_fail_reason;
static uint8_t zero_flash_phase;        /* 闪烁阶段 */
static uint8_t zero_count;              /* 已采样点数 */
/* 备份调零前的光强和阈值显示刷新开关。 */
static uint8_t zero_old_lux_flag, zero_old_threshold_flag;
static uint16_t zero_elapsed;           /* 当前阶段累计时间 */
static uint16_t zero_min, zero_max;     /* 死区前差值范围 */
static uint16_t zero_map_min, zero_map_max; /* 映射输入范围 */
static uint32_t zero_sum;                   /* 映射输入累计值 */
/* 记录启动时的手动ATT和自动ATT，采样期间不允许变化。 */
static int8_t zero_att, zero_auto_att;

/* 统一显示结果，保证首次提示与后续闪烁显示相同编号。 */
static void zero_render_result(void)
{
    char fail_text[] = "FAIL   0";

    if (zero_result == 2U)
    {
        /* 失败编号右对齐，支持一位和两位编号。 */
        if (zero_fail_reason >= 10U)
            fail_text[6] = (char)('0' + zero_fail_reason / 10U);
        fail_text[7] = (char)('0' + zero_fail_reason % 10U);
        hal_nixietube_string(fail_text);
    }
    else
    {
        hal_nixietube_string(zero_result == 1U ? "DEL     " : "UNMG    ");
    }
}

/* 进入结果提示阶段，result：1成功、2失败、3非MEGA模式。 */
static void zero_show_result(uint8_t result)
{
    zero_state = 3U;
    zero_result = result;
    /* 从亮屏阶段开始，重新计算闪烁时间。 */
    zero_flash_phase = 0U;
    /* 清零当前阶段累计时间。 */
    zero_elapsed = 0U;
    zero_render_result();
}

/* 记录失败原因并进入原有结果闪烁流程。 */
static void zero_show_fail(uint8_t reason)
{
    zero_fail_reason = reason;
    zero_show_result(2U);
}

/* 初始化显示任务ID，供调零定时事件使用。 */
void optical_zero_init(uint8_t task_id)
{
    g_zero_task_id = task_id;
}

/* 启动5ms周期事件，初始化采样统计并检查进入条件。 */
static void zero_start(void)
{
    /* 定时器启动失败时无法执行闪烁，仅尝试显示一次FAIL 0。 */
    if (osal_start_reload_timer(g_zero_task_id, OPTICAL_ZERO_EVT,
                                OPTICAL_ZERO_SAMPLE_MS) != SUCCESS)
    {
        zero_fail_reason = 0U;
        hal_nixietube_string("FAIL   0");
        return;
    }
    /* 备份并关闭普通显示刷新，避免覆盖调零提示。 */
    zero_old_lux_flag = iot_app_data_display_lux_value_flag;
    zero_old_threshold_flag = iot_app_data_display_threshold_value_flag;
    iot_app_data_display_lux_value_flag = 0U;
    iot_app_data_display_threshold_value_flag = 0U;
    /* 清零当前阶段累计时间。 */
    zero_elapsed = 0U;
    /* 清零采样计数和累加和。 */
    zero_count = 0U;
    zero_sum = 0U;
    /* 最小值初始化为最大16位数，最大值初始化为0，便于首次采样更新。 */
    zero_min = zero_map_min = 0xFFFFU;
    zero_max = zero_map_max = 0U;
    /* 记录当前ATT，作为后续采样过程的保护基准。 */
    zero_att = iot_app_data_optical_current_att;
    zero_auto_att = iot_app_data_optical_auto_adjust_att;
    /* 进入等待阶段，并切换系统状态为调零。 */
    zero_state = 1U;
    iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_ZERO_CALIBRATION;
    /* 非MEGA显示UNMG；ATT搜索或STA运行时显示FAIL。 */
    if (iot_app_data_optical_current_mode != IOT_APP_OPTICAL_MODE_MEGA)
        zero_show_result(3U);
    else if (g_att_search.running)
    {
        zero_show_fail(1U);
    }
    else if (iot_app_optical_sta_is_running())
    {
        zero_show_fail(2U);
    }
    else
    {
        /* 进入调零，保持提示直至标定结果显示。 */
        hal_nixietube_string("SEt ZErO");
    }
}

/* 调零周期任务：等待、采样、结算和结果闪烁，每次事件推进一次。 */
void optical_zero_process(void)
{
    /* snapshot为配对采样快照，average为最终映射ADC平均值。 */
    uint32_t snapshot, average;
    /* adc为映射输入，pre为最终死区前差值。 */
    uint16_t adc, pre;

    /* 空闲状态无需处理。 */
    if (!zero_state) return;

    /* 按事件周期累计逻辑时间，并非读取实际硬件时间戳。 */
    zero_elapsed += OPTICAL_ZERO_SAMPLE_MS;

    /* 结果提示阶段：每500ms切换一次亮灭，累计6次切换后退出。 */
    if (zero_state == 3U)
    {
        if (zero_elapsed < OPTICAL_ZERO_FLASH_MS) return;
        zero_elapsed = 0U;
        ++zero_flash_phase;
        /* 结束三轮提示，停止定时器并恢复普通显示状态。 */
        if (zero_flash_phase >= 6U)
        {
            osal_stop_timerEx(g_zero_task_id, OPTICAL_ZERO_EVT);
            zero_state = 0U;
            iot_app_data_system_state = IOT_APP_DATA_SYSTEM_STATE_NORMAL;
            iot_app_data_display_lux_value_flag = zero_old_lux_flag;
            iot_app_data_display_threshold_value_flag = zero_old_threshold_flag;
        }
        /* 奇数阶段清屏，偶数阶段重新显示结果字符串。 */
        else if (zero_flash_phase & 1U) hal_nixietube_string("        ");
        else zero_render_result();
        return;
    }
    /* 等待及采样期间，模式、ATT发生变化或启动ATT搜索/STA时终止标定。 */
    if (iot_app_data_optical_current_mode != IOT_APP_OPTICAL_MODE_MEGA)
    {
        zero_show_fail(3U);
        return;
    }
    if (iot_app_data_optical_current_att != zero_att)
    {
        zero_show_fail(4U);
        return;
    }
    if (iot_app_data_optical_auto_adjust_att != zero_auto_att)
    {
        zero_show_fail(5U);
        return;
    }
    if (g_att_search.running)
    {
        zero_show_fail(1U);
        return;
    }
    if (iot_app_optical_sta_is_running())
    {
        zero_show_fail(2U);
        return;
    }

    /* 等待阶段：等待300ms后切换到采样阶段，重新计时。 */
    if (zero_state == 1U)
    {
        if (zero_elapsed >= OPTICAL_ZERO_WAIT_MS)
        {
            zero_state = 2U;
            zero_elapsed = 0U;
        }
        return;
    }

    /* 采样阶段达到1000ms仍未完成时，显示FAIL。 */
    if (zero_elapsed >= OPTICAL_ZERO_TIMEOUT_MS)
    {
        zero_show_fail(6U);
        return;
    }

    /* 每次5ms采样事件直接读取最新快照，不检查是否更新。 */
    snapshot = g_zero_snapshot;

    /* 提取低12位映射输入和中间12位死区前差值。 */
    adc = (uint16_t)(snapshot & 0xFFFU);
    pre = (uint16_t)((snapshot >> 12) & 0xFFFU);
    /* 仅累加映射输入用于求零点，死区前差值只用于稳定性判断。 */
    zero_sum += adc;
    /* 更新两组数据各自的最小值和最大值，用于计算峰峰值。 */
    if (pre < zero_min) zero_min = pre;
    if (pre > zero_max) zero_max = pre;
    if (adc < zero_map_min) zero_map_min = adc;
    if (adc > zero_map_max) zero_map_max = adc;
    /* 累计定时抽样点，未达到32点则等待下次事件。 */
    if (++zero_count < OPTICAL_ZERO_SAMPLE_NUM) return;

    /* 整数四舍五入求平均值：累加和加采样数的一半，再除以采样数。 */
    average = (zero_sum + OPTICAL_ZERO_SAMPLE_NUM / 2U) / OPTICAL_ZERO_SAMPLE_NUM;
    /* 增加手动零点补偿。 */
    average += IOT_APP_OPTICAL_ZERO_COMPENSATION;
    /* 依次检查两组峰峰值、平均值合法性和Flash保存结果；任一失败显示FAIL。 */
    if ((uint32_t)(zero_max - zero_min) > IOT_APP_OPTICAL_ZERO_MAX_RANGE)
    {
        zero_show_fail(7U);
        return;
    }
    if ((uint32_t)(zero_map_max - zero_map_min) > IOT_APP_OPTICAL_ZERO_MAX_RANGE)
    {
        zero_show_fail(8U);
        return;
    }
    if (!optical_zero_valid(average))
    {
        zero_show_fail(9U);
        return;
    }
    if (!optical_zero_save(average))
    {
        zero_show_fail(10U);
        return;
    }


    /* 全部检查通过且公共保存返回成功，显示DEL。 */
    zero_show_result(1U);
}


/* 组合键接管后，双键全部释放前不执行普通按键业务。 */
bool optical_zero_key(uint8_t keys, uint8_t hold_keys,
                      uint32_t ms, bool allowed)
{
    /* PRESET与右减键组成调零组合键。 */
    const uint8_t mask = HAL_KEY_PRESET | HAL_KEY_RIGHT_SUB;
    static uint32_t held_ms; /* 双键同时按下的累计时间 */
    static uint8_t triggered; /* 本次组合键已触发或取消 */

    /* 仅在空闲、允许进入且双键同时按下时接管组合键。 */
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

        /* 未取消或触发时累计按键扫描时间，达到3秒且双键均为长按才启动。 */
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
        /* 组合键已接管，本次按键事件不再交给普通业务。 */
        return true;
    }

    /* 标定及结果提示期间屏蔽普通按键。 */
    return zero_state != 0U;
}
