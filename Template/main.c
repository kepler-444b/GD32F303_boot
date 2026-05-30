
#include "main.h"
#include "boot.h"
#include "gd32f30x.h"
#include "systick.h"
#include "../Source/bsp/bsp_usart/bsp_usart.h"
#include "../Source/bsp/bsp_pcb/bsp_pcb.h"
#include "../Source/bsp/bsp_gpio/bsp_gpio.h"

int main(void)
{
    systick_config();
    delay_1ms(100);

    bsp_usart_init(UART4, 115200); // 初始化调试串口
    bsp_buzzer_init();

    // 重启后蜂鸣器响 500ms
    BSP_SET_GPIO(PD9, true);
    delay_1ms(500);
    BSP_SET_GPIO(PD9, false);

    boot_read_ota_flag();

    while (1) {
    }
}
