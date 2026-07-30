#ifndef OPTICAL_COMPOSITE_FILTER_H
#define OPTICAL_COMPOSITE_FILTER_H

#include <stdint.h>

/* ============================================================================
 * 文件：optical_composite_filter.h
 *
 * 功能：
 *   在原有“一级滤波 + DeadBand 死区”之后，再增加一层自适应组合滤波。
 *
 * 设计目标：
 *   1. 信号正在明显上升或下降时，优先保证响应速度；
 *   2. 信号进入稳定区后，使用一阶低通进一步抑制残余抖动；
 *   3. 不使用浮点运算，适合 Cortex-M0+ 等无硬件 FPU 的 MCU；
 *   4. 不改变原版一级滤波和 DeadBand 的行为。
 *
 * 推荐的数据链路：
 *
 *   原始 ADC
 *      ↓
 *   原版一级滤波
 *      ↓
 *   原版 DeadBand
 *      ↓
 *   first_stage_value
 *      ├── 最近 N 点最小二乘拟合，计算趋势斜率 k
 *      └── 始终更新二级一阶低通
 *      ↓
 *   根据 |k| 选择输出：
 *      快速状态：输出 first_stage_value
 *      稳定状态：输出二级低通值
 *
 * 状态切换规则：
 *
 *   当前为稳定状态：
 *      |k| >= K_ENTER  → 立即进入快速状态
 *
 *   当前为快速状态：
 *      |k| <= K_EXIT   → 立即退出快速状态
 *
 *   K_EXIT < |k| < K_ENTER：
 *      保持当前状态，不切换。
 *
 * 这里采用 K_ENTER > K_EXIT 的滞回结构，可以避免斜率在单一阈值附近
 * 小幅波动时，快速状态和稳定状态频繁来回切换。
 *
 * 注意：
 *   本模块的输入必须是“原版 DeadBand 已处理后的一级滤波结果”。
 *   不要把最终组合滤波输出反过来作为原版 DeadBand 的比较基准，
 *   否则二级低通会改变原版死区的行为。
 * ========================================================================== */

/* ============================================================================
 * 1. 总开关
 *
 * 1U：组合滤波默认上电启用。
 * 0U：所有模式完全旁路本模块，直接输出 first_stage_value。
 *
 * 总开关关闭后：
 *   - 不更新最小二乘窗口；
 *   - 不更新二级低通；
 *   - 不执行快速/稳定状态判断；
 *   - 输出行为等价于原版“一级滤波 + DeadBand”。
 * ========================================================================== */
#define OPTICAL_COMPOSITE_FILTER_ENABLE             1U

/* ============================================================================
 * 2. 各模式独立开关
 *
 * 即使总开关为 1U，也可以在这里单独关闭某个工作模式。
 * 被关闭的模式会完全旁路组合滤波。
 *
 * 这样做便于对 MEGA、SUPER、FINE、HSP 分别进行实机对比测试。
 * ========================================================================== */
#define OPTICAL_COMPOSITE_FILTER_ENABLE_MEGA        1U
#define OPTICAL_COMPOSITE_FILTER_ENABLE_SUPER       1U
#define OPTICAL_COMPOSITE_FILTER_ENABLE_FINE        1U
#define OPTICAL_COMPOSITE_FILTER_ENABLE_HSP         1U

/* ============================================================================
 * 3. 最小二乘趋势窗口长度
 *
 * 每次收到一个新的 first_stage_value，就把它写入环形缓冲区，并覆盖
 * 当前最旧的数据。窗口中始终保存“最近 N 个一级滤波值”。
 *
 * 窗口越小：
 *   - 趋势检测更快；
 *   - 对单次波动更敏感；
 *   - k 的抖动可能更大。
 *
 * 窗口越大：
 *   - 趋势判断更平稳；
 *   - 抗偶发波动更强；
 *   - 进入/退出快速状态的响应会变慢。
 *
 * 当前默认值为 10 点。窗口必须至少为 2 点，否则无法计算斜率。
 * ========================================================================== */
