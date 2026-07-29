#ifndef HARDWARE_INTC_H
#define HARDWARE_INTC_H
#include "../error.h"
#include "../common/types.h"

enum intc_vec_e {
  INTC_VEC_EXT_NMI = 0,
  INTC_VEC_UART0 = 1,
  INTC_VEC_SD0 = 32,
};

error_code_e intc_init();
error_code_e intc_set_handler(enum intc_vec_e vector, void (*handler)(u8));
// gets an active interrupt (the one with the lowest index)
// returns -1 on error or no interrupt
i8 get_current_interrupt();
error_code_e intc_mask(enum intc_vec_e vector);
error_code_e intc_unmask(enum intc_vec_e vector);
error_code_e intc_enable(enum intc_vec_e vector);
error_code_e intc_disable(enum intc_vec_e vector);


// create a function which can be used for any vector which just sets a value given by a pointer



#endif

