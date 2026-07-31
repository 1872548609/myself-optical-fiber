#include "main.h"
#include "optical_composite_filter.h"
#include <string.h>

#if (OPTICAL_COMPOSITE_FILTER_RTT_ENABLE != 0U)
#include "SEGGER_RTT.h"
#endif

/* ============================================================================
 * 文件：optical_composite_filter.c
 *
 * 本文件实现三个核心功能：
 *
 *   1. 最近 N 点一级滤波值的环形队列；
 *   2. 基于最小二乘直线拟合的趋势斜率 k；
 *   3. 快速直通与一阶低通之间的带滞回状态切换。
 *
 * 本模块不负责原始 ADC 滤波，也不负责 DeadBand。
 * 调用方应先完成原版一级滤波和 DeadBand，再把结果送入
 * optical_composite_filter_update()。
 * ========================================================================== */

/* ============================================================================
 * 当前模式对应的运行参数。
 *
 * 将头文件中的各模式宏集中转换成一个结构体，后续算法代码不需要在
 * 每一步重复 switch(mode)，便于审查和维护。
 * ========================================================================== */
typedef struct
{
    /* 最小二乘使用的最近数据点数。 */
    uint16_t window_size;

    /* 进入快速状态的 |k| 阈值，已经放大 1000 倍。 */
    int32_t  k_enter_scaled;

    /* 退出快速状态的 |k| 阈值，已经放大 1000 倍。 */
    int32_t  k_exit_scaled;

    /* 一阶低通 alpha 的分子。 */
    int32_t  alpha_num;

    /* 一阶低通 alpha 的分母。 */
    int32_t  alpha_den;

    /* 0=当前模式旁路组合滤波；1=当前模式启用组合滤波。 */
    uint8_t  enabled;
} optical_composite_config_t;

/* ============================================================================
 * 根据当前模式获取配置，并对配置做防御性修正。
 *
 * 防御性修正包括：
 *   1. window_size 不允许超过实际数组容量；
 *   2. K 阈值统一转换为非负数，因为状态判断使用 |k|；
 *   3. K_EXIT 不允许大于 K_ENTER；
 *   4. alpha_num 被限制在 [0, alpha_den]，保证 alpha∈[0,1]。
 *
 * 对未知模式：
 *   enabled 保持 0U，直接旁路组合滤波。
 * ========================================================================== */
