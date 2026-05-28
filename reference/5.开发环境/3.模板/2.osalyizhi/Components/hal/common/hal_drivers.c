/**************************************************************************************************
  Filename:       hal_drivers.c
  Revised:        $Date: 2007-07-06 10:42:24 -0700 (Fri, 06 Jul 2007) $
  Revision:       $Revision: 13579 $

  Description:    This file contains the interface to the Drivers Service.


  Copyright 2005-2010 Texas Instruments Incorporated. All rights reserved.

  IMPORTANT: Your use of this Software is limited to those specific rights
  granted under the terms of a software license agreement between the user
  who downloaded the software, his/her employer (which must be your employer)
  and Texas Instruments Incorporated (the "License").  You may not use this
  Software unless you agree to abide by the terms of the License. The License
  limits your use, and you acknowledge, that the Software may not be modified,
  copied or distributed unless embedded on a Texas Instruments microcontroller
  or used solely and exclusively in conjunction with a Texas Instruments radio
  frequency transceiver, which is integrated into your product.  Other than for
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
**************************************************************************************************/


/**************************************************************************************************
  Filename:       hal_drivers.c
  Revised:        $Date: 2007-07-06 10:42:24 -0700 (Fri, 06 Jul 2007) $
  Revision:       $Revision: 13579 $

  Description:    This file contains the interface to the Drivers Service.

  Copyright 2005-2010 Texas Instruments Incorporated. All rights reserved.
  
**************************************************************************************************/

/**************************************************************************************************
 *                                            INCLUDES
 **************************************************************************************************/
#include "hal_types.h"       // Ó²¼þ³éÏó²ãÀàÐÍ¶¨Òå
#include "OSAL.h"            // ²Ù×÷ÏµÍ³³éÏó²ã
#include "hal_drivers.h"     // Ó²¼þÇý¶¯½Ó¿Ú
#include "hal_adc.h"         // ADCÇý¶¯
#if (defined HAL_DMA) && (HAL_DMA == TRUE)
  #include "hal_dma.h"       // DMAÇý¶¯£¨¿ÉÑ¡£©
#endif
#include "hal_key.h"         // °´¼üÇý¶¯
#include "hal_lcd.h"         // LCDÇý¶¯
#include "hal_led.h"         // LEDÇý¶¯
#include "hal_timer.h"       // ¶¨Ê±Æ÷Çý¶¯
#include "hal_uart.h"        // UARTÇý¶¯
#include "hal_sleep.h"       // Ë¯Ãß¹ÜÀí
#if (defined HAL_AES) && (HAL_AES == TRUE)
  #include "hal_aes.h"       // AES¼ÓÃÜÇý¶¯£¨¿ÉÑ¡£©
#endif
#if (defined HAL_SPI) && (HAL_SPI == TRUE)
  #include "hal_spi.h"       // SPIÇý¶¯£¨¿ÉÑ¡£©
#endif
#if (defined HAL_HID) && (HAL_HID == TRUE)
  #include "usb_hid.h"       // USB HIDÇý¶¯£¨¿ÉÑ¡£©
#endif
#ifdef CC2591_COMPRESSION_WORKAROUND
  #include "mac_rx.h"        // MAC²ã½ÓÊÕÐÞ¸´£¨ÌØ¶¨³¡¾°£©
#endif

/**************************************************************************************************
 *                                            MACROS
 **************************************************************************************************/
// £¨ÎÞºê¶¨Òå£©

/**************************************************************************************************
 *                                          CONSTANTS
 **************************************************************************************************/
// £¨ÎÞ³£Á¿¶¨Òå£©

/**************************************************************************************************
 *                                          TYPEDEFS
 **************************************************************************************************/
// £¨ÎÞÀàÐÍ¶¨Òå£©

/**************************************************************************************************
 *                                      GLOBAL VARIABLES
 **************************************************************************************************/
uint8 Hal_TaskID;  // HALÈÎÎñID£¬ÓÃÓÚOSALÏûÏ¢´¦Àí

extern void HalLedUpdate(void); // LED×´Ì¬¸üÐÂº¯Êý£¨ÄÚ²¿Ê¹ÓÃ£¬²»±©Â¶ÔÚÍ·ÎÄ¼þ£©

