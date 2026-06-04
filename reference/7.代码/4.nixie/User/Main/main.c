 /* Includes */             
#include "superhead.h"


volatile uint8_t upto3sflag = 0;
volatile uint8_t upto10msflag = 0;

//内部产生48Mhz
void HAL_System_Init(void)
{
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
	
	uint32_t i;

    RCM->CTRL1_B.HSEEN= BIT_RESET;

    for (i = 0; i < HSI_STARTUP_TIMEOUT; i++)
    {
        if (RCM->CTRL1_B.HSIRDYFLG)
        {
            break;
        }
    }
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

void t10ms_isr(void)
{
	
    
	
	
}

void APM_EVAL_Init(void)
{
    /* Init delay function */
	HAL_System_Init();
    APM_EVAL_DelayInit();
	
	
	HAL_TMR_Init();
	//while(!upto3sflag){}
		 
	iot_nixie_init();

	
}


int main(void)
{
    APM_EVAL_Init();
	
	display_alphabet(alphabet_F,3); // 显示字母
	
	
	
    while (1)
    {					
								
      if(upto10msflag)
	  {
		upto10msflag=0;
		t10ms_isr();  
	  }
	
    }
}

void TMR2Isr(void)
{  	
	if (TMR_ReadIntFlag(TMR2, TMR_INT_FLAG_UPDATE) == SET)
	{
        TMR_ClearIntFlag(TMR2, TMR_INT_FLAG_UPDATE);
			
        static uint32_t tick = 0; 
		static uint16_t upto_3s = 0;
		static uint16_t tick1 = 0;
		
		tick1++;
		if(tick1>=3)
		{
			tick1=0;
			
		}
		
		//display_scan(); // 动态扫描（建议调用频率 >100Hz）
		
		tick++;
		if(tick>=10)
		{
			tick=0;
			upto10msflag=1;
			
			upto_3s++;
			if(upto_3s>=300)
			{
				upto3sflag=1;
			}
				
		}	
	}	
}
