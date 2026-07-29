#include "hardware.h"
/*

void hw_init(void) {
  // Insert hardware stuff, e.g. DRAM
  // the kernel is responsible for caching
  //hw_mmc_dma_init();
}


struct DMADescriptor {
  u32 flags;
  u32 buffer_size;
  void* buffer_address;
  struct DMADescriptor* next_descriptor;
};
*/

/*
* chain: When set, this bit indicates that the second address
* in descriptor is the next descriptor address
* first: indicates that this is the first descriptor
* last: indicates that this is the last descriptor
* disable_int_on_completion: When set, this bit will prevent the setting of the
* TX/RX interrupt bit of the IDMAC status register for
* data that ends in the buffer pointed to by this descriptor
*/
/*
static inline struct DMADescriptor create_dma_descriptor(bool chain, bool first, bool last, bool disable_int_on_completion,
                                                         u32 buffer_size, void* buffer_address,
                                                         struct DMADescriptor* next_descriptor) {
  // Since this is an inline function can we do a bunch of static asserts
  // Ensures value does not use bits above 12
  STATIC_ASSERT((buffer_size & ~0x1fff) == 0);
  STATIC_ASSERT(last || buffer_address != NULL);
  // Buffer size has to be a multiple of 4
  STATIC_ASSERT(buffer_size % 4 == 0);
  // Buffer is word aligned (DMA ignores DES2[1:0])
  STATIC_ASSERT((*(u32*)&buffer_address) % 4 == 0);
  return (struct DMADescriptor){
    .flags = chain<<4 | first<<3 | last<<2 | disable_int_on_completion<<1,
    .buffer_size = buffer_size,
    .buffer_address = buffer_address,
    .next_descriptor = next_descriptor
  };
}

// Create a continous DMA descriptor list for a continous buffer
// The buffer must be a multiple of desc_size
// desc_size must 2^n <= 0x1fff
static inline void create_continous_full_dma_descriptor_list(bool disable_int_on_completion,
                                                        u32 buffer_size, u8* buffer,
                                                        struct DMADescriptor* descriptor_list_base,
                                                        u16 desc_size
                                                      ) {
  // Buffer size has to be a multiple of 4
  // Buffer is word aligned (DMA ignores DES2[1:0])
  STATIC_ASSERT((*(u32*)&buffer_address) % 4 == 0);
  // Desc size is a power of two
  STATIC_ASSERT(desc_size & (desc_size - 1) == 0);
  // Desc size is within limit
  STATIC_ASSERT((desc_size & ~0x1fff) == 0);
  // Buffer size is a multiple of the descriptor size
  STATIC_ASSERT(buffer_size % desc_size == 0);

  u8* current_buffer_address = buffer;
  for (u16 i = 0; i<buffer_size/desc_size; ++i) {
    descriptor_list_base[i] = create_dma_descriptor(true, false, false,
                                                    disable_int_on_completion,
                                                    desc_size,
                                                    current_buffer_address,
                                                    &descriptor_list_base[i+1]);
    current_buffer_address += desc_size;
  }
  descriptor_list_base[0].flags |= 1<<3;
  descriptor_list_base[buffer_size/desc_size-1].flags |= 1<<2;
}



#define SD0_BASE_ADDR 0x01c0f000
#define SD_GCTL 0x00
#define SD_CKCR 0x04
#define SD_TMOR 0x08
// Bus width, The cubieboard uses 4 bits for SD0
#define SD_BWDR 0x0C
#define SD_BKSR 0x10
#define SD_BYCR 0x14
#define SD_CMDR 0x18
#define SD_CAGR 0x1c
#define SD_RESP0 0x20
#define SD_RESP1 0x24
#define SD_RESP2 0x28
#define SD_RESP3 0x2C
#define SD_IMKR 0x30
#define SD_MISR 0x34
#define SD_RISR 0x38
#define SD_STAR 0x3C
#define SD_FWLR 0x40
#define SD_FUNS 0x44
#define SD_DMAC 0x80
#define SD_DLBA 0x84
#define SD_IDST 0x88
#define SD_IDIE 0x8c
#define SD_FIFO 0x100

#define SD_GTCL_FIFO_AC_MOD_AHB (1<<31)
#define SD_GTCL_FIFO_AC_MOD_DMA 0x0
#define SD_GTCL_DDR_MOD_SEL_SDR 0x0
#define SD_GTCL_DDR_MOD_SEL_DDR (1<<10)
#define SD_GTCL_ENABLE_DEBOUNCE (1<<8)
#define SD_GTCL_ENABLE_DMA (1<<5)
#define SD_GTCL_ENABLE_INT (1<<4)
#define SD_GTCL_DMA_RESET (1<<2)
#define SD_GTCL_FIFO_RESET (1<<1)
#define SD_GTCL_SOFTWARE_RESET 0x1

#define SD_CKCR_CCLK_CTRL_ALWAYS_ON 0x0
#define SD_CKCR_CCLK_CTRL_OFF_WHEN_IDLE (1<<17)
#define SD_CKCR_CCLK_ENABLE (1<<16)

#define SD_CMDR_RESP_RCV_COMMAND_WITH_RESPONSE (1<<6)
#define SD_CMDR_RESP_RCV_COMMAND_WITHOUT_RESPONSE 0x0
#define SD_CMDR_LONG_RESP_SHORT_RESPONSE 0x0
#define SD_CMDR_LONG_RESP_LONG_RESPONSE (1<<7)
#define SD_CMDR_DATA_TRANS_WITH_DATA_TRANSFER (1<<9)
#define SD_CMDR_TRANS_DIR_READ 0x0
#define SD_CMDR_TRANS_DIR_WRITE (1<<10)
#define SD_CMDR_TRANS_MODE_BLOCK 0x0
#define SD_CMDR_TRANS_MODE_STREAM (1<<11)
#define SD_CMDR_STOP_CMD_FLAG_SEND_STOP (1<<12)
#define SD_CMDR_STOP_CMD_FLAG_DONT_SEND_STOP 0x0
#define SD_CMDR_WAIT_PRE_OVER_SEND_DIRECT 0x0
#define SD_CMDR_WAIT_PRE_OVER_WAIT (1<<13)
#define SD_CMDR_STOP_ABT_CMD_NORMAL 0x0
#define SD_CMDR_STOP_ABT_CMD_STOP (1<<14)
#define SD_CMDR_SEND_INIT_SEQ_NORMAL 0x0
#define SD_CMDR_SEND_INIT_SEQ_SEND_INIT (1<<15)
#define SD_CMDR_LOAD (1<<31)

#define SD_COMMAND_READ_MULTIPLE_BLOCKS 18
#define SD_COMMAND_SET_BLOCKLEN 16

void hw_mmc_dma_init(void) {
  // Ensure AHB bus clock is more than 10 or equal to 10 MHz (1/10 CCLK)


  // For now only SDR mode
  // Global interrupt disabled
  // 
  *(volatile u32*)(SD0_BASE_ADDR+SD_GCTL) = SD_GTCL_FIFO_AC_MOD_DMA | SD_GTCL_DDR_MOD_SEL_SDR
                                            | SD_GTCL_ENABLE_DEBOUNCE | SD_GTCL_ENABLE_DMA
                                            | SD_GTCL_ENABLE_INT;    

  *(volatile u32*)(SD0_BASE_ADDR+SD_CKCR) = SD_CKCR_CCLK_CTRL_ALWAYS_ON | SD_CKCR_CCLK_ENABLE; 
  // Set to 4-bit mode
  *(volatile u32*)(SD0_BASE_ADDR+SD_BWDR) = 0x1;

  // Set block size to 512B
  *(volatile u32*)(SD0_BASE_ADDR+SD_BKSR) = 512;
   
  // Set block length on SD card to 512B
  *(volatile u32*)(SD0_BASE_ADDR+SD_CAGR) = 512;
  *(volatile u32*)(SD0_BASE_ADDR+SD_CMDR) = SD_COMMAND_SET_BLOCKLEN
                                            | SD_CMDR_RESP_RCV_COMMAND_WITH_RESPONSE
                                            | SD_CMDR_LONG_RESP_SHORT_RESPONSE
                                            | SD_CMDR_STOP_CMD_FLAG_DONT_SEND_STOP
                                            | SD_CMDR_WAIT_PRE_OVER_SEND_DIRECT
                                            | SD_CMDR_LOAD;

}



#define INTC_VEC_TABLE_PTR ((void (***)(void)) 0x01c20400)
// If A10 is running at 1 GHz then it will spin for approximately 1 second.
#define SD_AWAIT_INT_SPIN 1000000000;
error_code_e hw_mmc_dma_read(u32 lba, u16 blocks, u8* buffer) {
  create_continous_full_dma_descriptor_list(false,
                                             blocks*512, buffer,
                                              SD_DMA_DESCRIPTOR_BASE,
                                               512);
  *(volatile void**)(SD0_BASE_ADDR+SD_DLBA) = SD_DMA_DESCRIPTOR_BASE;  
  // Spin until previous command is sent
  while ((*(volatile u32*)(SD0_BASE_ADDR+SD_CMDR) & 1<<31) != 0); 
  *(volatile u32*)(SD0_BASE_ADDR+SD_CAGR) = lba;
  *(volatile u32*)(SD0_BASE_ADDR+SD_CMDR) = SD_COMMAND_READ_MULTIPLE_BLOCKS
                                            | SD_CMDR_RESP_RCV_COMMAND_WITH_RESPONSE
                                            | SD_CMDR_LONG_RESP_SHORT_RESPONSE
                                            | SD_CMDR_DATA_TRANS_WITH_DATA_TRANSFER
                                            | SD_CMDR_TRANS_DIR_READ
                                            | SD_CMDR_TRANS_MODE_BLOCK
                                            | SD_CMDR_STOP_CMD_FLAG_SEND_STOP
                                            | SD_CMDR_WAIT_PRE_OVER_SEND_DIRECT
                                            | SD_CMDR_LOAD;

  void (*sd0_vector)() = (*INTC_VEC_TABLE_PTR)[32];
  // GCC extension labels as values
  (*INTC_VEC_TABLE_PTR)[32] = &&stop_spin;
  // Spin until interrupt
  for (u32 i = 0; i<SD_AWAIT_INT_SPIN);
  // 99% chance something went wrong
  return ERRC_MMC_READ_FAILED;
  stop_spin:
  // restore old vector
  (*INTC_VEC_TABLE_PTR)[32] = sd0_vector;
  u32 interrupt_mask = *(volatile u32*)(SD0_BASE_ADDR+SD_MISR);
  if (interrupt_mask & 3) {
    return ERRC_NONE;
  } else {
      return ERRC_MMC_READ_FAILED;
  }
}



*/