/**************************************************************************************************
 *                                      FUNCTIONS - API
 **************************************************************************************************/

/**************************************************************************************************
 * @fn      Hal_Init
 * @brief   HAL³õÊ¼»¯º¯Êý
 * @param   task_id - HALÈÎÎñID
 * @return  None
 **************************************************************************************************/
void Hal_Init(uint8 task_id)
{
  /* ×¢²áÈÎÎñID */
  Hal_TaskID = task_id;
  
#ifdef CC2591_COMPRESSION_WORKAROUND  
  /* Æô¶¯ÖÜÆÚÐÔRSSIÖØÖÃ¶¨Ê±Æ÷£¨ÌØ¶¨³¡¾°£© */
  osal_start_reload_timer(Hal_TaskID, PERIOD_RSSI_RESET_EVT, PERIOD_RSSI_RESET_TIMEOUT);
#endif  
}

/**************************************************************************************************
 * @fn      HalDriverInit
 * @brief   ³õÊ¼»¯Ó²¼þÇý¶¯£¨ÐèÓÅÏÈ³õÊ¼»¯£©
 * @param   None
 * @return  None
 **************************************************************************************************/
void HalDriverInit(void)
{
  /* ¶¨Ê±Æ÷³õÊ¼»¯£¨ÒÑ×¢ÊÍµô£¬ÌáÊ¾Ä£¿é±»ÒÆ³ý£© */
#if (defined HAL_TIMER) && (HAL_TIMER == TRUE)
  #error "The hal timer driver module is removed."
#endif

  /* ADC³õÊ¼»¯ */
#if (defined HAL_ADC) && (HAL_ADC == TRUE)
  HalAdcInit();
#endif

  /* DMA³õÊ¼»¯£¨¿ÉÑ¡£© */
#if (defined HAL_DMA) && (HAL_DMA == TRUE)
  HalDmaInit(); // ±ØÐëÔÚÆäËûÊ¹ÓÃDMAµÄÄ£¿éÇ°µ÷ÓÃ
#endif

  /* AES³õÊ¼»¯£¨¿ÉÑ¡£© */
#if (defined HAL_AES) && (HAL_AES == TRUE)
  HalAesInit();
#endif

  /* LCD³õÊ¼»¯ */
#if (defined HAL_LCD) && (HAL_LCD == TRUE)
  HalLcdInit();
#endif

  /* LED³õÊ¼»¯ */
#if (defined HAL_LED) && (HAL_LED == TRUE)
  HalLedInit();
#endif

  /* UART³õÊ¼»¯ */
#if (defined HAL_UART) && (HAL_UART == TRUE)
  HalUARTInit();
#endif

  /* °´¼ü³õÊ¼»¯ */
#if (defined HAL_KEY) && (HAL_KEY == TRUE)
  HalKeyInit();
#endif

  /* SPI³õÊ¼»¯£¨¿ÉÑ¡£© */
#if (defined HAL_SPI) && (HAL_SPI == TRUE)
  HalSpiInit();
#endif

  /* USB HID³õÊ¼»¯£¨¿ÉÑ¡£© */
#if (defined HAL_HID) && (HAL_HID == TRUE)
  usbHidInit();
#endif
}

/**************************************************************************************************
 * @fn      Hal_ProcessEvent
 * @brief   HALÊÂ¼þ´¦Àíº¯Êý
 * @param   task_id - HALÈÎÎñID
 *          events - ´ý´¦ÀíµÄÊÂ¼þ±êÖ¾
 * @return  Î´´¦ÀíµÄÊÂ¼þ±êÖ¾
 **************************************************************************************************/
