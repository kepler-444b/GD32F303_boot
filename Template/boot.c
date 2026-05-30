#include "boot.h"
#include "gd32f30x_misc.h"
#include "systick.h"
#include "../Source/app/app_md5.h"
#include "../Source/bsp/bsp_flash/bsp_flash.h"
#include "../Source/bsp/bsp_usart/bsp_usart.h"

#include <string.h>

// 函数声明
static bool dev_save_device_info(void);
static void dev_load_device_info(void);

static void boot_jump_a(uint32_t addr);
static void boot_deinit(void);

__IO fmc_state_enum ota_copy_to_app(uint32_t ota_addr, uint32_t app_addr, uint32_t bin_size);

// 全局变量
static dev_info_t my_dev_info;

jump_a load_A;

void boot_read_ota_flag(void)
{
    dev_load_device_info(); // 读取设备信息

    if (my_dev_info.ota_flag == OTA_SET_FLAG) { // 有 ota 标志位

        char cur_file_md5[32];

        app_md5_calculate_file(FLASH_OTA_SADDR, my_dev_info.file_size, cur_file_md5);
        APP_PRINTF("cur_file_md5:%s\n", cur_file_md5);
        APP_PRINTF("my_dev_info.md5:%s\n", my_dev_info.md5);

        if (memcmp(cur_file_md5, my_dev_info.md5, sizeof(cur_file_md5)) == 0) { // MD5 校验成功

            APP_PRINTF("MD5 check passed\n");
            ota_copy_to_app(FLASH_OTA_SADDR, FLASH_APP_SADDR, APP_MAX_SIZE); // 搬运固件 (需要用时0.1s,此时断电或意外,可能导致板子变砖)

            my_dev_info.ota_flag = OTA_NO_FLAG;
            dev_save_device_info();
            boot_jump_a(FLASH_APP_SADDR);
        } else {

            APP_PRINTF("MD5 check failed\n");
            my_dev_info.ota_flag = OTA_NO_FLAG;
            dev_save_device_info();
            boot_jump_a(FLASH_APP_SADDR);
        }

    } else if (my_dev_info.ota_flag == OTA_NO_FLAG) {

        APP_PRINTF("no ota_flag\r\n");
        boot_jump_a(FLASH_APP_SADDR);
    }
}

static bool dev_save_device_info(void)
{
    fmc_state_enum status;
    status = app_flash_write_word(FLASH_OTA_INFO, (uint32_t *)&my_dev_info, sizeof(my_dev_info));

    if (status == FMC_READY) {
        APP_PRINTF("dev_save_device_info success!\n");
        return true;
    } else {
        APP_ERROR("dev_save_device_info error");
        return false;
    }
    return false;
}

static void dev_load_device_info(void)
{
    fmc_state_enum status;
    status = app_flash_read_word(FLASH_OTA_INFO, (uint32_t *)&my_dev_info, sizeof(my_dev_info));

    if (status == FMC_READY) {
        if (my_dev_info.devices[0] == 0xFF) {
            snprintf(my_dev_info.devices, sizeof(my_dev_info.devices), "%s", "public_host");
        }
        if (my_dev_info.cur_ver[0] == 0xFF) {
            snprintf(my_dev_info.cur_ver, sizeof(my_dev_info.cur_ver), "%s", "V0.1");
        }
        if (my_dev_info.ota_flag != OTA_NO_FLAG && my_dev_info.ota_flag != OTA_SET_FLAG) {
            my_dev_info.ota_flag = OTA_NO_FLAG;
        }
        APP_PRINTF("dev_type:%s\n", my_dev_info.devices);
        APP_PRINTF("cur_ver:%s\n", my_dev_info.cur_ver);
        APP_PRINTF("ota_flag:%08X\n", my_dev_info.ota_flag);

    } else {
        APP_ERROR("dev_load_device_info error\n");
    }
}

static void boot_jump_a(uint32_t addr)
{
    delay_1ms(100);
    APP_PRINTF("JUMP TO APP\r\n\r\n");

    boot_deinit(); // 反初始化外设

    uint32_t msp        = *(uint32_t *)addr;       // 获取 MSP (主堆栈指针)
    uint32_t reset_addr = *(uint32_t *)(addr + 4); // 获取复位向量(入口函数地址)
    jump_a app_entry    = (jump_a)reset_addr;      // 转换为函数指针

    __set_MSP(msp);   // 设置主堆栈指针(MSP)
    SCB->VTOR = addr; // 设置中断向量表为 A 分区
    __DSB();
    __ISB();

    __asm volatile("bx %0" : : "r"(app_entry)); // 跳转到程序入口
}

// 外设反初始化
static void boot_deinit(void)
{
    rcu_periph_clock_disable(RCU_UART4);
    usart_deinit(UART4);
    gpio_deinit(GPIOC);
    gpio_deinit(GPIOD);
}

__IO fmc_state_enum ota_copy_to_app(uint32_t ota_addr, uint32_t app_addr, uint32_t bin_size)
{
    fmc_state_enum status = FMC_READY;
    uint32_t offset       = 0;
    uint32_t copy_size;

    static uint32_t ram_buf[OTA_COPY_BUF_SIZE / 4];

    if ((ota_addr % FLASH_PAGE_SIZE) ||
        (app_addr % FLASH_PAGE_SIZE) ||
        (bin_size == 0)) {
        return FMC_PGERR;
    }

    bin_size = (bin_size + 3) & ~0x03;

    while (offset < bin_size) {

        copy_size = bin_size - offset;
        if (copy_size > FLASH_PAGE_SIZE) {
            copy_size = FLASH_PAGE_SIZE;
        }

        status = app_flash_read_word(ota_addr + offset, ram_buf, copy_size);

        if (status != FMC_READY) {
            return status;
        }

        status = app_flash_write_page(app_addr + offset, ram_buf, copy_size);
        if (status != FMC_READY) {
            return status;
        }

        offset += FLASH_PAGE_SIZE;
    }

    return FMC_READY;
}