static optical_composite_config_t optical_composite_get_config(uint8_t mode)
{
    optical_composite_config_t cfg;

    /*
     * 先填入一组确定有效的默认参数。
     * 即使 mode 不属于任何已知模式，结构体内也不会留下未初始化成员。
     * 未知模式最终 enabled=0U，因此不会真正执行组合滤波。
     */
    cfg.window_size = OPTICAL_COMPOSITE_K_WINDOW_MEGA;
    cfg.k_enter_scaled = OPTICAL_COMPOSITE_K_ENTER_MEGA;
    cfg.k_exit_scaled = OPTICAL_COMPOSITE_K_EXIT_MEGA;
    cfg.alpha_num = OPTICAL_COMPOSITE_LPF_ALPHA_NUM_MEGA;
    cfg.alpha_den = OPTICAL_COMPOSITE_LPF_ALPHA_DEN_MEGA;
    cfg.enabled = 0U;

    /* 按当前工作模式装载独立参数。 */
    switch (mode)
    {
        case IOT_APP_OPTICAL_MODE_MEGA:
            cfg.window_size = OPTICAL_COMPOSITE_K_WINDOW_MEGA;
            cfg.k_enter_scaled = OPTICAL_COMPOSITE_K_ENTER_MEGA;
            cfg.k_exit_scaled = OPTICAL_COMPOSITE_K_EXIT_MEGA;
            cfg.alpha_num = OPTICAL_COMPOSITE_LPF_ALPHA_NUM_MEGA;
            cfg.alpha_den = OPTICAL_COMPOSITE_LPF_ALPHA_DEN_MEGA;
            cfg.enabled = OPTICAL_COMPOSITE_FILTER_ENABLE_MEGA;
            break;

        case IOT_APP_OPTICAL_MODE_SUPER:
            cfg.window_size = OPTICAL_COMPOSITE_K_WINDOW_SUPER;
            cfg.k_enter_scaled = OPTICAL_COMPOSITE_K_ENTER_SUPER;
            cfg.k_exit_scaled = OPTICAL_COMPOSITE_K_EXIT_SUPER;
            cfg.alpha_num = OPTICAL_COMPOSITE_LPF_ALPHA_NUM_SUPER;
            cfg.alpha_den = OPTICAL_COMPOSITE_LPF_ALPHA_DEN_SUPER;
            cfg.enabled = OPTICAL_COMPOSITE_FILTER_ENABLE_SUPER;
            break;

        case IOT_APP_OPTICAL_MODE_FINE:
            cfg.window_size = OPTICAL_COMPOSITE_K_WINDOW_FINE;
            cfg.k_enter_scaled = OPTICAL_COMPOSITE_K_ENTER_FINE;
            cfg.k_exit_scaled = OPTICAL_COMPOSITE_K_EXIT_FINE;
            cfg.alpha_num = OPTICAL_COMPOSITE_LPF_ALPHA_NUM_FINE;
            cfg.alpha_den = OPTICAL_COMPOSITE_LPF_ALPHA_DEN_FINE;
            cfg.enabled = OPTICAL_COMPOSITE_FILTER_ENABLE_FINE;
            break;

        case IOT_APP_OPTICAL_MODE_HSP:
            cfg.window_size = OPTICAL_COMPOSITE_K_WINDOW_HSP;
            cfg.k_enter_scaled = OPTICAL_COMPOSITE_K_ENTER_HSP;
            cfg.k_exit_scaled = OPTICAL_COMPOSITE_K_EXIT_HSP;
            cfg.alpha_num = OPTICAL_COMPOSITE_LPF_ALPHA_NUM_HSP;
            cfg.alpha_den = OPTICAL_COMPOSITE_LPF_ALPHA_DEN_HSP;
            cfg.enabled = OPTICAL_COMPOSITE_FILTER_ENABLE_HSP;
            break;

        default:
            /* 未知模式不执行组合滤波，保持原版输出。 */
            cfg.enabled = 0U;
            break;
    }

    /*
     * 头文件中的数组容量已经按四个模式最大窗口生成。
     * 此处再做一次运行时限制，防止后续改代码时出现越界。
     */
    if (cfg.window_size > OPTICAL_COMPOSITE_K_WINDOW_CAPACITY)
    {
        cfg.window_size = OPTICAL_COMPOSITE_K_WINDOW_CAPACITY;
    }

    /*
     * K 判断只使用绝对值，因此阈值本身统一保持非负。
     * 即使宏误写成负数，也自动转换为对应正数。
     */
    if (cfg.k_enter_scaled < 0)
    {
        cfg.k_enter_scaled = -cfg.k_enter_scaled;
    }

    if (cfg.k_exit_scaled < 0)
    {
        cfg.k_exit_scaled = -cfg.k_exit_scaled;
    }

    /*
     * 正常滞回要求：退出阈值 <= 进入阈值。
     * 若误配置相反，则把退出阈值钳制到进入阈值。
     */
    if (cfg.k_exit_scaled > cfg.k_enter_scaled)
    {
        cfg.k_exit_scaled = cfg.k_enter_scaled;
    }

    /* alpha 不允许小于 0。alpha=0 时低通保持初始值不再跟随。 */
    if (cfg.alpha_num < 0)
    {
        cfg.alpha_num = 0;
    }

    /* alpha 不允许大于 1，避免低通更新发生过冲。 */
    if (cfg.alpha_num > cfg.alpha_den)
    {
        cfg.alpha_num = cfg.alpha_den;
    }

    return cfg;
}

/* ============================================================================
 * 清空组合滤波器全部状态。
 *
 * memset 会清除：
 *   - K 环形窗口内容；
 *   - 写入索引和有效点数；
 *   - 低通状态；
 *   - K 值；
 *   - 快速状态；
 *   - 最近输出；
 *   - RTT 降频计数器（若启用）。
 *
 * mode_backup 随后设置为 0xffU，表示“当前尚未绑定任何有效模式”。
 * 下一次 update() 会把它更新为真实模式。
 * ========================================================================== */
