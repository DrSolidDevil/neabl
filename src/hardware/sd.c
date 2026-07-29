#include "sd.h"
#include "../utils/log.h"
#include "intc.h"
#include "../common/string.h"
#include "../common/units.h"

#define SD0_BASE 0x01c0f000
enum sd_reg_e {
  SD_GCTL = 0x0,
  SD_CKCR = 0x4,
  SD_BWDR = 0xc,
  SD_CMDR = 0x18,
  SD_CAGR = 0x1c,
  SD_RESP0 = 0x20,
  SD_RESP1 = 0x24,
  SD_RESP2 = 0x28,
  SD_RESP3 = 0x2c,
  SD_INTMASK = 0x30,
  SD_RINTSTS = 0x38,
  SD_STAR = 0x3c,
  SD_BUS_MODE = 0x80,
  SD_DLBA = 0x84,
  SD_DSTS = 0x88,
  SD_IDIE = 0x8c,
  SD_FIFO = 0x100,
};

static void parse_cid(struct SDResponse response, struct SDCardInfo* card_info) {
  card_info->cid.mid = response.long_data[3] >> 24;
  card_info->cid.psn = (response.long_data[0]>>24)|((response.long_data[1]&0xffffff)<<8);
  card_info->cid.pnm[0] = response.long_data[3] & 0xff;
  card_info->cid.pnm[1] = (response.long_data[2]>>24) & 0xff;
  card_info->cid.pnm[2] = (response.long_data[2]>>16) & 0xff;
  card_info->cid.pnm[3] = (response.long_data[2]>>8) & 0xff;
  card_info->cid.pnm[4] = response.long_data[2] & 0xff;
  card_info->cid.prv.n = (response.long_data[1] >> 24) & 0xf0;
  card_info->cid.prv.m = (response.long_data[1] >> 24) & 0x0f;
  card_info->cid.oid[0] = (response.long_data[3] >> 16) & 0xff;
  card_info->cid.oid[1] = (response.long_data[3] >> 8) & 0xff;
  card_info->cid.mdt.year = (response.long_data[0] >> 12) & 0xff;
  card_info->cid.mdt.month = (response.long_data[0] >> 8) & 0xf;
}

static void parse_csd(struct SDResponse response, struct SDCardInfo* card_info) {

  card_info->csd.read_bl_len = (response.long_data[2]>>16)&0xf;  
  card_info->csd.write_bl_len = (response.long_data[2]>>22)&0xf;  
  card_info->csd.dsr_imp = (response.long_data[2]>>12);
  card_info->csd.erase_blk_en = (response.long_data[1]>>14);
  if ((response.long_data[3] >> 30) == 1) {
    u32 c_size = (response.long_data[1]>>12) | ((response.long_data[2]&0xf)); 
    card_info->card_size = (c_size+1) * 512 * KiB;
  } else {
    u32 c_size = (response.long_data[1]>>20) | ((response.long_data[2]&0x3ff)); 
    u8 c_size_mult = (response.long_data[1] >> 15) & 0x7;
    //card_info->card_size = (1<<(c_size_mult+2));
    //card_info->card_size = (c_size+1);
    card_info->card_size = (c_size+1)*(1<<(c_size_mult+2)) * (1<<(card_info->csd.read_bl_len));
  }
  card_info->csd.sector_size = (response.long_data[1]>>7)&0x7f;
}

