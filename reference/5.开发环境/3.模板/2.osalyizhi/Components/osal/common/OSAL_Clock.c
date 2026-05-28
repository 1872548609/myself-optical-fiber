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
  PROVIDED “AS IS” WITHOUT WARRANTY OF ANY KIND, EITHER EXPRESS OR IMPLIED,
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

// °üº¬Í¨ÓÃ¶¨ÒåÍ·ÎÄ¼ş
#include "comdef.h"
// °üº¬Ó²¼ş³éÏó²ãÍ·ÎÄ¼ş
//#include "OnBoard.h"
// °üº¬²Ù×÷ÏµÍ³³éÏó²ãÍ·ÎÄ¼ş
#include "OSAL.h"
// °üº¬Ê±ÖÓ¹ÜÀíÄ£¿éÍ·ÎÄ¼ş
#include "OSAL_Clock.h"

/*********************************************************************
 * MACROS
 */

// ¸ù¾İÊÇ·ñÎªÈòÄê·µ»ØÒ»ÄêÌìÊı£¨365»ò366£©
#define YearLength(yr) ((uint16)(IsLeapYear(yr) ? 366 : 365)) 

/*********************************************************************
 * CONSTANTS
 */

// UTCÆğÊ¼Äê·İ¶¨ÒåÎª2000Äê
#define BEGYEAR  2000      // UTCÆğÊ¼Äê·İ
// ¶¨ÒåÒ»ÌìµÄÃëÊı£¨24*60*60=86400£©
#define DAY      86400UL   // Ò»ÌìµÄÃëÊı£¨24*60*60£©

/*********************************************************************
 * TYPEDEFS
 */
// ÀàĞÍ¶¨Òå²¿·Ö£¨µ±Ç°Îª¿Õ£©

/*********************************************************************
 * GLOBAL VARIABLES
 */
// È«¾Ö±äÁ¿²¿·Ö£¨µ±Ç°Îª¿Õ£©

/*********************************************************************
 * EXTERNAL VARIABLES
 */
// Íâ²¿±äÁ¿²¿·Ö£¨µ±Ç°Îª¿Õ£©

/*********************************************************************
 * EXTERNAL FUNCTIONS
 */
// ÉùÃ÷Íâ²¿º¯Êı£¬ÓÃÓÚ»ñÈ¡MAC²ã¸ß¾«¶È¶¨Ê±Æ÷µÄµ±Ç°¼ÆÊıÖµ£¨320¦Ìs¼ä¸ô£©
extern uint32 macMcuPrecisionCount(void); 

// Õë¶ÔÌØ¶¨MCU£¨ÈçCC2530£©µÄÓ²¼şÓÅ»¯³ı·¨º¯Êı
#if (defined HAL_MCU_CC2430) || (defined HAL_MCU_CC2530) || (defined HAL_MCU_CC2533)
  /* 
   * ¸Ãº¯ÊıÓÃÓÚ½«31Î»±»³ıÊı³ıÒÔ16Î»³ıÊı£¬·µ»Ø16Î»ÉÌºÍ16Î»ÓàÊıµÄ´ò°ü½á¹û
   * ²ÎÊı£º
   *   dividend - 31Î»±»³ıÊı
   *   divisor - 16Î»³ıÊı
   * ·µ»Ø£º
   *   ¸ß16Î»ÊÇÉÌ£¬µÍ16Î»ÊÇÓàÊı
   */
  extern __near_func uint32 osalMcuDivide31By16To16( uint32 dividend, uint16 divisor );

  // ¶¨Òåºê£º½«320¦Ìs ticks×ª»»ÎªºÁÃë²¢´¦ÀíÓàÊı£¨Ê¹ÓÃÓ²¼şÓÅ»¯³ı·¨£©
  #define CONVERT_320US_TO_MS_ELAPSED_REMAINDER( x, y, z ) st( \
    /* µ÷ÓÃÓ²¼şÓÅ»¯³ı·¨º¯Êı£¬x´æ´¢ÉÌ(MSW)ºÍÓàÊı(LSW) */ \
    x = osalMcuDivide31By16To16( x, 25 );                      \
    /* ½«ÉÌ(¸ß16Î»)¼Óµ½y£¨ºÁÃë¼ÆÊı£© */ \
    y += (x >> 16);                                            \
    /* ½«ÓàÊı(µÍ16Î»)´æÈëz */ \
    z = (uint16)(x & 0x0FFFF);                                 \
  )

