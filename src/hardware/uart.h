#ifndef NEABL_HARDWARE_UART_H
#define NEABL_HARDWARE_UART_H

#include "../common/types.h"
#include "../error.h"


error_code_e uart_init(u32 baud_rate);

void uart_writeb(u8 byte);
void uart_writestr(u8* str);
// Write at most n characters
void uart_writestrn(u8* str, size_t n);
void uart_writebuf(u8* buffer, u32 length);
u8 uart_readb();

#endif