#define OPTICAL_COMPOSITE_K_WINDOW_MEGA            10U
#define OPTICAL_COMPOSITE_K_WINDOW_SUPER           10U
#define OPTICAL_COMPOSITE_K_WINDOW_FINE            10U
#define OPTICAL_COMPOSITE_K_WINDOW_HSP             10U

/* ============================================================================
 * 4. 最小二乘斜率阈值
 *
 * 为避免使用 float，斜率统一放大 1000 倍保存：
 *
 *   k_scaled = k × 1000
 *
 * 例如：
 *   k_scaled =  300  → k =  0.300 ADC/次更新
 *   k_scaled = -450  → k = -0.450 ADC/次更新
 *
 * 斜率 k 的单位是：
 *   “每产生一次一级滤波结果，ADC 平均变化多少”。
 *
 * 进入阈值 K_ENTER：
 *   稳定状态下，|k_scaled| >= K_ENTER 时进入快速状态。
 *
 * 退出阈值 K_EXIT：
 *   快速状态下，|k_scaled| <= K_EXIT 时退出快速状态。
 *
 * 为形成有效滞回，正常应满足：
 *   0 <= K_EXIT <= K_ENTER
 *
 * 即使误配置为 K_EXIT > K_ENTER，源文件也会在运行时把退出阈值限制到
 * 不大于进入阈值，避免状态逻辑失效。
 * ========================================================================== */
#define OPTICAL_COMPOSITE_K_ENTER_MEGA             300L
#define OPTICAL_COMPOSITE_K_EXIT_MEGA              200L
#define OPTICAL_COMPOSITE_K_ENTER_SUPER            300L
#define OPTICAL_COMPOSITE_K_EXIT_SUPER             200L
#define OPTICAL_COMPOSITE_K_ENTER_FINE             300L
#define OPTICAL_COMPOSITE_K_EXIT_FINE              200L
#define OPTICAL_COMPOSITE_K_ENTER_HSP              300L
#define OPTICAL_COMPOSITE_K_EXIT_HSP               200L

/* ============================================================================
 * 5. 二级一阶低通系数
 *
 * 一阶低通公式：
 *
 *   y[n] = y[n-1] + alpha × (x[n] - y[n-1])
 *
 * 其中：
 *   x[n]：当前 DeadBand 后的一级滤波值；
 *   y[n]：二级低通内部状态；
 *   alpha = NUM / DEN。
 *
 * 当前默认：
 *   alpha = 2 / 100 = 0.02
 *
 * alpha 越小：
 *   - 输出越稳定；
 *   - 对微小变化抑制越强；
 *   - 稳态跟随越慢。
 *
 * alpha 越大：
 *   - 跟随速度越快；
 *   - 平滑作用越弱。
 *
 * 本模块会在运行时把 alpha_num 限制在 [0, alpha_den] 范围内，
 * 因而有效 alpha 始终位于 [0, 1]。
 * ========================================================================== */
#define OPTICAL_COMPOSITE_LPF_ALPHA_NUM_MEGA         2L
#define OPTICAL_COMPOSITE_LPF_ALPHA_DEN_MEGA       100L
#define OPTICAL_COMPOSITE_LPF_ALPHA_NUM_SUPER        2L
#define OPTICAL_COMPOSITE_LPF_ALPHA_DEN_SUPER      100L
#define OPTICAL_COMPOSITE_LPF_ALPHA_NUM_FINE         2L
#define OPTICAL_COMPOSITE_LPF_ALPHA_DEN_FINE       100L
#define OPTICAL_COMPOSITE_LPF_ALPHA_NUM_HSP          2L
#define OPTICAL_COMPOSITE_LPF_ALPHA_DEN_HSP        100L

/* ============================================================================
 * 6. RTT 调试配置
 *
 * 默认必须关闭，特别是 optical_composite_filter_update() 在 ADC 中断路径
 * 中调用时，RTT printf 会明显增加中断执行时间。
 *
 * 开启后打印内容：
 *   mode      当前模式
 *   f1        DeadBand 后的一级滤波值
 *   kx1000    k × 1000
 *   fast      0=稳定状态，1=快速状态
 *   lpf       当前二级低通整数输出
 *   out       本次最终输出
 *
 * RTT_DIV 用于降频：
 *   10U 表示每 10 次 update 打印一次。
 *
 * 注意：
 *   降频只能减少打印次数，不能消除单次 printf 的耗时。
 *   正式版本建议始终保持 RTT_ENABLE = 0U。
 * ========================================================================== */