void optical_composite_filter_reset(optical_composite_filter_t *filter)
{
    if (filter == 0)
    {
        return;
    }

    memset(filter, 0, sizeof(*filter));
    filter->mode_backup = 0xffU;
}

/* 初始化和复位使用同一套逻辑，避免两处初始化行为不一致。 */
void optical_composite_filter_init(optical_composite_filter_t *filter)
{
    optical_composite_filter_reset(filter);
}

/* ============================================================================
 * 把放大 1000 倍的低通状态转换回 uint16_t ADC 值。
 *
 * 转换过程：
 *   1. 小于等于 0 时返回 0；
 *   2. 加上 SCALE/2 后再除以 SCALE，实现正数四舍五入；
 *   3. 超过 uint16_t 上限时饱和到 65535。
 *
 * 当前 ADC 实际范围远小于 65535，但保留饱和保护可避免未来扩展时溢出。
 * ========================================================================== */
static uint16_t optical_composite_lpf_to_u16(int64_t low_pass_scaled)
{
    int64_t value;

    if (low_pass_scaled <= 0)
    {
        return 0U;
    }

    value = (low_pass_scaled + (OPTICAL_COMPOSITE_FIXED_SCALE / 2L)) /
            OPTICAL_COMPOSITE_FIXED_SCALE;

    if (value > 65535L)
    {
        value = 65535L;
    }

    return (uint16_t)value;
}

/* ============================================================================
 * 更新二级一阶低通内部状态。
 *
 * 数学公式：
 *
 *   y[n] = y[n-1] + alpha × (x[n] - y[n-1])
 *
 * 定点实现：
 *
 *   target_scaled = x[n] × 1000
 *   error_scaled  = target_scaled - low_pass_scaled
 *   low_pass_scaled += error_scaled × alpha_num / alpha_den
 *
 * 为什么低通状态要放大 1000 倍：
 *   如果直接使用整数 ADC，例如误差只有 1 ADC，alpha=0.02 时：
 *
 *      1 × 2 / 100 = 0
 *
 *   会被整数除法直接截断，低通无法继续移动。
 *   放大 1000 倍后，小数累积可以保留在 low_pass_scaled 中。
 *
 * 第一次输入：
 *   直接把低通状态初始化为当前输入，不从 0 缓慢爬升。
 * ========================================================================== */
static void optical_composite_lpf_update(
    optical_composite_filter_t *filter,
    uint16_t input,
    const optical_composite_config_t *cfg)
{
    int64_t target_scaled;
    int64_t error_scaled;

    target_scaled = (int64_t)input * OPTICAL_COMPOSITE_FIXED_SCALE;

    if (filter->low_pass_initialized == 0U)
    {
        filter->low_pass_scaled = target_scaled;
        filter->low_pass_initialized = 1U;
        return;
    }

    error_scaled = target_scaled - filter->low_pass_scaled;

    filter->low_pass_scaled +=
        (error_scaled * (int64_t)cfg->alpha_num) /
        (int64_t)cfg->alpha_den;
}

/* ============================================================================
 * 向最小二乘环形窗口压入一个新值。
 *
 * 例：window_size = 4
 *
 * 初始写入 10、11、12、13 后：
 *   data = [10, 11, 12, 13]
 *   write_index = 0
 *
 * 此时窗口已经填满，write_index 指向最旧值 10。
 * 新值 14 到来时覆盖 data[0]：
 *   data = [14, 11, 12, 13]
 *   write_index = 1
 *
 * 此时最旧值变为 11，而 write_index 也正好指向 data[1]。
 * 因此窗口满后，write_index 始终同时表示：
 *   - 下一次要写入的位置；
 *   - 当前最旧数据的位置。
 *
 * 这种实现不需要每次把整个数组左移，运算量固定。
 * ========================================================================== */
static void optical_composite_k_push(
    optical_composite_filter_t *filter,
    uint16_t input,
    uint16_t window_size)
{
    /* 新值覆盖当前最旧值，或在窗口未满时写入下一个空位置。 */
    filter->k_data[filter->k_write_index] = input;

    /* 写入位置向前移动，达到当前模式窗口末尾后回绕到 0。 */
    filter->k_write_index++;
    if (filter->k_write_index >= window_size)
    {
        filter->k_write_index = 0U;
    }

    /* 有效点数只在窗口未满时增长，满后保持 window_size。 */
    if (filter->k_count < window_size)
    {
        filter->k_count++;
    }
}

