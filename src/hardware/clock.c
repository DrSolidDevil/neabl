#include "clock.h"
#include "../common/types.h"

inline void ccm_set_reg(enum ccm_registers_e reg, u32 value) {
  *(volatile u32*)(CCM_BASE+reg) = value;
}

// values for avoiding head ache
void clock_init() {
  ccm_set_reg(CCM_REG_PLL1, STD_CLK_PLL1_REG|CCM_PLL_ON);
  ccm_set_reg(CCM_REG_PLL5_DDR, STD_CLK_PLL5_REG|CCM_PLL_ON);
  ccm_set_reg(CCM_REG_PLL6_NC, STD_CLK_PLL6_REG|CCM_PLL_ON);
  ccm_set_reg(CCM_REG_CPU_AHB_APB0, STD_CLK_CPU_APB0_AHB_REG);
  // It is said that after a the cpu clock source is changed it can take up to 8 cycles.
  // Thus we wait for a bit.
  for (volatile u8 i = 0; i<100; ++i);

  ccm_set_reg(CCM_REG_SD0_CLK, STD_CLK_SD0_REG);

  // Turn on for SDRAM
  ccm_set_reg(CCM_REG_AXI_GATING, 0x1);
  // Turn on for SDRAM and SD0 
  ccm_set_reg(CCM_REG_AHB_GATING0, 1<<14|1<<8);
  // Turn on for UART0
  ccm_set_reg(CCM_REG_APB1_GATING,1<<16);
}
