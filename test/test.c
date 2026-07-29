#include "../src/hardware/uart.h"

#define BAUD_RATE 115200
void main() {
  uart_init(BAUD_RATE);
  uart_writestr((u8*)"SUCCESS!!!!");
}



