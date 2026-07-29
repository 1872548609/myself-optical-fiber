/*********************************************************************
*                   (c) SEGGER Microcontroller GmbH                  *
*                        The Embedded Experts                        *
*                           www.segger.com                           *
**********************************************************************
*                                                                    *
*        SEGGER RTT * Real Time Transfer for embedded targets        *
*                  https://github.com/SEGGERMicro/RTT                *
*                                                                    *
**********************************************************************

---------------------------END-OF-HEADER------------------------------
Purpose : User configuration file for RTT.
          For available configuration,
          refer to SEGGER_RTT_ConfDefaults.h.

----------------------------------------------------------------------
*/

#ifndef SEGGER_RTT_CONF_H
#define SEGGER_RTT_CONF_H


/*********************************************************************
*
*       Defines, configurable
*
**********************************************************************
*/
/*
 * 上行缓冲区：
 * MCU 发送给电脑。
 */
#define BUFFER_SIZE_UP                  128

/*
 * 下行缓冲区：
 * 电脑发送给 MCU。
 * 只打印、不接收时可以很小。
 */
#define BUFFER_SIZE_DOWN                4

/*
 * 只使用通道 0。
 */
#define SEGGER_RTT_MAX_NUM_UP_BUFFERS   1
#define SEGGER_RTT_MAX_NUM_DOWN_BUFFERS 1

/*
 * 默认不阻塞。
 * 缓冲区满时丢弃新的输出，避免卡住主程序。
 */
#define SEGGER_RTT_MODE_DEFAULT         SEGGER_RTT_MODE_NO_BLOCK_SKIP


#endif
/*************************** End of file ****************************/
