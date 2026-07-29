#ifndef NEABL_HARDWARE_CLOCK_H
#define NEABL_HARDWARE_CLOCK_H
#include "../common/types.h"
#include "../common/units.h"
#include "../common/ops.h"
#include "../common/bitops.h"

#define CCM_BASE 0x01C20000

enum ccm_registers_e {
  CCM_REG_PLL1 = 0x0,
  CCM_REG_PLL5_DDR = 0x20,
  CCM_REG_PLL6_NC = 0x28,
  CCM_REG_OSC24M = 0x50,
  CCM_REG_CPU_AHB_APB0 = 0x54,
  CCM_REG_APB1 = 0x58,
  CCM_REG_AXI_GATING = 0x5c,
  CCM_REG_AHB_GATING0 = 0x60,
  CCM_REG_AHB_GATING1 = 0x64,
  CCM_REG_APB0_GATING = 0x68,
  CCM_REG_APB1_GATING = 0x6c,
  CCM_REG_SD0_CLK = 0x88,
  // Controlls access to DRAM clock for other modules, e.g. for DMA
  CCM_REG_DRAM = 0x100,
};


/*
static const struct {
  u32 cpu;
  u32 apb0;
  u32 apb1;
  u32 ahb;
  u32 axi;
  u32 ddr;
  u32 pll5_other;
  u32 pll6;
  u32 sd0;
} std_freqs = {
  // Also determines PLL1
  .cpu = 400 * MHz,
  .axi = 200 * MHz,
  .ahb = 200 * MHz,
  .apb0 = 100 * MHz,
  .apb1 = 1 * MHz,
  .ddr = 400 * MHz,
  .pll5_other = 300 * MHz,
  .pll6 = 600 * MHz,
  .sd0 = 200 * MHz,
};
*/

enum {
  // Also determines PLL1
  FREQ_CPU = 400 * MHz,
  FREQ_AXI = 200 * MHz,
  FREQ_AHB = 200 * MHz,
  FREQ_APB0 = 100 * MHz,
  FREQ_APB1  = 1 * MHz,
  FREQ_DDR = 400 * MHz,
  FREQ_PLL5_OTHER = 300 * MHz,
  FREQ_PLL6 = 600 * MHz,
  FREQ_SD0 = 200 * MHz,
};
/*
#define SA_DIVISIBLE(src, tgt) _Static_assert(std_freqs.src % std_freqs.tgt == 0, #src" is not divisible by "#tgt);
#define SA_DIVISOR_IN_RANGE(src, tgt, min, max) SA_DIVISIBLE(src,tgt)_Static_assert(std_freqs.src / std_freqs.tgt >= min && std_freqs.src / std_freqs.tgt <= max, "divisor is outside of range");
#define SA_DIVISOR_ISPWR2(src, tgt) _Static_assert(cops_ispwr2(std_freqs.src / std_freqs.tgt), "divisor is not a power of two");
#define SA_FRQ_IN_RANGE(frq, min, max) _Static_assert(min*MHz<=std_freqs.frq && std_freqs.frq<=max*MHz, #frq" has to be in range "#min"-"#max" MHz");
*/

#define SA_DIVISIBLE(src, tgt) _Static_assert(src % tgt == 0, #src" is not divisible by "#tgt);
#define SA_DIVISOR_IN_RANGE(src, tgt, min, max) SA_DIVISIBLE(src,tgt)_Static_assert(src / tgt >= min && src / tgt <= max, "divisor is outside of range");
#define SA_DIVISOR_ISPWR2(src, tgt) _Static_assert(cops_ispwr2(src / tgt), "divisor is not a power of two");
#define SA_FRQ_IN_RANGE(frq, min, max) _Static_assert(min*MHz<=frq && frq<=max*MHz, #frq" has to be in range "#min"-"#max" MHz");

SA_DIVISOR_IN_RANGE(FREQ_CPU, FREQ_AXI, 1, 4)
SA_FRQ_IN_RANGE(FREQ_CPU, 1, 1200)

SA_DIVISOR_IN_RANGE(FREQ_AXI, FREQ_AHB, 1, 8)
SA_DIVISOR_ISPWR2(FREQ_AXI, FREQ_AHB)
SA_FRQ_IN_RANGE(FREQ_AHB, 1, 276)

SA_DIVISOR_IN_RANGE(FREQ_AHB, FREQ_APB0, 2, 8)
SA_DIVISOR_ISPWR2(FREQ_AHB, FREQ_APB0)
SA_FRQ_IN_RANGE(FREQ_APB0, 1, 138)

