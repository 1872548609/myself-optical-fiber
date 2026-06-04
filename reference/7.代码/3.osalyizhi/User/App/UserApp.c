/******************************************************************************
  Filename:       UserApp.c
  Revised:        $Date: 2012-03-07 01:04:58 -0800 (Wed, 07 Mar 2012) $
  Revision:       $Revision: 29656 $

  Description:    Generic Application (no Profile).


  Copyright 2004-2012 Texas Instruments Incorporated. All rights reserved.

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
  PROVIDED  AS IS  WITHOUT WARRANTY OF ANY KIND, EITHER EXPRESS OR IMPLIED,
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
  This application isn't intended to do anything useful, it is
  intended to be a simple example of an application's structure.

  This application sends "Hello World" to another "Generic"
  application every 5 seconds.  The application will also
  receives "Hello World" packets.

  The "Hello World" messages are sent/received as MSG type message.

  This applications doesn't have a profile, so it handles everything
  directly - itself.

  Key control:
    SW1:
    SW2:  initiates end device binding
    SW3:
    SW4:  initiates a match description request
*********************************************************************/

/*********************************************************************
 * INCLUDES
 */
#include "OSAL.h"
//#include "AF.h"
//#include "ZDApp.h"
//#include "ZDObject.h"
//#include "ZDProfile.h"

#include "UserApp.h"
//#include "DebugTrace.h"

//#if !defined( WIN32 )
//  #include "OnBoard.h"
//#endif

/* HAL */
//#include "hal_lcd.h"
//#include "hal_led.h"
//#include "hal_key.h"
//#include "hal_uart.h"

/* RTOS */
//#if defined( IAR_ARMCM3_LM )
//#include "RTOS_App.h"
//#endif  

/*********************************************************************
 * MACROS
 */

/*********************************************************************
 * CONSTANTS
 */

/*********************************************************************
 * TYPEDEFS
 */

/*********************************************************************
 * GLOBAL VARIABLES
 */
// This list should be filled with Application specific Cluster IDs.
//const cId_t UserApp_ClusterList[USERAPP_MAX_CLUSTERS] =
//{
//	USERAPP_CLUSTERID
//};

//const SimpleDescriptionFormat_t UserApp_SimpleDesc =
//{
//  USERAPP_ENDPOINT,              //  int Endpoint;
//  USERAPP_PROFID,                //  uint16 AppProfId[2];
//  USERAPP_DEVICEID,              //  uint16 AppDeviceId[2];
//  USERAPP_DEVICE_VERSION,        //  int   AppDevVer:4;
//  USERAPP_FLAGS,                 //  int   AppFlags:4;
//  USERAPP_MAX_CLUSTERS,          //  byte  AppNumInClusters;
//  (cId_t *)UserApp_ClusterList,  //  byte *pAppInClusterList;
//  USERAPP_MAX_CLUSTERS,          //  byte  AppNumInClusters;
//  (cId_t *)UserApp_ClusterList   //  byte *pAppInClusterList;
//};

// This is the Endpoint/Interface description.  It is defined here, but
// filled-in in UserApp_Init().  Another way to go would be to fill
// in the structure here and make it a "const" (in code space).  The
// way it's defined in this sample app it is define in RAM.
//endPointDesc_t UserApp_epDesc;

/*********************************************************************
 * EXTERNAL VARIABLES
 */

/*********************************************************************
 * EXTERNAL FUNCTIONS
 */

/*********************************************************************
 * LOCAL VARIABLES
 */
byte UserApp_TaskID;   // Task ID for internal task/event processing
                          // This variable will be received when
                          // UserApp_Init() is called.
//devStates_t UserApp_NwkState;


byte UserApp_TransID;  // This is the unique message ID (counter)

//afAddrType_t UserApp_DstAddr;

/*********************************************************************
 * LOCAL FUNCTIONS
 */
//void UserApp_HandleKeys( uint8 shift, uint8 keys );

//#if defined( IAR_ARMCM3_LM )
//static void UserApp_ProcessRtosMessage( void );
//#endif

/*********************************************************************
 * NETWORK LAYER CALLBACKS
 */

/*********************************************************************
 * PUBLIC FUNCTIONS
 */

/*********************************************************************
 * @fn      UserApp_Init
 *
 * @brief   Initialization function for the Generic App Task.
 *          This is called during initialization and should contain
 *          any application specific initialization (ie. hardware
 *          initialization/setup, table initialization, power up
 *          notificaiton ... ).
 *
 * @param   task_id - the ID assigned by OSAL.  This ID should be
 *                    used to send messages and set timers.
 *
 * @return  none
 */
