#ifndef _BOOT_H_
#define _BOOT_H_

#include <stdint.h>
#include <stdbool.h>

#define OTA_SET_FLAG      0xAABB1122
#define OTA_NO_FLAG       0xFFFFFFFF

#define OTA_COPY_BUF_SIZE FLASH_PAGE_SIZE
#define APP_MAX_SIZE      (100 * 1024) // 102400 bytes

#define RAM_SADDR         0x20000000
#define RAM_EADDR         0x2000c000
/*

1.设置 sp 指针,A 区起始位置
2.设置 pc 指针,A 区起始地址 + 4
3.把 B 区用到的外设,寄存器复位

*/

// 固件信息
typedef struct
{
    char products[32];
    char devices[32]; // 设备名称
    char key[128];    // key
    char cur_ver[16]; // 当前固件版本
    char md5[34];     // md5
    char version[32];
    char passwd[150];
    uint32_t et;
    uint32_t ota_flag;  // 升级标志位
    uint32_t file_size; // 文件大小

} dev_info_t;

typedef void (*jump_a)(void);
void boot_read_ota_flag(void);

#endif