#undef SA_DIVISIBLE
#undef SA_DIVISOR_IN_RANGE
#undef SA_DIVISOR_ISPWR2
#undef SA_FRQ_IN_RANGE

/*
struct PLL {
  u32 reg;
  u32 tuning_reg;
  u32 frequency;
};

#define CCM_PLL_ON (1<<31)


#define PLL_CALCN(n) (n<<8)
#define PLL_CALCK(k) ((k-1)<<4)
#define PLL_CALCM(m) (m-1)
#define PLL_CALCP(p) (cbitops_ctz(p)<<16)
#define PLL_GETN(pll) ((std_clk_values.pll.reg&0x1f00)>>8)
#define PLL_GETK(pll) (((std_clk_values.pll.reg&0x30)>>4)+1)
#define PLL_GETM(pll) ((std_clk_values.pll.reg&0x3)+1)
#define PLL_GETP(pll) (1<<(((std_clk_values.pll.reg>>16)&0x3)))

#define CLK_CALCM(m) (m-1)
#define CLK_CALCN(n) (cbitops_ctz(n)<<16)
#define CLK_GETM(reg) ((std_clk_values.reg&0xf)+1)
#define CLK_GETN(reg) (1<<(((std_clk_values.reg>>16)&0x3)))

static const struct {
  struct PLL pll1;
  struct {
    u32 reg;
    u32 other_frequency;
    u32 ddr_frequency;
    u32 tuning_reg;
  } pll5;
  struct PLL pll6;
  u32 cpu_ahb_apb0_reg;
  u32 apb1_reg;
  u32 sd0_clk_reg;
} std_clk_values = {
  .pll1 = {
    .frequency = std_freqs.cpu,
    .reg = PLL_CALCM(3)|PLL_CALCK(2)|PLL_CALCN(25)|PLL_CALCP(1),
  },
  .pll5 = {
    .reg = PLL_CALCM(3)|PLL_CALCK(2)|PLL_CALCN(25)|PLL_CALCP(4),
    .ddr_frequency = std_freqs.ddr,
    .other_frequency = std_freqs.pll5_other,
    .tuning_reg = 0x0,
  },
  .pll6 = {
    .reg = PLL_CALCM(1)|PLL_CALCK(2)|PLL_CALCN(25),
    .tuning_reg = 0x0,
    .frequency = std_freqs.pll6,
  },
  // CPU uses PLL1
  .cpu_ahb_apb0_reg = (0x2<<16)
                      | (cbitops_ctz(std_freqs.ahb/std_freqs.apb0)<<8)
                      | (cbitops_ctz(std_freqs.axi/std_freqs.ahb)<<4)
                      | (std_freqs.cpu/std_freqs.axi-1),
  // Uses OSC24M
  .apb1_reg = (0x0<<24)|CLK_CALCN(1)|(24-1),
  // SD0 uses PLL6
  .sd0_clk_reg = CLK_CALCM(3)|CLK_CALCN(1)|(0x1<<24),
  
};



_Static_assert(std_clk_values.pll1.frequency==(24*MHz*PLL_GETN(pll1)*PLL_GETK(pll1)
               /(PLL_GETM(pll1)*PLL_GETP(pll1))), "Incorrect value in PLL1");

_Static_assert(std_clk_values.pll5.ddr_frequency==(24*MHz*PLL_GETN(pll5)*PLL_GETK(pll5)
               /PLL_GETM(pll5)), "Incorrect value in PLL5 (DDR)");
_Static_assert(std_clk_values.pll5.other_frequency==(24*MHz*PLL_GETN(pll5)*PLL_GETK(pll5)
               /PLL_GETP(pll5)), "Incorrect value in PLL5 (Other)");

_Static_assert(std_clk_values.pll6.frequency==(24*MHz*PLL_GETN(pll6)*PLL_GETK(pll6)/2), "Incorrect value in PLL6");

_Static_assert(240*MHz <= 24*MHz*PLL_GETN(pll6)*PLL_GETK(pll6) && 24*MHz*PLL_GETN(pll6)*PLL_GETK(pll6) <= 2 * GHz,"Incorrect value in PLL6");

_Static_assert(std_clk_values.pll6.frequency/CLK_GETN(sd0_clk_reg)/CLK_GETM(sd0_clk_reg)==std_freqs.sd0, "Incorrect value in SD0 clock register");

_Static_assert(std_freqs.apb1==24*MHz/CLK_GETN(apb1_reg)/((std_clk_values.apb1_reg&0x1f)+1), "Incorrect value in APB1");
*/

#define CCM_PLL_ON (1<<31)


