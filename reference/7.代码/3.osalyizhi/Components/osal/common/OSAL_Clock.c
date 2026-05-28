/******************************************************************************
  Filename:       OSAL_Clock.c
  Revised:        $Date: 2012-03-02 15:52:01 -0800 (Fri, 02 Mar 2012) $
  Revision:       $Revision: 29608 $

  Description:    OSAL Clock definition and manipulation functions.

  Copyright 2008-2012 Texas Instruments Incorporated. All rights reserved.

  IMPORTANT: Your use of this Software is limited to those specific rights
  granted under the terms of a software license agreement between the user
  who downloaded the software, his/her employer (which must be your employer)
  and Texas Instruments Incorporated (the "License"). You may not use this
  Software unless you agree to abide by the terms of the License. The License
  limits your use, and you acknowledge, that the Software may not be modified,
  copied or distributed unless embedded on a Texas Instruments microcontroller
  or used solely and exclusively in conjunction with a Texas Instruments radio
  frequency transceiver, which is integrated into your product. Other than for
  the foregoing purpose, you may not use, reproduce, copy, prepare derivative
  works of, modify, distribute, perform, display or sell this Software and/or
  its documentation for any purpose.

  YOU FURTHER ACKNOWLEDGE AND AGREE THAT THE SOFTWARE AND DOCUMENTATION ARE
  PROVIDED 揂S IS?WITHOUT WARRANTY OF ANY KIND, EITHER EXPRESS OR IMPLIED,
  INCLUDING WITHOUT LIMITATION, ANY WARRANTY OF MERCHANTABILITY, TITLE,
  NON-INFRINGEMENT AND FITNESS FOR A PARTICULAR PURPOSE. IN NO EVENT SHALL
  TEXAS INSTRUMENTS OR ITS LICENSORS BE LIABLE OR OBLIGATED UNDER CONTRACT,
  NEGLIGENCE, STRICT LIABILITY, CONTRIBUTION, BREACH OF WARRANTY, OR OTHER
  LEGAL EQUITABLE THEORY ANY DIRECT OR INDIRECT DAMAGES OR EXPENSES
  INCLUDING BUT NOT LIMITED TO ANY INCIDENTAL, SPECIAL, INDIRECT, PUNITIVE
  OR CONSEQUENTIAL DAMAGES, LOST PROFITS OR LOST DATA, COST OF PROCUREMENT
  OF SUBSTITUTE GOODS, TECHNOLOGY, SERVICES, OR ANY CLAIMS BY THIRD PARTIES
  (INCLUDING BUT NOT LIMITED TO ANY DEFENSE THEREOF), OR OTHER SIMILAR COSTS.

  Should you have any questions regarding your right to use this Software,
  contact Texas Instruments Incorporated at www.TI.com.
******************************************************************************/

/*********************************************************************
 * INCLUDES
 */

// 包含通用定义头文件
#include "comdef.h"
// 包含硬件抽象层头文件
#include "OnBoard.h"
// 包含操作系统抽象层头文件
#include "OSAL.h"
// 包含时钟管理模块头文件
#include "OSAL_Clock.h"
#include "superhead.h"

/*********************************************************************
 * MACROS
 */

// 根据是否为闰年返回一年天数（365或366）
#define YearLength(yr) ((uint16)(IsLeapYear(yr) ? 366 : 365)) 

/*********************************************************************
 * CONSTANTS
 */

// UTC起始年份定义为2000年
#define BEGYEAR  2000      // UTC起始年份
// 定义一天的秒数（24*60*60=86400）
#define DAY      86400UL   // 一天的秒数（24*60*60）

/*********************************************************************
 * TYPEDEFS
 */
// 类型定义部分（当前为空）

/*********************************************************************
 * GLOBAL VARIABLES
 */
// 全局变量部分（当前为空）

/*********************************************************************
 * EXTERNAL VARIABLES
 */
// 外部变量部分（当前为空）

/*********************************************************************
 * EXTERNAL FUNCTIONS
 */
// 声明外部函数，用于获取MAC层高精度定时器的当前计数值（320μs间隔）
extern uint32 macMcuPrecisionCount(void); 