/* ============================================================================
 * 使用最近 N 点做一元线性最小二乘拟合，计算趋势斜率 k。
 *
 * 给最近 N 个一级滤波值配置等间隔横坐标：
 *
 *   x = 0, 1, 2, ..., N-1
 *   y = 按时间从旧到新的一级滤波值
 *
 * 拟合直线：
 *
 *   y = kx + b
 *
 * 最小二乘斜率公式：
 *
 *       N·Σ(xy) - Σx·Σy
 *   k = -----------------
 *       N·Σ(x²) - (Σx)²
 *
 * 返回值：
 *
 *   k_scaled = k × 1000
 *
 * 斜率含义：
 *   k > 0：整体呈上升趋势；
 *   k < 0：整体呈下降趋势；
 *   |k| 越大：单位更新周期内的变化越明显。
 *
 * 注意：
 *   这里的“每次更新”指每产生一次 first_stage_value，而不是固定的秒。
 *   如果不同模式一级结果更新周期不同，那么相同 k 对应的实际 ADC/秒不同。
 * ========================================================================== */
static int32_t optical_composite_k_calculate(
    const optical_composite_filter_t *filter,
    uint16_t window_size)
{
    uint16_t i;
    uint16_t index;
    int64_t sum_x;
    int64_t sum_y;
    int64_t sum_xy;
    int64_t sum_x2;
    int64_t numerator;
    int64_t denominator;
    int64_t scaled_numerator;

    /*
     * 窗口未满时不计算 K。
     * update() 会在这个阶段直接输出最新一级滤波值。
     */
    if ((filter == 0) ||
        (window_size < 2U) ||
        (filter->k_count < window_size))
    {
        return 0;
    }

    sum_x = 0;
    sum_y = 0;
    sum_xy = 0;
    sum_x2 = 0;

    /*
     * 窗口满后，k_write_index 指向最旧值。
     * 必须按“最旧 → 最新”的时间顺序给 x 配置 0..N-1。
     *
     * 如果直接从数组下标 0 开始，而不考虑环形队列的时间顺序，
     * 数组回绕后会破坏真实时间关系，导致斜率方向和大小错误。
     */
    index = filter->k_write_index;

    for (i = 0U; i < window_size; i++)
    {
        int64_t x;
        int64_t y;

        x = (int64_t)i;
        y = (int64_t)filter->k_data[index];

        sum_x += x;
        sum_y += y;
        sum_xy += x * y;
        sum_x2 += x * x;

        /* 沿环形数组读取，达到窗口末尾后回到 0。 */
        index++;
        if (index >= window_size)
        {
            index = 0U;
        }
    }

    /* 最小二乘公式的分子。分子保留符号，用于区分上升和下降。 */
    numerator =
        (int64_t)window_size * sum_xy -
        sum_x * sum_y;

    /* 最小二乘公式的分母。只要 N>=2 且 x 不全相同，分母应大于 0。 */
    denominator =
        (int64_t)window_size * sum_x2 -
        sum_x * sum_x;

    if (denominator <= 0)
    {
        return 0;
    }

    /* 在除法前乘以 1000，得到 k×1000 的定点结果。 */
    scaled_numerator = numerator * OPTICAL_COMPOSITE_FIXED_SCALE;

    /*
     * 有符号四舍五入：
     *   正数除法前加 denominator/2；
     *   负数除法前减 denominator/2。
     *
     * 这样正负斜率都按“离零更远”的方向完成标准四舍五入，
     * 而不是简单依赖 C 语言整数除法向零截断。
     */
    if (scaled_numerator >= 0)
    {
        scaled_numerator += denominator / 2;
    }
    else
    {
        scaled_numerator -= denominator / 2;
    }

    /*
     * uint16_t 输入的理论斜率范围远小于 int32_t 可表示范围，
     * 因此这里转换为 int32_t 足够保存 k×1000。
     */
    return (int32_t)(scaled_numerator / denominator);
}

/* ============================================================================
 * 计算 int32_t 绝对值。
 *
 * 标准的 -INT32_MIN 会溢出，但本算法的 k_scaled 实际范围远小于
 * INT32_MIN，因此这里不会遇到该边界。
 * ========================================================================== */
