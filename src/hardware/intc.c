#include "intc.h"

#include "../common/types.h"
#include "../common/memory.h"
#include "../common/string.h"
#include "../common/bitops.h"
#include "../utils/log.h"

#define INTC_BASE 0x01c20400

enum intc_reg_e {
  INTC_VECTOR_REG = 0x0000,
  INTC_BASE_ADDR_REG = 0x0004,
  INTC_PROT_EN_REG = 0x0008,
  NMI_INT_CTRL_REG = 0x000C,
  INTC_IRQ_PEND_REG0 = 0x0010,
  INTC_IRQ_PEND_REG1 = 0x0014,
  INTC_IRQ_PEND_REG2 = 0x0018,
  INTC_FIQ_PEND_REG0 = 0x0020,
  INTC_FIQ_PEND_REG1 = 0x0024,
  INTC_FIQ_PEND_REG2 = 0x0028,
  INTC_IRQ_TYPE_SEL0 = 0x0030,
  INTC_IRQ_TYPE_SEL1 = 0x0034,
  INTC_IRQ_TYPE_SEL2 = 0x0038,
  INTC_EN_REG0 = 0x0040,
  INTC_EN_REG1 = 0x0044,
  INTC_EN_REG2 = 0x0048,
  INTC_MASK_REG0 = 0x0050,
  INTC_MASK_REG1 = 0x0054,
  INTC_MASK_REG2 = 0x0058,
  INTC_RESP_REG0 = 0x0060,
  INTC_RESP_REG1 = 0x0064,
  INTC_RESP_REG2 = 0x0068,
  INTC_FF_REG0 = 0x0070,
  INTC_FF_REG1 = 0x0074,
  INTC_FF_REG2 = 0x0078,
  INTC_PRIO_REG0 = 0x0080,
  INTC_PRIO_REG1 = 0x0084,
  INTC_PRIO_REG2 = 0x0088,
  INTC_PRIO_REG3 = 0x008C,
  INTC_PRIO_REG4 = 0x0090, 
};

static inline void intc_write_reg(u32 value, enum intc_reg_e reg) {
  *(volatile u32*)(INTC_BASE+reg) = value;
}

static inline u32 intc_read_reg(enum intc_reg_e reg) {
  return *(volatile u32*)(INTC_BASE+reg);
}

void (*vector_table[96])();
void (*user_handlers[96])(u8) = {0};

// Normal handler, goes back to PC 
void __attribute__((interrupt)) intc_normal_interrupt_handler(void) {
  u32 saved_mask[3];
  saved_mask[0] = intc_read_reg(INTC_MASK_REG0);
  saved_mask[1] = intc_read_reg(INTC_MASK_REG1);
  saved_mask[2] = intc_read_reg(INTC_MASK_REG2);
  intc_write_reg(~0x0, INTC_MASK_REG0);
  intc_write_reg(~0x0, INTC_MASK_REG1);
  intc_write_reg(~0x0, INTC_MASK_REG2);

  LOG_DEBUG("INTERRUPT");
  i8 interrupt_id = get_current_interrupt();
  if (interrupt_id == -1) {
    LOG_ERROR("No interrupt id found");
    goto end;
  }
  u8 s[10];
  if (interrupt_id > 95) {
    LOG_ERROR("Could not handle interrupt ", false);
    if (int32_to_ascii(interrupt_id, s, 10) != s) {
      LOG_PRINT("CLDNTCONV");
    } else {
      LOG_PRINT(s);
    }
    LOG_PRINT(", invalid number\n");
    goto end;
  }
  void (*handler)(u8) = user_handlers[interrupt_id];
  if (handler == NULL) {
    LOG_ERROR("Could not handle interrupt ", false);
    if (int32_to_ascii(interrupt_id, s, 10) != s) {
      LOG_PRINT("CLDNTCONV");
    } else {
      LOG_PRINT(s);
    }
    LOG_PRINT(", handler is null\n");
    goto end;
  }

  handler(interrupt_id);

  end:
  intc_write_reg(saved_mask[0], INTC_MASK_REG0);
  intc_write_reg(saved_mask[1], INTC_MASK_REG1);
  intc_write_reg(saved_mask[2], INTC_MASK_REG2);
}