// 针对特定MCU（如CC2530）的硬件优化除法函数
#if (defined HAL_MCU_CC2430) || (defined HAL_MCU_CC2530) || (defined HAL_MCU_CC2533)
  /* 
   * 该函数用于将31位被除数除以16位除数，返回16位商和16位余数的打包结果
   * 参数：
   *   dividend - 31位被除数
   *   divisor - 16位除数
   * 返回：
   *   高16位是商，低16位是余数
   */
 // extern __near_func uint32 osalMcuDivide31By16To16( uint32 dividend, uint16 divisor );

  // 定义宏：将320μs ticks转换为毫秒并处理余数（使用硬件优化除法）
  #define CONVERT_320US_TO_MS_ELAPSED_REMAINDER( x, y, z ) st( \
    /* 调用硬件优化除法函数，x存储商(MSW)和余数(LSW) */ \
    x = osalMcuDivide31By16To16( x, 25 );                      \
    /* 将商(高16位)加到y（毫秒计数） */ \
    y += (x >> 16);                                            \
    /* 将余数(低16位)存入z */ \
    z = (uint16)(x & 0x0FFFF);                                 \
  )

#else /* 其他MCU使用标准除法 */
  // 定义宏：将320μs ticks转换为毫秒并处理余数（使用标准除法）
  #define CONVERT_320US_TO_MS_ELAPSED_REMAINDER( x, y, z ) st( \
    /* 标准除法计算毫秒数 */ \
    y += x / 25;                                               \
    /* 标准取模计算余数 */ \
    z = x % 25;                                                \
  )
#endif

/*********************************************************************
 * LOCAL VARIABLES
 */
/*
 * 静态变量定义：
 * previousMacTimerTick：记录上一次的定时器计数值
 * remUsTicks：存储320μs ticks转换后的余数（用于精确毫秒计算）
 * timeMSec：当前毫秒计数（未满1秒时暂存）
 * OSAL_timeSeconds：全局UTC时间（秒级）
 */
static uint32 previousMacTimerTick = 0;
static uint16 remUsTicks = 0;
static uint16 timeMSec = 0;
// 2000年1月1日0时0分0秒以来的UTC时间（秒）
UTCTime OSAL_timeSeconds = 0;

/*********************************************************************
 * LOCAL FUNCTION PROTOTYPES
 */
// 声明静态函数：计算指定年份和月份的天数
static uint8 monthLength( uint8 lpyr, uint8 mon );
// 声明静态函数：更新OSAL时钟
static void osalClockUpdate( uint16 elapsedMSec );

/*********************************************************************
 * FUNCTIONS
 *********************************************************************/

/*********************************************************************
 * @fn      osalTimeUpdate
 *
 * @brief   使用MAC退避定时器的自由运行计数（320μs间隔），将tick计数转换为毫秒，
 *          并更新OSAL时钟和定时器。应在后台调用，而非中断中。
 *
 * @param   无
 *
 * @return  无
 */
void osalTimeUpdate( void )
{
  // 保存中断状态
  halIntState_t intState;
  // 临时变量
  uint32 tmp;
  // 存储320μs ticks数
  uint32 ticks320us;
  // 存储转换后的毫秒数
  uint16 elapsedMSec = 0;

  // 进入临界区（禁用中断）
  HAL_ENTER_CRITICAL_SECTION(intState);
  // 获取MAC高精度定时器的当前计数值
  tmp = macMcuPrecisionCount();
  // 退出临界区（恢复中断）
  HAL_EXIT_CRITICAL_SECTION(intState);
  
  // 检查定时器计数是否变化
  if ( tmp != previousMacTimerTick )
  {
    // 计算自上次以来的ticks数（处理32位回绕）
    ticks320us = (tmp - previousMacTimerTick) & 0xffffffffu;

    // 保存当前ticks值供下次使用
    previousMacTimerTick = tmp;
    
    // 合并新ticks和剩余余数ticks（*8是因为每次处理320μs，1ms=3.125*320μs）
    tmp = (ticks320us * 8) + remUsTicks;

    // 将320μs ticks转换为毫秒和余数（使用前面定义的宏）
    CONVERT_320US_TO_MS_ELAPSED_REMAINDER( tmp, elapsedMSec, remUsTicks );

    // 如果有毫秒时间变化，更新OSAL时钟和定时器
    if ( elapsedMSec )
    {
      osalClockUpdate( elapsedMSec );
      osalTimerUpdate( elapsedMSec );
    }
  }
}

/*********************************************************************
 * @fn      osalClockUpdate
 *
 * @brief   用经过的毫秒数更新OSAL时钟
 *
 * @param   elapsedMSec - 经过的毫秒数
 *
 * @return  无
 */