#define OPTICAL_COMPOSITE_FILTER_RTT_ENABLE          0U
#define OPTICAL_COMPOSITE_FILTER_RTT_DIV            10U

/* ============================================================================
 * 7. 定点缩放系数
 *
 * 本模块有两处使用 1000 倍定点：
 *
 *   1. k_scaled = k × 1000；
 *   2. low_pass_scaled = 低通实际值 × 1000。
 *
 * 低通内部保留小数部分，避免直接使用整数 ADC 做 alpha=0.02 运算时，
 * 小步进被整数除法过早截断。
 * ========================================================================== */
#define OPTICAL_COMPOSITE_FIXED_SCALE              1000L

/*
 * 仅用于编译期常量比较。
 * 宏参数在展开时可能被求值多次，因此不要传入带自增、自减或函数调用的表达式。
 * 当前所有参数均为编译期常量，不存在重复求值副作用。
 */
#define OPTICAL_COMPOSITE_MAX2(a, b) (((a) > (b)) ? (a) : (b))

/*
 * 环形数组容量取四个模式窗口中的最大值。
 * 运行时只使用当前模式对应的 window_size 个元素。
 */
#define OPTICAL_COMPOSITE_K_WINDOW_CAPACITY \
    OPTICAL_COMPOSITE_MAX2( \
        OPTICAL_COMPOSITE_MAX2(OPTICAL_COMPOSITE_K_WINDOW_MEGA, \
                               OPTICAL_COMPOSITE_K_WINDOW_SUPER), \
        OPTICAL_COMPOSITE_MAX2(OPTICAL_COMPOSITE_K_WINDOW_FINE, \
                               OPTICAL_COMPOSITE_K_WINDOW_HSP))

/* ============================================================================
 * 8. 编译期参数检查
 *
 * 这些检查用于尽早阻止明显错误的参数进入固件。
 * ========================================================================== */

/* 最小二乘至少需要两个点。 */
#if (OPTICAL_COMPOSITE_K_WINDOW_MEGA < 2U) || \
    (OPTICAL_COMPOSITE_K_WINDOW_SUPER < 2U) || \
    (OPTICAL_COMPOSITE_K_WINDOW_FINE < 2U) || \
    (OPTICAL_COMPOSITE_K_WINDOW_HSP < 2U)
#error "Composite filter least-squares window must be at least 2"
#endif

/* 一阶低通分母必须为正，避免除零。 */
#if (OPTICAL_COMPOSITE_LPF_ALPHA_DEN_MEGA <= 0L) || \
    (OPTICAL_COMPOSITE_LPF_ALPHA_DEN_SUPER <= 0L) || \
    (OPTICAL_COMPOSITE_LPF_ALPHA_DEN_FINE <= 0L) || \
    (OPTICAL_COMPOSITE_LPF_ALPHA_DEN_HSP <= 0L)
#error "Composite filter LPF denominator must be positive"
#endif

/* RTT 降频除数不能为 0。即使 RTT 当前关闭，也保持参数合法。 */
#if (OPTICAL_COMPOSITE_FILTER_RTT_DIV == 0U)
#error "OPTICAL_COMPOSITE_FILTER_RTT_DIV must not be zero"
#endif

/* ============================================================================
 * 9. 滤波器运行状态
 *
 * 每个独立数据通道都应拥有自己的一份 optical_composite_filter_t 实例。
 * 当前光纤放大器只有一条最终 ADC 数据链时，通常只需定义一个静态实例。
 * ========================================================================== */
