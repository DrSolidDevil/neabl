#include "uart.h"
#include "../common/units.h"
#include "clock.h"



#define UART0_BASE 0x01c28000
#define QEMU_BAUD

// 16550A Standard, all registers are only use one byte.

enum uart_16550_read_reg {
  // Receiver holding register
  READ_REG_RHR = 0x0,
  // Interrupt enable register
  READ_REG_IER = 0x4,
  // Interrupt status register
  READ_REG_ISR = 0x8,
  // Line control register
  READ_REG_LCR = 0xc,
  // Modem control register
  READ_REG_MCR = 0x10,
  // Line status register
  READ_REG_LSR = 0x14,
  // Modem status register
  READ_REG_MSR = 0x18,
  // Scratch pad register
  READ_REG_SPR = 0x1c,
};

enum uart_16550_write_reg {
  // Transmtter holding register
  WRITE_REG_THR = 0x0,
  // Interrupt enable register
  WRITE_REG_IER = 0x4,
  // FIFO control register
  WRITE_REG_FCR = 0x8,
  // Line control register
  WRITE_REG_LCR = 0xc,
  // Modem control register
  WRITE_REG_MCR = 0x10,
  // Scratch pad register
  WRITE_REG_SPR = 0x1c,
};

// Divisor latch registers, only accessible when DLAB = 1
enum uart_16550_dlab_reg {
  // Divisor latch, least significant byte
  DLAB_REG_DLL = 0x0,
  // Divisor latch, most significant byte
  DLAB_REG_DLM = 0x4,
};
// 8 bit data, 1 stop bit, no parity
#define INIT_LCR 0x03
// Enable fifo, clear rx and tx fifo, dma mode 0
#define INIT_FCR 0x03
// Disable all interrupts
#define INIT_IER 0x0


static inline u8 uart_16550_reg_read(enum uart_16550_read_reg reg) {
  return *(volatile u8*)(UART0_BASE+(void*)reg);
}

static inline void uart_16550_reg_write(enum uart_16550_write_reg reg, u8 value) {
  *(volatile u8*)(UART0_BASE+(void*)reg) = value;
}

static u32 baud = 0;

error_code_e uart_init(u32 baud_rate) {
  if (baud != 0) {
    return ERRC_UART_ALREADY_INITIALIZED;
  }
  baud = baud_rate;
  uart_16550_reg_write(WRITE_REG_LCR, INIT_LCR | (1<<7));
  u16 divisor = FREQ_APB1/baud_rate;
  *(volatile u8*)(UART0_BASE+(void*)DLAB_REG_DLL) = divisor;  
  *(volatile u8*)(UART0_BASE+(void*)DLAB_REG_DLM) = divisor>>8;  
  // Value of LCR will not have changed
  uart_16550_reg_write(WRITE_REG_LCR, INIT_LCR);
  uart_16550_reg_write(WRITE_REG_MCR, 0);
  uart_16550_reg_write(WRITE_REG_FCR, INIT_FCR);
  uart_16550_reg_write(WRITE_REG_FCR, INIT_IER);
  return ERRC_NONE;
}


void uart_writeb(u8 byte) {
  uart_16550_reg_write(WRITE_REG_THR, byte);
}

// For now FIFO size is not taken into account
void uart_writebuf(u8* buffer, u32 length) {
  for (u32 i = 0; i<length; ++i) {
    uart_writeb(buffer[i]);
  }
}

void uart_writestr(u8* str) {
  u8 c;
  size_t i = 0;
  while ((c=str[i++])!='\0') {
    uart_writeb(c);
  }
}

void uart_writestrn(u8* str, size_t n) {
  u8 c;
  for (size_t i = 0; i<n; ++i) {
    c = str[i];
    if (c == '\0') {
      break;
    }
    uart_writeb(c);
  }
}

u8 uart_readb() {
  return uart_16550_reg_read(READ_REG_RHR);
}