uint16 Hal_ProcessEvent(uint8 task_id, uint16 events)
{
  uint8 *msgPtr;
  
  (void)task_id;  // ÏÔÊ½ºöÂÔÎ´Ê¹ÓÃµÄ²ÎÊý

  /* ´¦ÀíOSALÏûÏ¢ÊÂ¼þ */
  if (events & SYS_EVENT_MSG)
  {
    msgPtr = osal_msg_receive(Hal_TaskID); // ½ÓÊÕÏûÏ¢
    while (msgPtr)
    {
      /* Ä¬ÈÏ´¦Àí£ºÖ±½ÓÊÍ·ÅÏûÏ¢ÄÚ´æ */
      osal_msg_deallocate(msgPtr);
      /* ¼ÌÐø´¦ÀíÏÂÒ»ÌõÏûÏ¢ */
      msgPtr = osal_msg_receive(Hal_TaskID);
    }
    return events ^ SYS_EVENT_MSG; // Çå³ýÒÑ´¦ÀíµÄÊÂ¼þ±êÖ¾
  }

  /* ´¦ÀíLEDÉÁË¸ÊÂ¼þ */
  if (events & HAL_LED_BLINK_EVENT)
  {
#if (defined (BLINK_LEDS)) && (HAL_LED == TRUE)
    HalLedUpdate(); // ¸üÐÂLED×´Ì¬
#endif /* BLINK_LEDS && HAL_LED */
    return events ^ HAL_LED_BLINK_EVENT;
  }

  /* ´¦Àí°´¼üÊÂ¼þ */
  if (events & HAL_KEY_EVENT)
  {
#if (defined HAL_KEY) && (HAL_KEY == TRUE)
    HalKeyPoll(); // ÂÖÑ¯°´¼ü×´Ì¬
    /* Èç¹û°´¼üÖÐ¶ÏÎ´ÆôÓÃ£¬Æô¶¯ÏÂÒ»´ÎÂÖÑ¯ */
    if (!Hal_KeyIntEnable)
    {
      osal_start_timerEx(Hal_TaskID, HAL_KEY_EVENT, 100);
    }
#endif // HAL_KEY
    return events ^ HAL_KEY_EVENT;
  }

  /* Ë¯Ãß¶¨Ê±Æ÷ÊÂ¼þ£¨½ÚÄÜÄ£Ê½£© */
#ifdef POWER_SAVING
  if (events & HAL_SLEEP_TIMER_EVENT)
  {
    halRestoreSleepLevel(); // »Ö¸´Ë¯ÃßµÈ¼¶
    return events ^ HAL_SLEEP_TIMER_EVENT;
  }
#endif

  /* RSSIÖØÖÃÊÂ¼þ£¨ÌØ¶¨³¡¾°£© */
#ifdef CC2591_COMPRESSION_WORKAROUND
  if (events & PERIOD_RSSI_RESET_EVT)
  {
    macRxResetRssi(); // ÖØÖÃRSSIÖµ
    return (events ^ PERIOD_RSSI_RESET_EVT);
  }
#endif  
  
  /* Î´´¦ÀíµÄÊÂ¼þ£¬Ö±½Ó¶ªÆú */
  return 0;
}

/**************************************************************************************************
 * @fn      Hal_ProcessPoll
 * @brief   ¹©OSALµ÷ÓÃµÄÂÖÑ¯º¯Êý£¨´¦ÀíUART¡¢¶¨Ê±Æ÷µÈ£©
 * @param   task_id - HALÈÎÎñID
 * @return  None
 **************************************************************************************************/
void Hal_ProcessPoll(void)
{
  /* ¶¨Ê±Æ÷ÂÖÑ¯£¨ÒÑ×¢ÊÍµô£¬ÌáÊ¾Ä£¿é±»ÒÆ³ý£© */
#if (defined HAL_TIMER) && (HAL_TIMER == TRUE)
  #error "The hal timer driver module is removed."
#endif

  /* UARTÂÖÑ¯ */
#if (defined HAL_UART) && (HAL_UART == TRUE)
  HalUARTPoll();
#endif  

  /* SPIÂÖÑ¯£¨¿ÉÑ¡£© */
#if (defined HAL_SPI) && (HAL_SPI == TRUE)
  HalSpiPoll();
#endif

  /* USB HIDÊÂ¼þ´¦Àí£¨¿ÉÑ¡£© */
#if (defined HAL_HID) && (HAL_HID == TRUE)
  usbHidProcessEvents();
#endif
  
#if defined(POWER_SAVING)
  /* ÔÊÐí½øÈëË¯ÃßÄ£Ê½£¨½ÚÄÜ£© */
  ALLOW_SLEEP_MODE();
#endif
}