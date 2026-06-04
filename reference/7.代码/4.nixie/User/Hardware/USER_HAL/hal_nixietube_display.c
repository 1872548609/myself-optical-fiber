#include "hal_nixietube_display.h"

// 数字段码表（共阳数码管，无小数点）
const uint8_t seg_codes[10] = {
    0x3F,  // "0"  
    0x06,  // "1"  
    0x5B,  // "2"  
    0x4F,  // "3"  
    0x66,  // "4"  
    0x6D,  // "5"  
    0x7D,  // "6"  
    0x07,  // "7"  
    0x7F,  // "8"  
    0x6F   // "9"  
};

// 字母段码表（共阳数码管，无小数点）
// 共阳极数码管字母段码表（A-Z）
// 顺序：A, B, C, D, E, F, G, H, I, J, K, L, M, N, O, P, Q, R, S, T, U, V, W, X, Y, Z
const unsigned char SEG_TABLE_LETTERS_COMMON_ANODE[26] = {
    0x77, // A 
    0x7C, // B 
    0x39, // C 
    0x5E, // D 
    0x79, // E 
    0x71, // F 
    0x7F, // G 
    0x76, // H 
    0x06, // I 
    0x3E, // J 
    0x7F, // K 
    0x38, // L 
    0x37, // M 
    0x73, // N 
    0x3F, // O 
    0x73, // P 
    0x7F, // Q 
    0x79, // R 
    0x6D, // S 
    0x07, // T 
    0x3E, // U 
    0x3E, // V 
    0x3E, // W 
    0x76, // X 
    0x6E, // Y 
    0x7F  // Z 
};

// 清除所有数码管位显示
void display_clearalldig(void)
{
	GPIO_SetBit(DIG_PORT1, DIG_1 | DIG_2 | DIG_3 | DIG_4 | DIG_5 | DIG_6);
    GPIO_SetBit(DIG_PORT2, DIG_7 | DIG_8);
}

// 清除所有数码管段显示
void display_clearallseg(void)
{
	GPIO_SetBit(SEG_PORT,SEG_A|SEG_B|SEG_C|SEG_D|SEG_E|SEG_F|SEG_G);
}


// 显示函数：在指定位置显示数字 
void display_nixie(uint8_t num, uint8_t digit) {
    // 1. 关闭所有位选（防止鬼影）
	display_clearalldig();
	display_clearallseg();
 
    // 2. 设置段选
    uint16_t seg_value = seg_codes[num % 10]; 
	
	uint16_t pin = 0;
	
	(seg_value & 0x01) ? pin|=SEG_A : 0;                          
	(seg_value & 0x02) ? pin|=SEG_B : 0;                         
	(seg_value & 0x04) ? pin|=SEG_C : 0;                          
	(seg_value & 0x08) ? pin|=SEG_D : 0;                          
	(seg_value & 0x10) ? pin|=SEG_E : 0;                         
	(seg_value & 0x20) ? pin|=SEG_F : 0;                           
	(seg_value & 0x40) ? pin|=SEG_G : 0;                           
	
    GPIO_ClearBit(SEG_PORT,pin);    

		
    // 3. 打开目标位选
    switch (digit) {
        case 0: GPIO_ClearBit(DIG_PORT1, DIG_1); break;
        case 1: GPIO_ClearBit(DIG_PORT1, DIG_2); break;
        case 2: GPIO_ClearBit(DIG_PORT1, DIG_3); break;
        case 3: GPIO_ClearBit(DIG_PORT1, DIG_4); break;
        case 4: GPIO_ClearBit(DIG_PORT1, DIG_5); break;
        case 5: GPIO_ClearBit(DIG_PORT2, DIG_6); break;
        case 6: GPIO_ClearBit(DIG_PORT2, DIG_7); break;
        case 7: GPIO_ClearBit(DIG_PORT2, DIG_8); break;
        default: break;
    }
}

// 显示函数：在指定位置显示字母
void display_alphabet(uint8_t alphabet, uint8_t digit) {
    // 1. 关闭所有位选（防止鬼影）
	display_clearalldig();
	display_clearallseg();
 
    // 2. 设置段选
    uint16_t seg_value = SEG_TABLE_LETTERS_COMMON_ANODE[alphabet % 26]; 
	
	uint16_t pin = 0;
	
	(seg_value & 0x01) ? pin|=SEG_A : 0;                          
	(seg_value & 0x02) ? pin|=SEG_B : 0;                         
	(seg_value & 0x04) ? pin|=SEG_C : 0;                          
	(seg_value & 0x08) ? pin|=SEG_D : 0;                          
	(seg_value & 0x10) ? pin|=SEG_E : 0;                         
	(seg_value & 0x20) ? pin|=SEG_F : 0;                           
	(seg_value & 0x40) ? pin|=SEG_G : 0;                           
	
    GPIO_ClearBit(SEG_PORT,pin);    

		
    // 3. 打开目标位选
    switch (digit) {
        case 0: GPIO_ClearBit(DIG_PORT1, DIG_1); break;
        case 1: GPIO_ClearBit(DIG_PORT1, DIG_2); break;
        case 2: GPIO_ClearBit(DIG_PORT1, DIG_3); break;
        case 3: GPIO_ClearBit(DIG_PORT1, DIG_4); break;
        case 4: GPIO_ClearBit(DIG_PORT1, DIG_5); break;
        case 5: GPIO_ClearBit(DIG_PORT1, DIG_6); break;
        case 6: GPIO_ClearBit(DIG_PORT2, DIG_7); break;
        case 7: GPIO_ClearBit(DIG_PORT2, DIG_8); break;
        default: break;
    }
}


