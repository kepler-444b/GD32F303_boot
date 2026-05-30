
#include "bsp_usart.h"
#include "../Source/bsp/bsp_pcb/bsp_pcb.h"
#include "gd32f30x_dma.h"
#include "gd32f30x_gpio.h"
#include "systick.h"
#include <string.h>
#if defined RTT_ENABLE
#include "../Source/rtt/SEGGER_RTT.h"
#endif

void bsp_usart_init(uint32_t usart_com, uint32_t baudrate)
{
    if (usart_com == UART4) {

        bsp_usart4_init();

        usart_deinit(usart_com);
        usart_baudrate_set(usart_com, baudrate);
        usart_word_length_set(usart_com, USART_WL_8BIT);
        usart_stop_bit_set(usart_com, USART_STB_1BIT);
        usart_parity_config(usart_com, USART_PM_NONE);
        usart_hardware_flow_rts_config(usart_com, USART_RTS_DISABLE);
        usart_hardware_flow_cts_config(usart_com, USART_CTS_DISABLE);
        usart_transmit_config(usart_com, USART_TRANSMIT_ENABLE);
        usart_receive_config(usart_com, USART_RECEIVE_ENABLE);
        usart_enable(usart_com);
    }
}

int fputc(int ch, FILE *f)
{
#if defined RTT_ENABLE
    SEGGER_RTT_PutChar(0, ch);
#else
    usart_data_transmit(UART4, (uint8_t)ch);
    while (RESET == usart_flag_get(UART4, USART_FLAG_TBE)) {
        ;
    }
#endif
    return ch;
}
