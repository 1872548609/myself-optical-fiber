/* STA与饱和消除共用的ATT搜索、夹逼及历史恢复。 */

#ifndef IOT_APP_OPTICAL_ATT_ADJUST_H
#define IOT_APP_OPTICAL_ATT_ADJUST_H
#include <stdint.h>

#define IOT_APP_OPTICAL_ADJUST_SOURCE_NONE            0U
#define IOT_APP_OPTICAL_ADJUST_SOURCE_PEAK            1U
#define IOT_APP_OPTICAL_ADJUST_SOURCE_STA             2U
#define OPTICAL_ATT_MIN                  (-40)
#define OPTICAL_ATT_MAX                  100
#define OPTICAL_ATT_SETTLE_TICK              4U
#define OPTICAL_ATT_LUX_SAMPLE_COUNT         3U
#define OPTICAL_ATT_SAMPLE_STABLE_SPAN_MAX   80U
#define OPTICAL_ATT_MATCH_CONFIRM_COUNT      2U
#define OPTICAL_ATT_SATURATION_STEP          8
#define OPTICAL_ATT_COARSE_STEP              4
#define OPTICAL_ATT_MAX_PREDICT_STEP         6
#define OPTICAL_ATT_MAX_EVALUATE_COUNT       100U

typedef enum
{
    OPTICAL_ATT_STATE_IDLE = 0,
    OPTICAL_ATT_STATE_WAIT_SETTLE,
    OPTICAL_ATT_STATE_SAMPLE,
    OPTICAL_ATT_STATE_STA_FINAL_WAIT_SETTLE,
    OPTICAL_ATT_STATE_STA_FINAL_SAMPLE,
} optical_att_search_state_t;

typedef struct
{
    uint8_t running; /* 搜索运行标志 */
    uint8_t mode; /* 启动时的功率模式 */
    uint8_t source; /* 调节来源：STA或饱和消除 */
    optical_att_search_state_t state;
    int8_t current_att; /* 当前硬件ATT */
    int8_t saved_att; /* 启动前ATT，取消时恢复 */
    uint16_t saved_gain_x100; /* 启动前增益，10000为1倍 */
    uint8_t history_valid; /* 历史记录有效 */
    uint8_t history_persist_enable; /* 允许保存历史记录 */
    uint8_t best_valid; /* 最佳点有效 */
    int8_t best_att; /* 最小误差对应ATT */
    uint16_t best_lux; /* 最佳点原始光强 */
    uint16_t best_adc; /* 最佳点配对ADC */
    uint16_t best_error; /* 最佳点绝对误差 */
    uint16_t search_target_lux; /* 硬件搜索目标 */
    uint16_t sta_requested_lux; /* 用户STA目标 */
    uint16_t saturation_lux; /* 饱和保护阈值 */
    uint16_t lux_tolerance; /* 目标容差 */
    uint8_t above_target_valid; /* 高光强侧有效 */
    int8_t above_target_att;
    uint16_t above_target_lux;
    uint8_t below_target_valid; /* 低光强侧有效 */
    int8_t below_target_att;
    uint16_t below_target_lux;
    uint8_t settle_tick; /* 稳定等待计数 */
    uint8_t sample_count; /* 当前采样数 */
    uint16_t lux_samples[OPTICAL_ATT_LUX_SAMPLE_COUNT]; /* 光强样本 */
    uint16_t adc_samples[OPTICAL_ATT_LUX_SAMPLE_COUNT]; /* 配对ADC样本 */
    uint8_t target_match_count; /* 连续命中次数 */
    uint8_t evaluation_count; /* 搜索评估次数 */
    uint8_t sta_final_confirm_count; /* STA最终确认次数 */
    uint16_t sta_final_lux; /* 最终确认光强 */
    uint16_t sta_final_adc; /* 最终确认ADC */

} optical_att_search_t;

extern optical_att_search_t g_att_search;

/* 计算无符号光强绝对差。 */
uint16_t optical_att_abs_diff_u16(uint16_t a, uint16_t b);

/* 限制ATT在自动调节范围内。 */
int8_t optical_att_limit_att(int16_t att);

/* 获取当前模式目标容差。 */
uint16_t optical_att_get_lux_tolerance(void);

/* 计算饱和保护阈值。 */
uint16_t optical_att_get_saturation_lux(void);

/* 获取受饱和保护限制的STA搜索目标。 */
uint16_t optical_att_get_target_lux(void);

/* 返回三个样本中值的索引。 */
uint8_t optical_att_median3_index(uint16_t a, uint16_t b, uint16_t c);

/* 计算三个样本的极差。 */
uint16_t optical_att_span3(uint16_t a, uint16_t b, uint16_t c);

/* 应用搜索ATT并更新等待状态。 */
void optical_att_apply_att(int8_t att);

/* 按饱和、容差及夹逼结果决定下一步。 */
void optical_att_decide(uint16_t fast_lux, uint16_t fast_adc, void (*finish)(void));
extern uint16_t iot_app_optical_raw_trigger_lux;
extern uint16_t iot_app_optical_trigger_lux;
extern uint8_t iot_app_optical_task_id;

/* 推进公共搜索状态机。 */
void optical_att_search_process(void);

/* 恢复搜索前ATT及增益。 */
void optical_att_restore_history(void);

/* 取消公共搜索。 */
void optical_att_cancel(void);
#endif