// 定义显示缓冲区（8位，每位存储要显示的数字或字母索引）
uint8_t display_buffer[8] = {0}; // 默认全0
uint8_t display_type[8] = {0};   // 0=数字, 1=字母
uint8_t current_digit = 0;       // 当前扫描的位数（0-7）

// 动态扫描显示函数（需在定时器中断或主循环中频繁调用） 动态扫描（建议调用频率 >100Hz） 也就是扫描周期小于10ms
void display_scan(void) {
    // 1. 关闭所有位选（防止鬼影）
    display_clearalldig();
	display_clearallseg();

    // 2. 设置当前位的段选数据
    uint8_t data = display_buffer[current_digit];
    uint16_t seg_value;

    if (display_type[current_digit] == 0) {
        // 显示数字
        seg_value = seg_codes[data % 10];
    } else {
        // 显示字母
        seg_value = SEG_TABLE_LETTERS_COMMON_ANODE[data % 26];
    }

    // 3. 转换段码到引脚输出
    uint16_t pin = 0;
    (seg_value & 0x01) ? (pin |= SEG_A) : 0;
    (seg_value & 0x02) ? (pin |= SEG_B) : 0;
    (seg_value & 0x04) ? (pin |= SEG_C) : 0;
    (seg_value & 0x08) ? (pin |= SEG_D) : 0;
    (seg_value & 0x10) ? (pin |= SEG_E) : 0;
    (seg_value & 0x20) ? (pin |= SEG_F) : 0;
    (seg_value & 0x40) ? (pin |= SEG_G) : 0;

    GPIO_ClearBit(SEG_PORT, pin);

    // 4. 打开当前位选
    switch (current_digit) {
        case 0: GPIO_ClearBit(DIG_PORT1, DIG_1); break;
        case 1: GPIO_ClearBit(DIG_PORT1, DIG_2); break;
        case 2: GPIO_ClearBit(DIG_PORT1, DIG_3); break;
        case 3: GPIO_ClearBit(DIG_PORT1, DIG_4); break;
        case 4: GPIO_ClearBit(DIG_PORT1, DIG_5); break;
        case 5: GPIO_ClearBit(DIG_PORT1, DIG_6); break;
        case 6: GPIO_ClearBit(DIG_PORT2, DIG_7); break;
        case 7: GPIO_ClearBit(DIG_PORT2, DIG_8); break;
        default: break;
    }

    // 5. 切换到下一位（0-7循环）
    current_digit = (current_digit + 1) % 8;
}

// 设置指定位置的显示内容（数字）
void display_set_digit(uint8_t pos, uint8_t num) {
    if (pos < 8) {
        display_buffer[pos] = num;
        display_type[pos] = 0; // 标记为数字
    }
}

// 设置指定位置的显示内容（字母）
void display_set_alphabet(uint8_t pos, uint8_t alphabet) {
    if (pos < 8) {
        display_buffer[pos] = alphabet;
        display_type[pos] = 1; // 标记为字母
    }
}

// 示例：显示 "HELLO123"
void display_example(void) {
    display_set_alphabet(0, alphabet_H);
    display_set_alphabet(1, alphabet_E);
    display_set_alphabet(2, alphabet_L);
    display_set_alphabet(3, alphabet_L);
    display_set_alphabet(4, alphabet_O);
    display_set_digit(5, 1);
    display_set_digit(6, 2);
    display_set_digit(7, 3);
}

// 初始化数码管引脚
void iot_nixie_init(void) 
{
	
	GPIO_Config_T gpioConfig;

#ifdef SEPARATE_PORT
	
	RCM_EnableAHBPeriphClock(SEG_PORT_PERIPH_PORT);
	RCM_EnableAHBPeriphClock(DIG_PORT1_PERIPH_PORT);
	RCM_EnableAHBPeriphClock(DIG_PORT2_PERIPH_PORT);

	// 配置段选引脚（PA8-PA14）
	gpioConfig.pin = SEG_A|SEG_B|SEG_C|SEG_D|SEG_E|SEG_F|SEG_G;
	gpioConfig.mode = GPIO_MODE_OUT;
	gpioConfig.outtype = GPIO_OUT_TYPE_PP;
	gpioConfig.speed = GPIO_SPEED_50MHz;
	gpioConfig.pupd = GPIO_PUPD_PD;
	GPIO_Config(SEG_PORT, &gpioConfig);
	
	// 配置位选引脚（PB3-PB8）
	gpioConfig.pin = DIG_1|DIG_2|DIG_3|DIG_4|DIG_5 |DIG_6;
	GPIO_Config(DIG_PORT1, &gpioConfig);
	

	// 配置位选引脚（PF0-PF1）
	gpioConfig.pin = DIG_7|DIG_8;
	GPIO_Config(DIG_PORT2, &gpioConfig);
	

	// 清除一次数码管显示
	display_clearalldig();
	display_clearallseg();
	
	// 初始化示例内容
    display_example();
#else

	// 位选端口现在是分开的以后要移植新芯片就都放在同一个PORTB端口初始化

#endif
}