void UserApp_Init( uint8 task_id )
{
	//	UserApp_TaskID = task_id;
//  UserApp_NwkState = DEV_INIT;
//  UserApp_TransID = 0;

  // Device hardware initialization can be added here or in main() (Zmain.c).
  // If the hardware is application specific - add it here.
  // If the hardware is other parts of the device add it in main().

//  UserApp_DstAddr.addrMode = (afAddrMode_t)AddrNotPresent;
//  UserApp_DstAddr.endPoint = 0;
//  UserApp_DstAddr.addr.shortAddr = 0;

  // Fill out the endpoint description.
//  UserApp_epDesc.endPoint = USERAPP_ENDPOINT;
//  UserApp_epDesc.task_id = &UserApp_TaskID;
//  UserApp_epDesc.simpleDesc
//            = (SimpleDescriptionFormat_t *)&UserApp_SimpleDesc;
//  UserApp_epDesc.latencyReq = noLatencyReqs;

  // Register the endpoint description with the AF
//  afRegister( &UserApp_epDesc );

  // Register for all key events - This app will handle all key events
//  RegisterForKeys( UserApp_TaskID );

  // Update the display
//#if defined ( LCD_SUPPORTED )
//  HalLcdWriteString( "UserApp", HAL_LCD_LINE_1 );
//#endif

//	//	ZDO_RegisterForZDOMsg( UserApp_TaskID, End_Device_Bind_rsp );
//	//	ZDO_RegisterForZDOMsg( UserApp_TaskID, Match_Desc_rsp );

//#if defined( IAR_ARMCM3_LM )
//  // Register this task with RTOS task initiator
//  RTOS_RegisterApp( task_id, USERAPP_RTOS_MSG_EVT );
//#endif
}

/*********************************************************************
 * @fn      UserApp_ProcessEvent
 *
 * @brief   Generic Application Task event processor.  This function
 *          is called to process all events for the task.  Events
 *          include timers, messages and any other user defined events.
 *
 * @param   task_id  - The OSAL assigned task ID.
 * @param   events - events to process.  This is a bit map and can
 *                   contain more than one event.
 *
 * @return  none
 */
uint16 UserApp_ProcessEvent( uint8 task_id, uint16 events )
{
//  afIncomingMSGPacket_t *MSGpkt;
//  (void)task_id;  // Intentionally unreferenced parameter

//  if ( events & SYS_EVENT_MSG )
//  {
//    MSGpkt = (afIncomingMSGPacket_t *)osal_msg_receive( UserApp_TaskID );
//    while ( MSGpkt )
//    {
//      switch ( MSGpkt->hdr.event )
//      {
//         // Received when a key is pressed
//        case KEY_CHANGE:
//          UserApp_HandleKeys( ((keyChange_t *)MSGpkt)->state, ((keyChange_t *)MSGpkt)->keys );
//          break;
//        
//        case ZDO_STATE_CHANGE:
//          UserApp_NwkState = (devStates_t)(MSGpkt->hdr.status);
//          if ( (UserApp_NwkState == DEV_ZB_COORD)
//              || (UserApp_NwkState == DEV_ROUTER)
//              || (UserApp_NwkState == DEV_END_DEVICE) )
//          {
//            // Start sending "the" message in a regular interval.
//            osal_start_timerEx( UserApp_TaskID,
//                                USERAPP_SEND_MSG_EVT,
//                                USERAPP_SEND_MSG_TIMEOUT );
//          }
//          break;

//        default:
//          break;
//      }

//      // Release the memory
//      osal_msg_deallocate( (uint8 *)MSGpkt );

//      // Next
//      MSGpkt = (afIncomingMSGPacket_t *)osal_msg_receive( UserApp_TaskID );
//    }

//    // return unprocessed events
//    return (events ^ SYS_EVENT_MSG);
//  }

  
  // Discard unknown events
  return 0;
}

/*********************************************************************
 * Event Generation Functions
 */
/*********************************************************************
 * @fn      SampleApp_HandleKeys
 *
 * @brief   Handles all key events for this device.
 *
 * @param   shift - true if in shift/alt.
 * @param   keys - bit field for key events. Valid entries:
 *                 HAL_KEY_SW_2
 *                 HAL_KEY_SW_1
 *
 * @return  none
 */
//void UserApp_HandleKeys( uint8 shift, uint8 keys )
//{
//  (void)shift;  // Intentionally unreferenced parameter
//  
//  if ( keys & HAL_KEY_SW_6 )
//  {
//    //当按键按下-LED闪烁
//    HalLedBlink( HAL_LED_2, 4, 50, (1000 / 4) );
//  }
//  
//    if ( keys & HAL_KEY_SW_2 )
//  {
//    HalLedBlink( HAL_LED_2, 4, 50, (1000/ 4) );
//  }
//}
/*********************************************************************
 */