#define PLL_CALCN(n) (n<<8)
#define PLL_CALCK(k) ((k-1)<<4)
#define PLL_CALCM(m) (m-1)
#define PLL_CALCP(p) (cbitops_ctz(p)<<16)
#define PLL_GETN(pll) ((pll&0x1f00)>>8)
#define PLL_GETK(pll) (((pll&0x30)>>4)+1)
#define PLL_GETM(pll) ((pll&0x3)+1)
#define PLL_GETP(pll) (1<<(((pll>>16)&0x3)))

#define CLK_CALCM(m) (m-1)
#define CLK_CALCN(n) (cbitops_ctz(n)<<16)
#define CLK_GETM(reg) ((reg&0xf)+1)
#define CLK_GETN(reg) (1<<(((reg>>16)&0x3)))

enum {
  STD_CLK_PLL1_FREQ = FREQ_CPU,
  STD_CLK_PLL1_REG = PLL_CALCM(3)|PLL_CALCK(2)|PLL_CALCN(25)|PLL_CALCP(1),
  STD_CLK_PLL5_REG = PLL_CALCM(3)|PLL_CALCK(2)|PLL_CALCN(25)|PLL_CALCP(4),
  STD_CLK_PLL5_DDR = FREQ_DDR,
  STD_CLK_PLL5_OTHER = FREQ_PLL5_OTHER,
  STD_CLK_PLL6_REG = PLL_CALCM(1)|PLL_CALCK(2)|PLL_CALCN(25),
  STD_CLK_PLL6_FREQ = FREQ_PLL6,
  // CPU uses PLL1
  STD_CLK_CPU_APB0_AHB_REG = (0x2<<16)
                      | (cbitops_ctz(FREQ_AHB/FREQ_APB0)<<8)
                      | (cbitops_ctz(FREQ_AXI/FREQ_AHB)<<4)
                      | (FREQ_CPU/FREQ_AXI-1),
  // Uses OSC24M
  STD_CLK_APB1_REG = (0x0<<24)|CLK_CALCN(1)|(24-1),
  // SD0 uses PLL6
  STD_CLK_SD0_REG = CLK_CALCM(3)|CLK_CALCN(1)|(0x1<<24),
  
};



_Static_assert(STD_CLK_PLL1_FREQ==(24*MHz*PLL_GETN(STD_CLK_PLL1_REG)*PLL_GETK(STD_CLK_PLL1_REG)
               /(PLL_GETM(STD_CLK_PLL1_REG)*PLL_GETP(STD_CLK_PLL1_REG))), "Incorrect value in PLL1");

_Static_assert(STD_CLK_PLL5_DDR==(24*MHz*PLL_GETN(STD_CLK_PLL5_REG)*PLL_GETK(STD_CLK_PLL5_REG)
               /PLL_GETM(STD_CLK_PLL5_REG)), "Incorrect value in PLL5 (DDR)");
_Static_assert(STD_CLK_PLL5_OTHER==(24*MHz*PLL_GETN(STD_CLK_PLL5_REG)*PLL_GETK(STD_CLK_PLL5_REG)
               /PLL_GETP(STD_CLK_PLL5_REG)), "Incorrect value in PLL5 (Other)");

_Static_assert(STD_CLK_PLL6_FREQ==(24*MHz*PLL_GETN(STD_CLK_PLL6_REG)*PLL_GETK(STD_CLK_PLL6_REG)/2), "Incorrect value in PLL6");

_Static_assert(240*MHz <= 24*MHz*PLL_GETN(STD_CLK_PLL6_REG)*PLL_GETK(STD_CLK_PLL6_REG) && 24*MHz*PLL_GETN(STD_CLK_PLL6_REG)*PLL_GETK(STD_CLK_PLL6_REG) <= 2 * GHz,"Incorrect value in PLL6");

_Static_assert(STD_CLK_PLL6_FREQ/CLK_GETN(STD_CLK_SD0_REG)/CLK_GETM(STD_CLK_SD0_REG)==FREQ_SD0, "Incorrect value in SD0 clock register");

_Static_assert(FREQ_APB1==24*MHz/CLK_GETN(STD_CLK_APB1_REG)/((STD_CLK_APB1_REG&0x1f)+1), "Incorrect value in APB1");



#undef PLL_GETK
#undef PLL_GETM
#undef PLL_GETP
#undef PLL_GETN
#undef PLL_CALCK
#undef PLL_CALCM
#undef PLL_CALCN
#undef PLL_CALCP
#undef SCLK_CALCN
#undef SCLK_CALCM
#undef SCLK_GETM
#undef SCLK_GETN


void clock_init();
#endif
