#ifndef _BSP_USART_H_
#define _BSP_USART_H_
#include <stdint.h>
#include <stdio.h>
#include "gd32f30x_usart.h"

// #define RTT_ENABLE // 启用 RTT 调试

#define APP_DEBUG // 此宏用来管理整个工程的 debug 信息

#if defined APP_DEBUG
#define APP_PRINTF(...) printf("[BOOT]:" __VA_ARGS__)
#define APP_PRINTF_BUF(name, buf, len)                           \
    do {                                                         \
        APP_PRINTF("%s: ", (name));                              \
        for (size_t _idx = 0; _idx < (len); _idx++) {            \
            APP_PRINTF("%02X ", ((const uint8_t *)(buf))[_idx]); \
        }                                                        \
        APP_PRINTF("\n");                                        \
    } while (0)
#define APP_ERROR(fmt, ...) \
    APP_PRINTF("[#%s#] \"" fmt "\" ERROR!\n", __func__, ##__VA_ARGS__)

#else

#define APP_PRINTF(...)
#define APP_PRINTF_BUF(name, buf, len)
#define APP_ERROR(fmt, ...)
#endif

void bsp_usart_init(uint32_t usart_com, uint32_t baudrate);

#endif