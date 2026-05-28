 /* Includes */             
#include "superhead.h"

#include <string.h>

#include "comdef.h"
#include "OSAL.h"
#include "OSAL_Tasks.h"
#include "OSAL_Memory.h"
#include "OSAL_PwrMgr.h"
#include "OSAL_Clock.h"

#include "OnBoard.h"

/* HAL */
#include "hal_drivers.h"


//使用内部时钟初始化为48mhz
void HAL_System_Init(void)
{
				//默认初始化
		  /** Set HSIEN bit */   
    RCM->CTRL1_B.HSIEN = BIT_SET;
    /** Reset SCLKSEL, AHBPSC, APB1PSC, APB2PSC, ADCPSC and COC bits */
    RCM->CFG1 &= (uint32_t)0x08FFB80CU;
    /** Reset HSEEN, CSSEN and PLLEN bits */
    RCM->CTRL1 &= (uint32_t)0xFEF6FFFFU;
    /** Reset HSEBCFG bit */
    RCM->CTRL1_B.HSEBCFG = BIT_RESET;
    /** Reset PLLSRCSEL, PLLHSEPSC, PLLMULCFG bits */
    RCM->CFG1 &= (uint32_t)0xFFC0FFFFU;
    /** Reset PREDIV[3:0] bits */
    RCM->CFG1 &= (uint32_t)0xFFFFFFF0U;
    /** Reset USARTSW[1:0], I2CSW, CECSW and ADCSW bits */
    RCM->CFG3 &= (uint32_t)0xFFFFFEAC;
    /** Reset  HSI14 bit */
    RCM->CTRL2_B.HSI14EN = BIT_RESET;
    /** Disable all interrupts */
    RCM->INT = 0x00000000U;
	
				//设置时钟源为HSI内部RC输出48MHZ到HCLK
				uint32_t i;

    RCM->CTRL1_B.HSEEN= BIT_SET;

				//等待HSI时钟稳定
    for (i = 0; i < HSI_STARTUP_TIMEOUT; i++)
    {
        if (RCM->CTRL1_B.HSIRDYFLG)
        {
            break;
        }
    }
    //如果时钟稳定了才开始设置
    if (RCM->CTRL1_B.HSIRDYFLG)
    {
        /** Enable Prefetch Buffer */
        FMC->CTRL1_B.PBEN = BIT_SET;
        /** Flash 1 wait state */
        FMC->CTRL1_B.WS = 1;

        /** HCLK = SYSCLK */
        RCM->CFG1_B.AHBPSC= 0X00;

        /** PCLK = HCLK */
        RCM->CFG1_B.APB1PSC = 0X00;

        /** PLL: HSI /2 * 12 */
        RCM->CFG1_B.PLLSRCSEL = 0;
        RCM->CFG1_B.PLLMULCFG = 0xA;

        /** Enable PLL */
        RCM->CTRL1_B.PLLEN = 1;

        /** Wait PLL Ready */
        while (RCM->CTRL1_B.PLLRDYFLG == BIT_RESET);

        /** Select PLL as system clock source */
        RCM->CFG1_B.SCLKSEL = 2;

        /** Wait till PLL is used as system clock source */
        while (RCM->CFG1_B.SCLKSWSTS!= 0x02);
						}
}

//主初始化
void APM_EVAL_Init(void)
{
				HAL_System_Init();
    APM_EVAL_DelayInit();
}

void t10ms_isr(void)
{


}

int main(void)
{
  // 关闭所有中断（防止初始化过程中被中断打断）
  osal_int_disable( INTS_ALL );

  // 初始化板载硬件（如LED、按键等基础外设）
  //HAL_BOARD_INIT();

  // 检查供电电压是否满足最低运行要求
  //zmain_vdd_check();

  // 冷初始化（硬件初始化）板载I/O（如GPIO、外设时钟等）
  InitBoard( OB_COLD );

  // 初始化硬件抽象层（HAL）驱动（如定时器、ADC、SPI等）
  //HalDriverInit();

  // 初始化非易失性存储系统（NV：Non-Volatile，如Flash存储）
  //osal_nv_init(NULL);

  // 初始化MAC层（媒体访问控制层，Zigbee协议栈的一部分）
  //ZMacInit();

  // 确定设备的扩展地址（如64位IEEE地址）
  //zmain_ext_addr();

  // 如果定义了ZCL密钥建立功能（ZCL_KEY_ESTABLISH），则初始化证书信息
//#if defined ZCL_KEY_ESTABLISH
//  zmain_cert_init();
//#endif

  // 初始化基础NV项（如网络参数、设备类型等）
  //zgInit();

  // 如果未定义NONWK（即支持网络功能），初始化应用框架（AF：Application Framework）
//#ifndef NONWK
//  afInit();
//#endif

  // **初始化操作系统抽象层（OSAL：Operating System Abstraction Layer）
  osal_init_system();

  // 重新开启所有中断（初始化完成，允许中断响应）
  osal_int_enable( INTS_ALL );

  // 准备就绪后的板载最终初始化（如启用高级外设功能）
  InitBoard( OB_READY );

  // 显示设备信息（如通过串口输出固件版本、设备类型等）
  //zmain_dev_info();

  // 如果支持LCD，初始化LCD并显示设备信息
//#ifdef LCD_SUPPORTED
//  zmain_lcd_init();
//#endif

  // 如果配置了在PM1低功耗模式下使用看门狗（WDT_IN_PM1），则启用看门狗定时器
//#ifdef WDT_IN_PM1
//  WatchDogEnable( WDTIMX );
//#endif

  // **启动OSAL调度系统（从此函数不再返回，进入任务轮询或事件驱动模式）
  osal_start_system(); // No Return from here

  // 理论上不会执行到这里（防止编译器警告）
  return 0;
}