#else /* ÆäËûMCUÊ¹ÓÃ±ê×¼³ı·¨ */
  // ¶¨Òåºê£º½«320¦Ìs ticks×ª»»ÎªºÁÃë²¢´¦ÀíÓàÊı£¨Ê¹ÓÃ±ê×¼³ı·¨£©
  #define CONVERT_320US_TO_MS_ELAPSED_REMAINDER( x, y, z ) st( \
    /* ±ê×¼³ı·¨¼ÆËãºÁÃëÊı */ \
    y += x / 25;                                               \
    /* ±ê×¼È¡Ä£¼ÆËãÓàÊı */ \
    z = x % 25;                                                \
  )
#endif

/*********************************************************************
 * LOCAL VARIABLES
 */
/*
 * ¾²Ì¬±äÁ¿¶¨Òå£º
 * previousMacTimerTick£º¼ÇÂ¼ÉÏÒ»´ÎµÄ¶¨Ê±Æ÷¼ÆÊıÖµ
 * remUsTicks£º´æ´¢320¦Ìs ticks×ª»»ºóµÄÓàÊı£¨ÓÃÓÚ¾«È·ºÁÃë¼ÆËã£©
 * timeMSec£ºµ±Ç°ºÁÃë¼ÆÊı£¨Î´Âú1ÃëÊ±Ôİ´æ£©
 * OSAL_timeSeconds£ºÈ«¾ÖUTCÊ±¼ä£¨Ãë¼¶£©
 */
static uint32 previousMacTimerTick = 0;
static uint16 remUsTicks = 0;
static uint16 timeMSec = 0;
// 2000Äê1ÔÂ1ÈÕ0Ê±0·Ö0ÃëÒÔÀ´µÄUTCÊ±¼ä£¨Ãë£©
UTCTime OSAL_timeSeconds = 0;

/*********************************************************************
 * LOCAL FUNCTION PROTOTYPES
 */
// ÉùÃ÷¾²Ì¬º¯Êı£º¼ÆËãÖ¸¶¨Äê·İºÍÔÂ·İµÄÌìÊı
static uint8 monthLength( uint8 lpyr, uint8 mon );
// ÉùÃ÷¾²Ì¬º¯Êı£º¸üĞÂOSALÊ±ÖÓ
static void osalClockUpdate( uint16 elapsedMSec );

/*********************************************************************
 * FUNCTIONS
 *********************************************************************/

/*********************************************************************
 * @fn      osalTimeUpdate
 *
 * @brief   Ê¹ÓÃMACÍË±Ü¶¨Ê±Æ÷µÄ×ÔÓÉÔËĞĞ¼ÆÊı£¨320¦Ìs¼ä¸ô£©£¬½«tick¼ÆÊı×ª»»ÎªºÁÃë£¬
 *          ²¢¸üĞÂOSALÊ±ÖÓºÍ¶¨Ê±Æ÷¡£Ó¦ÔÚºóÌ¨µ÷ÓÃ£¬¶ø·ÇÖĞ¶ÏÖĞ¡£
 *
 * @param   ÎŞ
 *
 * @return  ÎŞ
 */