static int32_t optical_composite_abs_i32(int32_t value)
{
    if (value >= 0)
    {
        return value;
    }

    return -value;
}

#if (OPTICAL_COMPOSITE_FILTER_RTT_ENABLE != 0U)
/* ============================================================================
 * 组合滤波 RTT 调试输出。
 *
 * 该函数可能位于 ADC 中断调用链内，SEGGER_RTT_printf() 会增加中断时间。
 * 因此：
 *   - 默认编译关闭；
 *   - 仅在参数验证阶段临时开启；
 *   - 正式版本必须关闭；
 *   - RTT_DIV 只降低打印频率，单次打印仍然有执行开销。
 * ========================================================================== */
static void optical_composite_debug_print(
    optical_composite_filter_t *filter,
    uint16_t first_stage,
    uint16_t low_pass,
    uint16_t output,
    uint8_t mode)
{
    filter->rtt_div_count++;

    /* 尚未达到降频计数，不打印。 */
    if (filter->rtt_div_count < OPTICAL_COMPOSITE_FILTER_RTT_DIV)
    {
        return;
    }

    filter->rtt_div_count = 0U;

    SEGGER_RTT_printf(
        0,
        "CF,mode:%u,f1:%u,kx1000:%ld,fast:%u,lpf:%u,out:%u\r\n",
        (unsigned int)mode,
        (unsigned int)first_stage,
        (long)filter->k_scaled,
        (unsigned int)filter->fast_mode,
        (unsigned int)low_pass,
        (unsigned int)output);
}
#endif

/* ============================================================================
 * 输入一个新的 DeadBand 后一级滤波值，并返回自适应组合滤波结果。
 *
 * 完整执行顺序：
 *
 *   1. 检查实例指针；
 *   2. 检查模式是否变化，变化则清空全部组合滤波历史；
 *   3. 读取当前模式配置；
 *   4. 若总开关或当前模式关闭，则完全旁路；
 *   5. 每次调用都更新二级低通；
 *   6. 把当前一级值压入最近 N 点环形窗口；
 *   7. 窗口未满时直接输出一级值；
 *   8. 窗口满后计算最小二乘斜率 k；
 *   9. 使用 |k| 和 0.30/0.20 类滞回阈值更新状态；
 *  10. 快速状态输出一级值，稳定状态输出低通值。
 *
 * 重要设计点：
 *   低通在快速状态下也始终后台更新，而不是暂停。
 *   退出快速状态时又会把低通状态同步到当前一级值，避免切换瞬间
 *   从当前快速值跳回明显滞后的低通值。
 * ========================================================================== */