typedef struct
{
    /*
     * 最近 N 个一级滤波值的环形缓冲区。
     * 数组物理顺序不一定等于时间顺序，计算 k 时会从最旧点开始读取。
     */
    uint16_t k_data[OPTICAL_COMPOSITE_K_WINDOW_CAPACITY];

    /*
     * 下一次新数据要写入的位置。
     * 当窗口已经填满时，该位置同时也是“当前最旧数据”的位置，
     * 因为下一次写入会覆盖最旧值。
     */
    uint16_t k_write_index;

    /*
     * 当前窗口内有效数据数量。
     * 未满时从 0 增长到 window_size；满后保持 window_size。
     */
    uint16_t k_count;

    /*
     * 二级低通内部状态，实际值放大 OPTICAL_COMPOSITE_FIXED_SCALE 倍。
     * 使用 int64_t 是为了保证乘法和误差累加具有足够余量。
     */
    int64_t  low_pass_scaled;

    /*
     * 当前最小二乘斜率，k × 1000。
     * 正值表示上升趋势，负值表示下降趋势；状态判断使用其绝对值。
     */
    int32_t  k_scaled;

    /* 最近一次返回给调用方的最终输出，便于调试和状态观察。 */
    uint16_t last_output;

    /* 0=低通尚未初始化；1=已经用第一个有效一级值完成初始化。 */
    uint8_t  low_pass_initialized;

    /* 0=稳定状态，输出低通值；1=快速状态，输出最新一级滤波值。 */
    uint8_t  fast_mode;

    /*
     * 上一次处理的数据模式。
     * 模式变化时必须清空窗口和低通历史，防止不同量程的数据相互污染。
     */
    uint8_t  mode_backup;

#if (OPTICAL_COMPOSITE_FILTER_RTT_ENABLE != 0U)
    /* RTT 降频计数器，只在编译启用 RTT 调试时占用 RAM。 */
    uint16_t rtt_div_count;
#endif
} optical_composite_filter_t;

/* ============================================================================
 * 10. 对外接口
 * ========================================================================== */

/**
 * @brief 初始化组合滤波器。
 *
 * @param filter 滤波器实例地址。
 *
 * @note
 *   实际动作与 optical_composite_filter_reset() 相同。
 *   建议在系统初始化阶段调用一次。
 */
void optical_composite_filter_init(optical_composite_filter_t *filter);

/**
 * @brief 清空组合滤波器全部历史状态。
 *
 * 清除内容包括：
 *   - 最小二乘环形窗口；
 *   - K 值；
 *   - 快速/稳定状态；
 *   - 二级低通状态；
 *   - 最近输出；
 *   - 模式备份。
 *
 * @param filter 滤波器实例地址；传入空指针时函数直接返回。
 *
 * @note
 *   模式切换、一级滤波历史被清空、ATT 改变导致采样基准改变时，
 *   应同步调用本函数，防止旧数据进入新一轮趋势判断。
 */
void optical_composite_filter_reset(optical_composite_filter_t *filter);

/**
 * @brief 输入一个新的一级滤波值，并返回本次组合滤波输出。
 *
 * @param filter            滤波器实例地址。
 * @param first_stage_value 已经经过原版 DeadBand 的一级滤波 ADC 值。
 * @param mode              当前光纤放大器工作模式。
 *
 * @return
 *   - 窗口未满：返回 first_stage_value；
 *   - 快速状态：返回 first_stage_value；
 *   - 稳定状态：返回二级一阶低通值；
 *   - 模块或当前模式关闭：直接返回 first_stage_value；
 *   - filter 为空：直接返回 first_stage_value。
 *
 * @note
 *   每产生一次新的一级滤波结果调用一次，不要仅在数值变化时调用。
 *   即使 DeadBand 使连续多个 first_stage_value 相同，仍要持续调用，
 *   这样二级低通才能继续向稳定值收敛。
 */
uint16_t optical_composite_filter_update(
    optical_composite_filter_t *filter,
    uint16_t first_stage_value,
    uint8_t mode);

/**
 * @brief 读取当前定点斜率。
 *
 * @return k × 1000。例：-350 表示 k=-0.350 ADC/次更新。
 */
int32_t optical_composite_filter_get_k_scaled(
    const optical_composite_filter_t *filter);

/**
 * @brief 查询当前是否处于快速状态。
 *
 * @return 0U=稳定状态；1U=快速状态；空指针返回 0U。
 */
uint8_t optical_composite_filter_is_fast(
    const optical_composite_filter_t *filter);

#endif /* OPTICAL_COMPOSITE_FILTER_H */
