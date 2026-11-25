#ifndef _IOT_APP_FLASH_H
#define _IOT_APP_FLASH_H

#include <stdint.h>
#include "hal_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* NV布局：索引与旧版Flash数据一一对应，不得调整。 */
#define IOT_APP_DATA_NV_ID   0x0001 /* OSAL NV参数记录ID */
#define IOT_APP_DATA_NV_LEN  (20 * 4) /* 20个32位参数，共80字节 */

typedef enum
{
    FLASH_NV_ATT                         =  0, /* NV[00] 偏移0x00：手动显示ATT；默认100 */
    FLASH_NV_LUX_THRESHOLD               =  1, /* NV[01] 偏移0x04：光强检测阈值；默认200 */
    FLASH_NV_OUTPUT_MODE                 =  2, /* NV[02] 偏移0x08：输出模式（0入光，1遮光）；默认0 */
    FLASH_NV_OPTICAL_MODE                =  3, /* NV[03] 偏移0x0C：当前功率模式；默认HSP(3) */
    FLASH_NV_STA                         =  4, /* NV[04] 偏移0x10：STA目标光强；默认2000 */
    FLASH_NV_AUTO_ADJUST_ATT             =  5, /* NV[05] 偏移0x14：实际自动ATT（有符号）；默认100 */
    FLASH_NV_DISPLAY_ACCT                =  6, /* NV[06] 偏移0x18：检测计数功能开关；默认0 */
    FLASH_NV_DISPLAY_REV                 =  7, /* NV[07] 偏移0x1C：数码管反向显示开关；默认0 */
    FLASH_NV_DTEC_FLAG                   =  8, /* NV[08] 偏移0x20：区域检测开关；默认0 */
    FLASH_NV_DTEC_HIGH                   =  9, /* NV[09] 偏移0x24：区域检测上限；默认500 */
    FLASH_NV_DTEC_LOW                    = 10, /* NV[10] 偏移0x28：区域检测下限；默认250 */
    FLASH_NV_PEAK_FINISH                 = 11, /* NV[11] 偏移0x2C：饱和消除完成标志；默认0 */
    FLASH_NV_PEAK_FLAG                   = 12, /* NV[12] 偏移0x30：饱和消除开关；默认0 */
    FLASH_NV_PEAK_LAST_ATT               = 13, /* NV[13] 偏移0x34：饱和消除前ATT（有符号）；默认100 */
    FLASH_NV_LOCK_KEY                    = 14, /* NV[14] 偏移0x38：按键锁定标志；默认0 */
    FLASH_NV_MEGA_LOCK                   = 15, /* NV[15] 偏移0x3C：MEGA锁定标志；默认0 */
    FLASH_NV_MODE_RECORD                 = 16, /* NV[16] 偏移0x40：MEGA锁定前功率模式；默认HSP(3) */
    FLASH_NV_ACCT_COUNT                  = 17, /* NV[17] 偏移0x44：检测累计次数；默认0 */
    FLASH_NV_STA_GAIN                    = 18, /* NV[18] 偏移0x48：当前生效的软件增益；默认0 */
    FLASH_NV_PEAK_HISTORY                = 19, /* NV[19] 偏移0x4C：饱和消除前ATT及增益打包记录；默认0 */
    FLASH_NV_COUNT                       = 20  /* 参数总数，非存储索引 */
} optical_flash_nv_index_t;

/* 独立零点记录，不改变旧NV[0..19]。 */
#define OPTICAL_ZERO_NV_ID 0x0004U
#define OPTICAL_ZERO_NV_MAGIC 0x5A45524FUL
#define OPTICAL_ZERO_NV_COUNT 2U
bool optical_flash_zero_store(uint32_t adc);

/* 保留原接口，现有调用点无需修改。 */
void iot_app_data_flash_erase(void);
void iot_app_data_flash_store(void);
void iot_app_data_flash_restore(void);

#ifdef __cplusplus
}
#endif
#endif
