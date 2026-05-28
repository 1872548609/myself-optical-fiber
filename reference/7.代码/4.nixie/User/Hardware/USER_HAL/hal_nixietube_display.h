#ifndef HAL_NIXIETTUBE_DISPLAY_H
#define HAL_NIXIETTUBE_DISPLAY_H

#include "main.h"

#define SEPARATE_PORT 1

#ifdef SEPARATE_PORT

	//定义段选/位选引脚
	#define SEG_PORT GPIOA
	#define DIG_PORT1 GPIOB
	#define DIG_PORT2 GPIOF
	//外设端口
	#define SEG_PORT_PERIPH_PORT  RCM_AHB_PERIPH_GPIOA
	#define DIG_PORT1_PERIPH_PORT  RCM_AHB_PERIPH_GPIOB
	#define DIG_PORT2_PERIPH_PORT  RCM_AHB_PERIPH_GPIOF
#else

	//定义段选/位选引脚
	#define SEG_PORT GPIOA
	#define DIG_PORT1 GPIOB
    //外设端口
	#define SEG_PORT_PERIPH_PORT  RCM_AHB_PERIPH_GPIOA
	#define DIG_PORT1_PERIPH_PORT  RCM_AHB_PERIPH_GPIOB
	
#endif


// 段选引脚（a~g）
#define SEG_A   GPIO_PIN_8
#define SEG_B   GPIO_PIN_9
#define SEG_C   GPIO_PIN_10
#define SEG_D   GPIO_PIN_11
#define SEG_E   GPIO_PIN_12
// 如果解除这个注释就会显示完整的数码管，因为这两个脚是用来下载程序的，我懒得等初始化就注释了
//#define SEG_F   GPIO_PIN_13
//#define SEG_G   GPIO_PIN_14
#define SEG_F   0
#define SEG_G   0

// 位选引脚（8个数码管）
#define DIG_1   GPIO_PIN_3
#define DIG_2   GPIO_PIN_4
#define DIG_3   GPIO_PIN_5
#define DIG_4   GPIO_PIN_6
#define DIG_5   GPIO_PIN_7
#define DIG_6   GPIO_PIN_8     
#define DIG_7   GPIO_PIN_0
#define DIG_8   GPIO_PIN_1

// 大写字母选项定义
#define alphabet_A  0
#define alphabet_B  1
#define alphabet_C  2
#define alphabet_D  3
#define alphabet_E  4
#define alphabet_F  5
#define alphabet_G  6
#define alphabet_H  7
#define alphabet_I  8
#define alphabet_J  9
#define alphabet_K  10
#define alphabet_L  11
#define alphabet_M  12
#define alphabet_N  13
#define alphabet_O  14
#define alphabet_P  15
#define alphabet_Q  16
#define alphabet_R  17
#define alphabet_S  18
#define alphabet_T  19
#define alphabet_U  20
#define alphabet_V  21
#define alphabet_W  22
#define alphabet_X  23
#define alphabet_Y  24
#define alphabet_Z  25


void iot_nixie_init(void);     // 初始化数码管

void display_nixie(uint8_t num, uint8_t digit);   // 某位显示数字

void display_alphabet(uint8_t alphabet, uint8_t digit);

void display_scan(void);    // 动态扫描（建议调用频率 >100Hz）

void display_set_digit(uint8_t pos, uint8_t num) ;

void display_set_alphabet(uint8_t pos, uint8_t alphabet);

void display_clearalldig(void);

void display_clearallseg(void);

#endif