error_code_e sd_init(struct SDHostInfo host_info, struct SDCardInfo* card_info) {
  // AHB, SDR, disable DMA, global interrupt enable, 
  *(volatile u32*)(SD0_BASE+SD_GCTL) = (1<<31)|(0<<10)|(0<<5)|(1<<4);

  // Set bus width to 4 bits
  *(volatile u32*)(SD0_BASE+SD_BWDR) = 1;

  
  struct SDResponse response;

  // Card reset
  // After resetting with CMD0 all cards get the RCA 0x0000
  sd_send_command(SD_CMD0_GO_IDLE_STATE, 0);


  // Operating condition validation
  // If response then it is SDHC 
  // If there is not response then it is SDSC
  // However we don't need to check if there is a response with interrupt handling.
  // Since ACMD41 will return a CCS bit which if it is 1 then the card is SDHC else SDSC
  // SD_ARG_CMD8_VHS_27_TO_36 | SD_ARG_CMD8_REC_CHECK_PATTERN
  response = sd_send_command(SD_CMD8_SEND_IF_COND,
                             0x1aa);
  if ((response.short_data & 0xff) != SD_ARG_CMD8_REC_CHECK_PATTERN) {
    return ERRC_SD_BAD_RESPONSE;
  }
  if ((response.short_data & 0xf00) != SD_ARG_CMD8_VHS_27_TO_36) {
    return ERRC_SD_INCOMPATIBLE;
  }


  // Since the cards have been reset the RCA is 0x0000
  response = sd_send_command(SD_CMD55_APP_CMD, 0);
  if ((response.short_data & SD_CARD_STATUS_ANY_RESULTING_ERROR_MASK) != 0) {
    return ERRC_SD_STATUS_ERROR;
  } 

  intc_set_handler(INTC_VEC_SD0, &&int1);
  intc_enable(INTC_VEC_SD0);
  // To actually initialize the card the voltage window field (bit 23-0) must not
  // be zero else it is called "inquiry CMD41" and is used for getting the OCR
  // Future calls to ACMD41 shall have a voltage window field equal to that of the first ACMD41
  // If card is not SDSC then the HCS [30] is set to 1.
  response = sd_send_command(SD_ACMD41_SEND_OP_COND,
                             (host_info.voltage_window_field << 8) |
                             ((card_info->card_type != SD_CARD_TYPE_SDSC)<<30));

  // No response if voltage is incompatible
  volatile u8 err = false;
  goto next2;

  int1:
  if (*(volatile u32*)(SD0_BASE+SD_RINTSTS) == (1<<1)) {
    err = 1;
  } else {
    err = 2;
  } 
  *(volatile u32*)(SD0_BASE+SD_RINTSTS) = 0;
  __asm__ volatile ("bx lr");

  next2:
  // Spin for a while to see in no response occurs.
  for (volatile u32 i = 0; i<100000 && !err; ++i); 
  if (err == 1) {
    return ERRC_SD_INCOMPATIBLE;
  } else if (err == 2) {
    return ERRC_SD_UNEXPECTED_INTERRUPT;
  }
  intc_disable(INTC_VEC_SD0);
  card_info->ocr_supported_voltages = (response.short_data >> 8);
  card_info->card_type = response.short_data & (1<<30) ? SD_CARD_TYPE_SDHC : SD_CARD_TYPE_SDSC;
  
  response = sd_send_command(SD_CMD2_ALL_SEND_CID, 0);
  // Now in identification state
  parse_cid(response, card_info);

  response = sd_send_command(SD_CMD3_SEND_RELATIVE_ADDR, 0);
  if ((response.short_data & 0xe0) != 0) {
    return ERRC_SD_STATUS_ERROR;
  }
  card_info->rca = response.short_data >> 16;
  // Now in stand-by state

  response = sd_send_command(SD_CMD9_SEND_CSD, card_info->rca<<16);
  parse_csd(response, card_info);


  response = sd_send_command(SD_CMD7_SELECT_CARD, card_info->rca<<16);
  if (response.short_data & SD_CARD_STATUS_ANY_RESULTING_ERROR_MASK) {
    return ERRC_SD_STATUS_ERROR;
  }
  sd_send_command(SD_CMD16_SET_BLOCK_LEN, 512);
  card_info->block_length = 512;


  return ERRC_NONE;
};


error_code_e sd_read_block(struct SDCardInfo* card_info, u32 blk_addr, void* dest) {
  u32 arg;
  // SDSC is byte addressed while SDHC is block addressed
  switch(card_info->card_type) {
    case SD_CARD_TYPE_SDSC:
      arg = blk_addr*card_info->block_length;
      break;
    case SD_CARD_TYPE_SDHC:
      if (card_info->block_length != 512) {
        return ERRC_SD_INVALID_CARD_INFO;
      }
      arg = blk_addr;
      break;
    case SD_CARD_TYPE_UNKNOWN:
    default:
      return ERRC_SD_INVALID_CARD_INFO;
  }
  sd_send_command(SD_CMD17_READ_SINGLE_BLOCK, arg);
  for (u8 i = 0; i<128; ++i) {
    ((u32*)dest)[i] = *(volatile u32*)(SD0_BASE+SD_FIFO);
  }
  return ERRC_NONE;
}

error_code_e sd_read_multiple_blocks(struct SDCardInfo* card_info, u32 blk_addr, size_t count, void* dest) {
  for (size_t i = 0; i<count; ++i) {
    error_code_e e = sd_read_block(card_info, blk_addr+i, dest+i*512);
    if (e != ERRC_NONE) {
      return e;
    }
  }

  return ERRC_NONE;
}


struct SDResponse sd_send_command(enum sd_command_e command, u32 argument) {
  *(volatile u32*)(SD0_BASE+SD_CAGR) = argument;
  *(volatile u32*)(SD0_BASE+SD_CMDR) = command | (1<<31);
  
  struct SDResponse response;
  response.none = (command & (1<<6)) == 0;
  if (response.none) {
    return response;
  }

  response.is_long = command & (1<<7);
  if (response.is_long) {
    response.long_data[0] = *(u32*)(SD0_BASE+SD_RESP0);   
    response.long_data[1] = *(u32*)(SD0_BASE+SD_RESP1);   
    response.long_data[2] = *(u32*)(SD0_BASE+SD_RESP2);   
    response.long_data[3] = *(u32*)(SD0_BASE+SD_RESP3);   
  } else {
    response.short_data = *(u32*)(SD0_BASE+SD_RESP0);
  }
  return response;
}