error_code_e intc_init() {
  // Disable all interrupts
  intc_write_reg(0, INTC_EN_REG0);
  intc_write_reg(0, INTC_EN_REG1);
  intc_write_reg(0, INTC_EN_REG2);
  // Only privileged mode can access intc registers
  intc_write_reg(0x1, INTC_PROT_EN_REG);

  if (memset32((u32)intc_normal_interrupt_handler, vector_table, 96) != vector_table) {
    return ERRC_INTC_VECTOR_TABLE_INIT;
  }
  intc_write_reg((u32)vector_table, INTC_BASE_ADDR_REG);
  return ERRC_NONE;
  // All interrupts are level 0 (lowest priority)
  intc_write_reg(0, INTC_PRIO_REG0);
  intc_write_reg(0, INTC_PRIO_REG1);
  intc_write_reg(0, INTC_PRIO_REG2);
  intc_write_reg(0, INTC_PRIO_REG3);
  intc_write_reg(0, INTC_PRIO_REG4);
  // Set all interrupts to IRQ
  intc_write_reg(0, INTC_IRQ_TYPE_SEL0);
  intc_write_reg(0, INTC_IRQ_TYPE_SEL1);
  intc_write_reg(0, INTC_IRQ_TYPE_SEL2);
}

// gets an active interrupt (the one with the lowest index)
// returns -1 on error or no interrupt
i8 get_current_interrupt() {
  void* vec_addr = (void*)intc_read_reg(INTC_VECTOR_REG);
  if (vec_addr < (void*)vector_table) {
    return -1;
  }
  u32 current_int = (((u32)vec_addr) - ((u32)vector_table)) / 4;
  if (current_int > 95) {
    return -1;
  }
  return current_int;
}

error_code_e intc_set_handler(enum intc_vec_e vector, void (*handler)(u8)) {
  if (handler == NULL) {
    return ERRC_NULL_PTR;
  }
  user_handlers[vector] = handler;
  return ERRC_NONE;
}

error_code_e intc_mask(enum intc_vec_e vector) {
  u32 x;
  switch (vector / 32) {
    case 0:
      x = intc_read_reg(INTC_MASK_REG0);
      x |= 1<<(vector%32);
      intc_write_reg(x, INTC_MASK_REG0);
      break;
    case 1:
      x = intc_read_reg(INTC_MASK_REG1);
      x |= 1<<(vector%32);
      intc_write_reg(x, INTC_MASK_REG1);
      break;
    case 2:
      x = intc_read_reg(INTC_MASK_REG2);
      x |= 1<<(vector%32);
      intc_write_reg(x, INTC_MASK_REG2);
      break;
    default:
      return ERRC_INTC_INVALID_VECTOR;
  }
  return ERRC_NONE;
}

error_code_e intc_unmask(enum intc_vec_e vector) {
  u32 x;
  switch (vector / 32) {
    case 0:
      x = intc_read_reg(INTC_MASK_REG0);
      x &= ~(1<<(vector%32));
      intc_write_reg(x, INTC_MASK_REG0);
      break;
    case 1:
      x = intc_read_reg(INTC_MASK_REG1);
      x &= ~(1<<(vector%32));
      intc_write_reg(x, INTC_MASK_REG1);
      break;
    case 2:
      x = intc_read_reg(INTC_MASK_REG2);
      x &= ~(1<<(vector%32));
      intc_write_reg(x, INTC_MASK_REG2);
      break;
    default:
      return ERRC_INTC_INVALID_VECTOR;
  }
  return ERRC_NONE;
}


error_code_e intc_enable(enum intc_vec_e vector) {
  enum intc_reg_e reg;
  switch (vector/32) {
    case 0:
      reg = INTC_EN_REG0;
      break;
    case 1:
      reg = INTC_EN_REG1;
      break;
    case 2:
      reg = INTC_EN_REG2;
      break;
    default:
      return ERRC_INTC_INVALID_VECTOR;
  }
  *(volatile u32*)(INTC_BASE+reg) |= 1<<(vector%32);
  return ERRC_NONE;
}

error_code_e intc_disable(enum intc_vec_e vector) {
  enum intc_reg_e reg;
  switch (vector/32) {
    case 0:
      reg = INTC_EN_REG0;
      break;
    case 1:
      reg = INTC_EN_REG1;
      break;
    case 2:
      reg = INTC_EN_REG2;
      break;
    default:
      return ERRC_INTC_INVALID_VECTOR;
  }
  *(volatile u32*)(INTC_BASE+reg) &= ~(1<<(vector%32));
  return ERRC_NONE;
}








