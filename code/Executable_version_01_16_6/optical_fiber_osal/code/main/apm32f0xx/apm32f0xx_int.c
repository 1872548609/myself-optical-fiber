/*!
 * @file        apm32f0xx_int.c
 *
 * @brief       Main Interrupt Service Routines
 *
 * @version     V1.0.0
 *
 * @date        2022-09-29
 *
 * @attention
 *
 *  Copyright (C) 2022 Geehy Semiconductor
 *
 *  You may not use this file except in compliance with the
 *  GEEHY COPYRIGHT NOTICE (GEEHY SOFTWARE PACKAGE LICENSE).
 *
 *  The program is only for reference, which is distributed in the hope
 *  that it will be useful and instructional for customers to develop
 *  their software. Unless required by applicable law or agreed to in
 *  writing, the program is distributed on an "AS IS" BASIS, WITHOUT
 *  ANY WARRANTY OR CONDITIONS OF ANY KIND, either express or implied.
 *  See the GEEHY SOFTWARE PACKAGE LICENSE for the governing permissions
 *  and limitations under the License.
 */

/* Includes */
#include "apm32f0xx_int.h"

/** @addtogroup Examples
  * @brief ADC_POTENTIOMETER examples
  @{
  */

/** @addtogroup ADC_POTENTIOMETER
  @{
  */

/** @defgroup ADC_POTENTIOMETER_INT_Functions INT_Functions
  @{
  */

extern uint32_t iot_systick;

/*!
 * @brief        This function handles NMI exception
 *
 * @param        None
 *
 * @retval       None
 *
 * @note
 */
void NMI_Handler(void)
{
}

/*!
 * @brief        This function handles Hard Fault exception
 *
 * @param        None
 *
 * @retval       None
 *
 * @note
 */
void HardFault_Handler(void)
{
}

/*!
 * @brief        This function handles SVCall exception
 *
 * @param        None
 *
 * @retval       None
 *
 * @note
 */
void SVC_Handler(void)
{
}

/*!
 * @brief        This function handles PendSV_Handler exception
 *
 * @param        None
 *
 * @retval       None
 *
 * @note
 */
void PendSV_Handler(void)
{
}

/*!
 * @brief        This function handles SysTick Handler
 *
 * @param        None
 *
 * @retval       None
 *
 * @note
 */
void SysTick_Handler(void)
{
    iot_systick++;
}

/*!
 * @brief        This function handles TMR15 Handler
 *
 * @param        None
 *
 * @retval       None
 *
 * @note
 */
//void TMR15_IRQHandler(void)
//{
//    hal_tim15_irq_handler();
//}

/*!
 * @brief        This function handles ADC1 interrupt Handler
 *
 * @param        None
 *
 * @retval       None
 *
 * @note
 */
//void ADC1_COMP_IRQHandler(void)
//{
//    
//}

/**@} end of group ADC_POTENTIOMETER_INT_Functions */
/**@} end of group ADC_POTENTIOMETER */
/**@} end of group Examples */