uint16_t optical_composite_filter_update(
    optical_composite_filter_t *filter,
    uint16_t first_stage_value,
    uint8_t mode)
{
    optical_composite_config_t cfg;
    uint16_t low_pass_value;
    uint16_t output;
    int32_t abs_k;

    /* 空指针时不做任何处理，安全地返回原始一级值。 */
    if (filter == 0)
    {
        return first_stage_value;
    }

    /*
     * 模式变化时清空旧模式历史。
     * 不同模式可能具有不同 ADC 范围、更新周期、窗口长度和低通参数，
     * 旧模式的数据不能参与新模式的趋势计算。
     */
    if (filter->mode_backup != mode)
    {
        optical_composite_filter_reset(filter);
        filter->mode_backup = mode;
    }

    /* 获取当前模式参数，并完成参数钳制。 */
    cfg = optical_composite_get_config(mode);

#if (OPTICAL_COMPOSITE_FILTER_ENABLE == 0U)
    /*
     * 总开关在编译期关闭时，强制覆盖当前模式开关。
     * 编译器通常会进一步删除不可达的组合滤波分支。
     */
    cfg.enabled = 0U;
#endif

    if (cfg.enabled == 0U)
    {
        /*
         * 完全旁路：
         *   - 不更新 K 窗口；
         *   - 不更新低通；
         *   - 不切换 fast_mode；
         *   - 直接保持原版一级输出。
         */
        filter->last_output = first_stage_value;
        return first_stage_value;
    }

    /*
     * 无论当前处于快速状态还是稳定状态，每次一级结果到来都更新低通。
     * 即使 DeadBand 使连续多个 first_stage_value 完全相同，也继续更新，
     * 让低通内部状态持续向该稳定值收敛。
     */
    optical_composite_lpf_update(filter, first_stage_value, &cfg);

    /* 把新值写入最近 N 点环形队列，新值到来时覆盖当前最旧值。 */
    optical_composite_k_push(filter, first_stage_value, cfg.window_size);

    /*
     * 窗口未满时没有足够历史做完整 N 点趋势判断。
     * 按已确认方案：直接输出最新一级滤波值，不使用低通延迟启动响应。
     */
    if (filter->k_count < cfg.window_size)
    {
        filter->k_scaled = 0;
        filter->last_output = first_stage_value;

#if (OPTICAL_COMPOSITE_FILTER_RTT_ENABLE != 0U)
        optical_composite_debug_print(
            filter,
            first_stage_value,
            optical_composite_lpf_to_u16(filter->low_pass_scaled),
            first_stage_value,
            mode);
#endif
        return first_stage_value;
    }

    /* 窗口已满，按最近 N 点计算当前最小二乘趋势斜率。 */
    filter->k_scaled =
        optical_composite_k_calculate(filter, cfg.window_size);

    /* 上升和下降都代表动态变化，因此状态判断取 |k|。 */
    abs_k = optical_composite_abs_i32(filter->k_scaled);

    if (filter->fast_mode == 0U)
    {
        /*
         * 当前处于稳定状态：
         * 单次达到进入阈值就立即进入快速状态，不增加连续次数确认。
         */
        if (abs_k >= cfg.k_enter_scaled)
        {
            filter->fast_mode = 1U;
        }
    }
    else
    {
        /*
         * 当前处于快速状态：
         * 单次下降到退出阈值就立即退出快速状态。
         */
        if (abs_k <= cfg.k_exit_scaled)
        {
            filter->fast_mode = 0U;

            /*
             * 无扰切换处理：
             *
             * 快速状态期间，对外输出的是最新一级值；二级低通虽然一直在
             * 后台更新，但 alpha=0.02 时仍可能明显落后于当前信号。
             *
             * 如果退出快速状态后立刻输出这个滞后的低通值，最终输出可能
             * 突然向旧值回跳。因此退出瞬间把低通内部状态同步到当前一级值。
             *
             * 同步后，从下一次 update 开始再以 alpha=0.02 慢速跟随。
             */
            filter->low_pass_scaled =
                (int64_t)first_stage_value *
                OPTICAL_COMPOSITE_FIXED_SCALE;
        }
    }

    /* 将低通内部定点状态转换为最终可用的 uint16_t ADC 值。 */
    low_pass_value =
        optical_composite_lpf_to_u16(filter->low_pass_scaled);

    /*
     * 最终通道选择：
     *   fast_mode=1：动态变化明显，直接输出最新一级值；
     *   fast_mode=0：信号稳定，输出二级低通值。
     */
    if (filter->fast_mode != 0U)
    {
        output = first_stage_value;
    }
    else
    {
        output = low_pass_value;
    }

    filter->last_output = output;

#if (OPTICAL_COMPOSITE_FILTER_RTT_ENABLE != 0U)
    optical_composite_debug_print(
        filter,
        first_stage_value,
        low_pass_value,
        output,
        mode);
#endif

    return output;
}

/* ============================================================================
 * 读取当前 k×1000。
 *
 * 该接口只读状态，不重新计算 K。
 * 窗口未满、实例为空或刚复位时返回 0。
 * ========================================================================== */
int32_t optical_composite_filter_get_k_scaled(
    const optical_composite_filter_t *filter)
{
    if (filter == 0)
    {
        return 0;
    }

    return filter->k_scaled;
}

/* ============================================================================
 * 查询当前快速/稳定状态。
 *
 * 返回：
 *   0U：稳定状态，输出二级低通值；
 *   1U：快速状态，输出最新一级滤波值。
 * ========================================================================== */
uint8_t optical_composite_filter_is_fast(
    const optical_composite_filter_t *filter)
{
    if (filter == 0)
    {
        return 0U;
    }

    return filter->fast_mode;
}