static void osalClockUpdate( uint16 elapsedMSec )
{
  // 将毫秒数加到毫秒计数器
  timeMSec += elapsedMSec;

  // 如果满1秒，更新秒级时钟并保留剩余毫秒
  if ( timeMSec >= 1000 )
  {
    OSAL_timeSeconds += timeMSec / 1000;  // 增加整秒数
    timeMSec = timeMSec % 1000;          // 保留剩余毫秒
  }
}

/*********************************************************************
 * @fn      osal_setClock
 *
 * @brief   设置新的时间（仅设置秒部分，不影响毫秒计数器）
 *
 * @param   newTime - 自2000年1月1日0时0分0秒以来的秒数
 *
 * @return  无
 */
void osal_setClock( UTCTime newTime )
{
  OSAL_timeSeconds = newTime;
}

/*********************************************************************
 * @fn      osal_getClock
 *
 * @brief   获取当前时间（仅返回秒部分）
 *
 * @param   无
 *
 * @return  自2000年1月1日0时0分0秒以来的秒数
 */
UTCTime osal_getClock( void )
{
  return ( OSAL_timeSeconds );
}

/*********************************************************************
 * @fn      osal_ConvertUTCTime
 *
 * @brief   将UTCTime转换为UTCTimeStruct（分解为年月日时分秒）
 *
 * @param   tm - 指向时间结构体的指针
 * @param   secTime - 自2000年1月1日0时0分0秒以来的秒数
 *
 * @return  无
 */
void osal_ConvertUTCTime( UTCTimeStruct *tm, UTCTime secTime )
{
  // 计算当天的时间（时、分、秒）
  {
    // 计算当天已过去的秒数
    uint32 day = secTime % DAY;
    tm->seconds = day % 60UL;        // 秒
    tm->minutes = (day % 3600UL) / 60UL; // 分
    tm->hour = day / 3600UL;         // 时
  }

  // 计算日期（年、月、日）
  {
    // 计算总天数（去掉当天）
    uint16 numDays = secTime / DAY;
    // 初始化年份为起始年
    tm->year = BEGYEAR;
    // 减去每年的天数，直到找到当前年份
    while ( numDays >= YearLength( tm->year ) )
    {
      numDays -= YearLength( tm->year );
      tm->year++;
    }

    // 初始化月份为0（1月）
    tm->month = 0;
    // 减去每月的天数，直到找到当前月份
    while ( numDays >= monthLength( IsLeapYear( tm->year ), tm->month ) )
    {
      numDays -= monthLength( IsLeapYear( tm->year ), tm->month );
      tm->month++;
    }

    // 剩余的天数就是当月日期
    tm->day = numDays;
  }
}

/*********************************************************************
 * @fn      monthLength
 *
 * @brief   计算指定年份和月份的天数
 *
 * @param   lpyr - 1表示闰年，0表示非闰年
 * @param   mon - 月份（0-11表示1-12月）
 *
 * @return  该月的天数
 */
static uint8 monthLength( uint8 lpyr, uint8 mon )
{
  // 默认设为31天
  uint8 days = 31;

  // 如果是2月（mon==1）
  if ( mon == 1 ) // feb
  {
    // 闰年2月有29天，否则28天
    days = ( 28 + lpyr );
  }
  else
  {
    // 7月及以后月份需要调整（原数组从0开始）
    if ( mon > 6 ) // aug-dec
    {
      mon--;
    }

    // 单数月（除8月外）有30天
    if ( mon & 1 )
    {
      days = 30;
    }
  }

  return ( days );
}

/*********************************************************************
 * @fn      osal_ConvertUTCSecs
 *
 * @brief   将UTCTimeStruct转换为UTCTime（自2000年以来的秒数）
 *
 * @param   tm - 指向时间结构体的指针
 *
 * @return  自2000年1月1日0时0分0秒以来的秒数
 */
UTCTime osal_ConvertUTCSecs( UTCTimeStruct *tm )
{
  uint32 seconds;

  /* 计算当天已过去的秒数 */
  seconds = (((tm->hour * 60UL) + tm->minutes) * 60UL) + tm->seconds;

  /* 计算完整天数对应的秒数 */
  {
    /* 从当前月的天数开始 */
    uint16 days = tm->day;

    /* 加上之前各月的天数 */
    {
      int8 month = tm->month;
      while ( --month >= 0 )
      {
        days += monthLength( IsLeapYear( tm->year ), month );
      }
    }

    /* 加上之前各年的天数 */
    {
      uint16 year = tm->year;
      while ( --year >= BEGYEAR )
      {
        days += YearLength( year );
      }
    }

    /* 将总天数转换为秒并加到之前计算的秒数上 */
    seconds += (days * DAY);
  }

  return ( seconds );
}