void osalTimeUpdate( void )
{
  // ±£´æÖĞ¶Ï×´Ì¬
  halIntState_t intState;
  // ÁÙÊ±±äÁ¿
  uint32 tmp;
  // ´æ´¢320¦Ìs ticksÊı
  uint32 ticks320us;
  // ´æ´¢×ª»»ºóµÄºÁÃëÊı
  uint16 elapsedMSec = 0;

  // ½øÈëÁÙ½çÇø£¨½ûÓÃÖĞ¶Ï£©
  HAL_ENTER_CRITICAL_SECTION(intState);
  // »ñÈ¡MAC¸ß¾«¶È¶¨Ê±Æ÷µÄµ±Ç°¼ÆÊıÖµ
  tmp = macMcuPrecisionCount();
  // ÍË³öÁÙ½çÇø£¨»Ö¸´ÖĞ¶Ï£©
  HAL_EXIT_CRITICAL_SECTION(intState);
  
  // ¼ì²é¶¨Ê±Æ÷¼ÆÊıÊÇ·ñ±ä»¯
  if ( tmp != previousMacTimerTick )
  {
    // ¼ÆËã×ÔÉÏ´ÎÒÔÀ´µÄticksÊı£¨´¦Àí32Î»»ØÈÆ£©
    ticks320us = (tmp - previousMacTimerTick) & 0xffffffffu;

    // ±£´æµ±Ç°ticksÖµ¹©ÏÂ´ÎÊ¹ÓÃ
    previousMacTimerTick = tmp;
    
    // ºÏ²¢ĞÂticksºÍÊ£ÓàÓàÊıticks£¨*8ÊÇÒòÎªÃ¿´Î´¦Àí320¦Ìs£¬1ms=3.125*320¦Ìs£©
    tmp = (ticks320us * 8) + remUsTicks;

    // ½«320¦Ìs ticks×ª»»ÎªºÁÃëºÍÓàÊı£¨Ê¹ÓÃÇ°Ãæ¶¨ÒåµÄºê£©
    CONVERT_320US_TO_MS_ELAPSED_REMAINDER( tmp, elapsedMSec, remUsTicks );

    // Èç¹ûÓĞºÁÃëÊ±¼ä±ä»¯£¬¸üĞÂOSALÊ±ÖÓºÍ¶¨Ê±Æ÷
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
 * @brief   ÓÃ¾­¹ıµÄºÁÃëÊı¸üĞÂOSALÊ±ÖÓ
 *
 * @param   elapsedMSec - ¾­¹ıµÄºÁÃëÊı
 *
 * @return  ÎŞ
 */
static void osalClockUpdate( uint16 elapsedMSec )
{
  // ½«ºÁÃëÊı¼Óµ½ºÁÃë¼ÆÊıÆ÷
  timeMSec += elapsedMSec;

  // Èç¹ûÂú1Ãë£¬¸üĞÂÃë¼¶Ê±ÖÓ²¢±£ÁôÊ£ÓàºÁÃë
  if ( timeMSec >= 1000 )
  {
    OSAL_timeSeconds += timeMSec / 1000;  // Ôö¼ÓÕûÃëÊı
    timeMSec = timeMSec % 1000;          // ±£ÁôÊ£ÓàºÁÃë
  }
}

/*********************************************************************
 * @fn      osal_setClock
 *
 * @brief   ÉèÖÃĞÂµÄÊ±¼ä£¨½öÉèÖÃÃë²¿·Ö£¬²»Ó°ÏìºÁÃë¼ÆÊıÆ÷£©
 *
 * @param   newTime - ×Ô2000Äê1ÔÂ1ÈÕ0Ê±0·Ö0ÃëÒÔÀ´µÄÃëÊı
 *
 * @return  ÎŞ
 */
void osal_setClock( UTCTime newTime )
{
  OSAL_timeSeconds = newTime;
}

/*********************************************************************
 * @fn      osal_getClock
 *
 * @brief   »ñÈ¡µ±Ç°Ê±¼ä£¨½ö·µ»ØÃë²¿·Ö£©
 *
 * @param   ÎŞ
 *
 * @return  ×Ô2000Äê1ÔÂ1ÈÕ0Ê±0·Ö0ÃëÒÔÀ´µÄÃëÊı
 */
UTCTime osal_getClock( void )
{
  return ( OSAL_timeSeconds );
}

/*********************************************************************
 * @fn      osal_ConvertUTCTime
 *
 * @brief   ½«UTCTime×ª»»ÎªUTCTimeStruct£¨·Ö½âÎªÄêÔÂÈÕÊ±·ÖÃë£©
 *
 * @param   tm - Ö¸ÏòÊ±¼ä½á¹¹ÌåµÄÖ¸Õë
 * @param   secTime - ×Ô2000Äê1ÔÂ1ÈÕ0Ê±0·Ö0ÃëÒÔÀ´µÄÃëÊı
 *
 * @return  ÎŞ
 */
void osal_ConvertUTCTime( UTCTimeStruct *tm, UTCTime secTime )
{
  // ¼ÆËãµ±ÌìµÄÊ±¼ä£¨Ê±¡¢·Ö¡¢Ãë£©
  {
    // ¼ÆËãµ±ÌìÒÑ¹ıÈ¥µÄÃëÊı
    uint32 day = secTime % DAY;
    tm->seconds = day % 60UL;        // Ãë
    tm->minutes = (day % 3600UL) / 60UL; // ·Ö
    tm->hour = day / 3600UL;         // Ê±
  }

  // ¼ÆËãÈÕÆÚ£¨Äê¡¢ÔÂ¡¢ÈÕ£©
  {
    // ¼ÆËã×ÜÌìÊı£¨È¥µôµ±Ìì£©
    uint16 numDays = secTime / DAY;
    // ³õÊ¼»¯Äê·İÎªÆğÊ¼Äê
    tm->year = BEGYEAR;
    // ¼õÈ¥Ã¿ÄêµÄÌìÊı£¬Ö±µ½ÕÒµ½µ±Ç°Äê·İ
    while ( numDays >= YearLength( tm->year ) )
    {
      numDays -= YearLength( tm->year );
      tm->year++;
    }

    // ³õÊ¼»¯ÔÂ·İÎª0£¨1ÔÂ£©
    tm->month = 0;
    // ¼õÈ¥Ã¿ÔÂµÄÌìÊı£¬Ö±µ½ÕÒµ½µ±Ç°ÔÂ·İ
    while ( numDays >= monthLength( IsLeapYear( tm->year ), tm->month ) )
    {
      numDays -= monthLength( IsLeapYear( tm->year ), tm->month );
      tm->month++;
    }

    // Ê£ÓàµÄÌìÊı¾ÍÊÇµ±ÔÂÈÕÆÚ
    tm->day = numDays;
  }
}

/*********************************************************************
 * @fn      monthLength
 *
 * @brief   ¼ÆËãÖ¸¶¨Äê·İºÍÔÂ·İµÄÌìÊı
 *
 * @param   lpyr - 1±íÊ¾ÈòÄê£¬0±íÊ¾·ÇÈòÄê
 * @param   mon - ÔÂ·İ£¨0-11±íÊ¾1-12ÔÂ£©
 *
 * @return  ¸ÃÔÂµÄÌìÊı
 */
static uint8 monthLength( uint8 lpyr, uint8 mon )
{
  // Ä¬ÈÏÉèÎª31Ìì
  uint8 days = 31;

  // Èç¹ûÊÇ2ÔÂ£¨mon==1£©
  if ( mon == 1 ) // feb
  {
    // ÈòÄê2ÔÂÓĞ29Ìì£¬·ñÔò28Ìì
    days = ( 28 + lpyr );
  }
  else
  {
    // 7ÔÂ¼°ÒÔºóÔÂ·İĞèÒªµ÷Õû£¨Ô­Êı×é´Ó0¿ªÊ¼£©
    if ( mon > 6 ) // aug-dec
    {
      mon--;
    }

    // µ¥ÊıÔÂ£¨³ı8ÔÂÍâ£©ÓĞ30Ìì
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
 * @brief   ½«UTCTimeStruct×ª»»ÎªUTCTime£¨×Ô2000ÄêÒÔÀ´µÄÃëÊı£©
 *
 * @param   tm - Ö¸ÏòÊ±¼ä½á¹¹ÌåµÄÖ¸Õë
 *
 * @return  ×Ô2000Äê1ÔÂ1ÈÕ0Ê±0·Ö0ÃëÒÔÀ´µÄÃëÊı
 */
UTCTime osal_ConvertUTCSecs( UTCTimeStruct *tm )
{
  uint32 seconds;

  /* ¼ÆËãµ±ÌìÒÑ¹ıÈ¥µÄÃëÊı */
  seconds = (((tm->hour * 60UL) + tm->minutes) * 60UL) + tm->seconds;

  /* ¼ÆËãÍêÕûÌìÊı¶ÔÓ¦µÄÃëÊı */
  {
    /* ´Óµ±Ç°ÔÂµÄÌìÊı¿ªÊ¼ */
    uint16 days = tm->day;

    /* ¼ÓÉÏÖ®Ç°¸÷ÔÂµÄÌìÊı */
    {
      int8 month = tm->month;
      while ( --month >= 0 )
      {
        days += monthLength( IsLeapYear( tm->year ), month );
      }
    }

    /* ¼ÓÉÏÖ®Ç°¸÷ÄêµÄÌìÊı */
    {
      uint16 year = tm->year;
      while ( --year >= BEGYEAR )
      {
        days += YearLength( year );
      }
    }

    /* ½«×ÜÌìÊı×ª»»ÎªÃë²¢¼Óµ½Ö®Ç°¼ÆËãµÄÃëÊıÉÏ */
    seconds += (days * DAY);
  }

  return ( seconds );
}
