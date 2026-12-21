/* 阈值、区域检测及NO/NC物理输出。 */

#include "main.h"
#include "iot_app_optical_output.h"

#define OPTICAL_OUTPUT_ON_COUNT           2U     // 连续2次满足才打开输出
#define OPTICAL_OUTPUT_OFF_COUNT          2U     // 连续2次满足才关闭输出

#define OPTICAL_OUTPUT_HYS_MEGA           120U   // MEGA阈值滞回，单位lux
#define OPTICAL_OUTPUT_HYS_SUPER          50U
#define OPTICAL_OUTPUT_HYS_FINE           30U
#define OPTICAL_OUTPUT_HYS_HSP            30U

/* 快速光强：输出判断使用它 */
uint16_t iot_app_optical_trigger_lux = 0;

/* 各模式输出滞回。 */

/* 获取当前模式输出滞回。 */
static uint16_t optical_get_output_hys_lux(void)
{
    switch (iot_app_data_optical_current_mode)
    {
        case IOT_APP_OPTICAL_MODE_MEGA:
            return OPTICAL_OUTPUT_HYS_MEGA;

        case IOT_APP_OPTICAL_MODE_SUPER:
            return OPTICAL_OUTPUT_HYS_SUPER;

        case IOT_APP_OPTICAL_MODE_FINE:
            return OPTICAL_OUTPUT_HYS_FINE;

        case IOT_APP_OPTICAL_MODE_HIGH_SPEED:
            return OPTICAL_OUTPUT_HYS_HSP;

        default:
            return 50U;
    }
}

//== io输出控制（原版）
/* 当前检测逻辑状态： */
static uint8_t optical_output_logical_state = 0U;

//== io输出控制

/* 将检测状态转换为NO/NC物理输出。
 * 中断测试时只屏蔽NPN引脚操作，逻辑状态和红灯仍正常更新。
 */
static void optical_output_set(uint8_t output_on)
{
    /* 无论本次是正常阈值切换、上电首次同步， */
    optical_output_logical_state = output_on ? 1U : 0U;

    if (output_on)
    {
        if (!iot_app_data_output_mode)
        {
#if !OPTICAL_ADC_ISR_TIME_TEST_ENABLE
            HAL_NPN_OUT_ON();
#endif
            HAL_NIXIETUBE_DISPLAY_SET_RED_LED(1);
        }
        else
        {
#if !OPTICAL_ADC_ISR_TIME_TEST_ENABLE
            HAL_NPN_OUT_OFF();
#endif
            HAL_NIXIETUBE_DISPLAY_SET_RED_LED(0);
        }
    }
    else
    {
        if (!iot_app_data_output_mode)
        {
#if !OPTICAL_ADC_ISR_TIME_TEST_ENABLE
            HAL_NPN_OUT_OFF();
#endif
            HAL_NIXIETUBE_DISPLAY_SET_RED_LED(0);
        }
        else
        {
#if !OPTICAL_ADC_ISR_TIME_TEST_ENABLE
            HAL_NPN_OUT_ON();
#endif
            HAL_NIXIETUBE_DISPLAY_SET_RED_LED(1);
        }
    }
}

/***********************************************************************************************************************
 * @brief  常开常闭模式切换后，立即按当前检测逻辑状态刷新物理输出
 * @note   不重新做阈值判断，不影响滞回、计数和消抖状态。
 ***********************************************************************************************************************/

/* 切换NO/NC后立即刷新输出，不重新检测。 */
void iot_app_optical_output_mode_apply_now(void)
{
    /* 动画未完成时，原程序本来就禁止输出， */
    if (!iot_app_data_animation)
    {
        return;
    }

    /* 使用已经确认过的逻辑状态， */
    optical_output_set(optical_output_logical_state);
}

//== 阈值判断（原版）

