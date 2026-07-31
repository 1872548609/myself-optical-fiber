#ifndef OPTICAL_COMPOSITE_FILTER_H
#define OPTICAL_COMPOSITE_FILTER_H

#include <stdint.h>

/* =====================================================================
 * 自适应组合滤波器
 *
 * 输入：已经完成原版一级滤波和 DeadBand 的 ADC 值。
 *
 * 动态状态：|k| >= 进入阈值，直接输出最新一级滤波值。
 * 稳定状态：|k| <= 退出阈值，输出一阶低通结果。
 * 滞回区间：保持当前状态。
 *
 * 斜率、阈值和低通内部状态全部使用定点整数，不使用 float。
 * ===================================================================== */

/* 总开关：1=上电启用组合滤波；0=所有模式恢复原版输出。 */
#define OPTICAL_COMPOSITE_FILTER_ENABLE             1U

/* 各模式独立开关。 */
#define OPTICAL_COMPOSITE_FILTER_ENABLE_MEGA        0U
#define OPTICAL_COMPOSITE_FILTER_ENABLE_SUPER       0U
#define OPTICAL_COMPOSITE_FILTER_ENABLE_FINE        0U
#define OPTICAL_COMPOSITE_FILTER_ENABLE_HSP         0U

/* 各模式最近 N 个一级滤波值参与最小二乘拟合。 */
#define OPTICAL_COMPOSITE_K_WINDOW_MEGA            10U
#define OPTICAL_COMPOSITE_K_WINDOW_SUPER           10U
#define OPTICAL_COMPOSITE_K_WINDOW_FINE            10U
#define OPTICAL_COMPOSITE_K_WINDOW_HSP             10U

/*
 * K 阈值放大 1000 倍：
 * 300 表示 0.300 ADC/次更新；200 表示 0.200 ADC/次更新。
 */
#define OPTICAL_COMPOSITE_K_ENTER_MEGA             900L
#define OPTICAL_COMPOSITE_K_EXIT_MEGA              300L
#define OPTICAL_COMPOSITE_K_ENTER_SUPER            900L
#define OPTICAL_COMPOSITE_K_EXIT_SUPER             300L
#define OPTICAL_COMPOSITE_K_ENTER_FINE             900L
#define OPTICAL_COMPOSITE_K_EXIT_FINE              300L
#define OPTICAL_COMPOSITE_K_ENTER_HSP              900L
#define OPTICAL_COMPOSITE_K_EXIT_HSP               300L

/*
 * 各模式二级一阶低通系数 alpha = NUM / DEN。
 * 默认 2/100 = 0.02。
 */
#define OPTICAL_COMPOSITE_LPF_ALPHA_NUM_MEGA         2L
#define OPTICAL_COMPOSITE_LPF_ALPHA_DEN_MEGA       100L
#define OPTICAL_COMPOSITE_LPF_ALPHA_NUM_SUPER        2L
#define OPTICAL_COMPOSITE_LPF_ALPHA_DEN_SUPER      100L
#define OPTICAL_COMPOSITE_LPF_ALPHA_NUM_FINE         2L
#define OPTICAL_COMPOSITE_LPF_ALPHA_DEN_FINE       100L
#define OPTICAL_COMPOSITE_LPF_ALPHA_NUM_HSP          2L
#define OPTICAL_COMPOSITE_LPF_ALPHA_DEN_HSP        100L

/*
 * 快速模式退出到稳定模式时，是否把二级低通状态同步为当前一级值。
 *
 * 1U：启用同步。
 *     优点：切回稳定通道时不会跳回滞后的二级低通值。
 *     缺点：每次快速 -> 稳定切换都会覆盖二级低通历史；
 *           当 K 在进入/退出阈值附近反复切换时，低通累计容易反复失效。
 *
 * 0U：关闭同步，推荐用于保留二级低通连续历史。
 *     二级低通在快速模式期间仍会后台持续更新，退出快速模式时直接使用
 *     已累计的低通结果。代价是 alpha 较小时，切回稳定通道可能出现一定回差。
 */
#define OPTICAL_COMPOSITE_LPF_SYNC_ON_FAST_EXIT      0U

/* RTT 调试：默认关闭；开启后每 DIV 次更新打印一次。 */
#define OPTICAL_COMPOSITE_FILTER_RTT_ENABLE          0U
#define OPTICAL_COMPOSITE_FILTER_RTT_DIV            10U

/* 低通便于算小数的放大 */
#define OPTICAL_COMPOSITE_FIXED_SCALE              1000L

#define OPTICAL_COMPOSITE_MAX2(a, b) (((a) > (b)) ? (a) : (b))

#define OPTICAL_COMPOSITE_K_WINDOW_CAPACITY \
    OPTICAL_COMPOSITE_MAX2( \
        OPTICAL_COMPOSITE_MAX2(OPTICAL_COMPOSITE_K_WINDOW_MEGA, \
                               OPTICAL_COMPOSITE_K_WINDOW_SUPER), \
        OPTICAL_COMPOSITE_MAX2(OPTICAL_COMPOSITE_K_WINDOW_FINE, \
                               OPTICAL_COMPOSITE_K_WINDOW_HSP))

#if (OPTICAL_COMPOSITE_K_WINDOW_MEGA < 2U) || \
    (OPTICAL_COMPOSITE_K_WINDOW_SUPER < 2U) || \
    (OPTICAL_COMPOSITE_K_WINDOW_FINE < 2U) || \
    (OPTICAL_COMPOSITE_K_WINDOW_HSP < 2U)
#error "Composite filter least-squares window must be at least 2"
#endif

#if (OPTICAL_COMPOSITE_LPF_ALPHA_DEN_MEGA <= 0L) || \
    (OPTICAL_COMPOSITE_LPF_ALPHA_DEN_SUPER <= 0L) || \
    (OPTICAL_COMPOSITE_LPF_ALPHA_DEN_FINE <= 0L) || \
    (OPTICAL_COMPOSITE_LPF_ALPHA_DEN_HSP <= 0L)
#error "Composite filter LPF denominator must be positive"
#endif

#if (OPTICAL_COMPOSITE_FILTER_RTT_DIV == 0U)
#error "OPTICAL_COMPOSITE_FILTER_RTT_DIV must not be zero"
#endif

typedef struct
{
    uint16_t k_data[OPTICAL_COMPOSITE_K_WINDOW_CAPACITY];
    uint16_t k_write_index;
    uint16_t k_count;

    int64_t  low_pass_scaled;
    int32_t  k_scaled;

    uint16_t last_output;
    uint8_t  low_pass_initialized;
    uint8_t  fast_mode;
    uint8_t  mode_backup;

#if (OPTICAL_COMPOSITE_FILTER_RTT_ENABLE != 0U)
    uint16_t rtt_div_count;
#endif
} optical_composite_filter_t;

void optical_composite_filter_init(optical_composite_filter_t *filter);
void optical_composite_filter_reset(optical_composite_filter_t *filter);

uint16_t optical_composite_filter_update(
    optical_composite_filter_t *filter,
    uint16_t first_stage_value,
    uint8_t mode);

int32_t optical_composite_filter_get_k_scaled(
    const optical_composite_filter_t *filter);

uint8_t optical_composite_filter_is_fast(
    const optical_composite_filter_t *filter);

#endif /* OPTICAL_COMPOSITE_FILTER_H */