/* 根据快速光强、滞回及连续计数更新输出。 */
void optical_output_control_update(void)
{
    uint16_t judge_lux;
    uint16_t hys;
    uint16_t threshold;
    uint16_t low;
    uint16_t high;

    static uint8_t threshold_on_count = 0;
    static uint8_t threshold_off_count = 0;
    static bool threshold_last_flag = false;
    static uint8_t first_check_flag = 1;

    if (!iot_app_data_animation)    //== 动画完成标志初始化完成，动画未完成不允许输出
    {
        threshold_on_count = 0;
        threshold_off_count = 0;
        return;
    }

    judge_lux = iot_app_optical_trigger_lux;
    hys = optical_get_output_hys_lux();

    //== 第一次进入时，同步当前状态，避免刚上电误计数。
    if (first_check_flag)
    {
        first_check_flag = 0;

        if (iot_app_display_stg_fun_dtec_flag)
        {
            low = iot_app_display_area_detection_low_value;
            high = iot_app_display_area_detection_high_value;

            if ((judge_lux > low) && (judge_lux < high))
            {
                threshold_last_flag = true;
            }
            else
            {
                threshold_last_flag = false;
            }
        }
        else
        {
            threshold = iot_app_data_optical_lux_threshold_value;

            if (judge_lux > threshold)
            {
                threshold_last_flag = true;
            }
            else
            {
                threshold_last_flag = false;
            }
        }

        /* 上电首次获得有效判断后： */
        optical_output_set(threshold_last_flag ? 1U : 0U);

        threshold_on_count  = 0U;
        threshold_off_count = 0U;

        return;
    }

    if (iot_app_display_stg_fun_dtec_flag)
    {
        /* 区间检测模式： */
        low = iot_app_display_area_detection_low_value;
        high = iot_app_display_area_detection_high_value;

        if (!threshold_last_flag)
        {
            uint16_t on_low;
            uint16_t on_high;

            on_low = low + hys;

            if (high > hys)
            {
                on_high = high - hys;
            }
            else
            {
                on_high = high;
            }

            if ((judge_lux > on_low) && (judge_lux < on_high))
            {
                threshold_off_count = 0;

                if (threshold_on_count < 255)
                {
                    threshold_on_count++;
                }

                if (threshold_on_count >= OPTICAL_OUTPUT_ON_COUNT)
                {
                    if (iot_app_data_stg_disp_acct_flag)
                    {
                        if (!(++iot_app_data_optical_stg_disp_acct_count % 10000))
                        {
                            iot_app_data_optical_stg_disp_acct_count = 1;
                        }
                    }

                    optical_output_set(1);
                    threshold_last_flag = true;
                    threshold_on_count = 0;
                }
            }
            else
            {
                threshold_on_count = 0;
            }
        }
        else
        {
            uint8_t out_of_area = 0;

            if (judge_lux + hys < low)
            {
                out_of_area = 1;
            }

            if (judge_lux > high + hys)
            {
                out_of_area = 1;
            }

            if (out_of_area)
            {
                threshold_on_count = 0;

                if (threshold_off_count < 255)
                {
                    threshold_off_count++;
                }

                if (threshold_off_count >= OPTICAL_OUTPUT_OFF_COUNT)
                {
                    optical_output_set(0);
                    threshold_last_flag = false;
                    threshold_off_count = 0;
                }
            }
            else
            {
                threshold_off_count = 0;
            }
        }
    }
    else
    {
        /* 单阈值模式： */
        threshold = iot_app_data_optical_lux_threshold_value;

        if (!threshold_last_flag)
        {
            if (judge_lux > threshold + hys)
            {
                threshold_off_count = 0;

                if (threshold_on_count < 255)
                {
                    threshold_on_count++;
                }

                if (threshold_on_count >= OPTICAL_OUTPUT_ON_COUNT)
                {
                    if (iot_app_data_stg_disp_acct_flag)
                    {
                        if (!(++iot_app_data_optical_stg_disp_acct_count % 10000))
                        {
                            iot_app_data_optical_stg_disp_acct_count = 1;
                        }
                    }

                    optical_output_set(1);
                    threshold_last_flag = true;
                    threshold_on_count = 0;
                }
            }
            else
            {
                threshold_on_count = 0;
            }
        }
        else
        {
            if (judge_lux + hys < threshold)
            {
                threshold_on_count = 0;

                if (threshold_off_count < 255)
                {
                    threshold_off_count++;
                }

                if (threshold_off_count >= OPTICAL_OUTPUT_OFF_COUNT)
                {
                    optical_output_set(0);
                    threshold_last_flag = false;
                    threshold_off_count = 0;
                }
            }
            else
            {
                threshold_off_count = 0;
            }
        }
    }
}

