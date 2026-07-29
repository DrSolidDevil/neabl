#ifndef NEABL_HARDWARE_SD_H
#define NEABL_HARDWARE_SD_H #include "../common/types.h"
#include "../error.h"
#include "../common/types.h"

// For now A10-specific implementation



// CMD with response: (1<<6)
// Long response: (1<<7)
// Data transfer: (1<<9)
// Write operation: (1<<10)
// Send STOP_TRANSMISSION automatically at the end of data transfer: (1<<12)
enum sd_command_e {
  SD_CMD0_GO_IDLE_STATE = 0,
  SD_CMD2_ALL_SEND_CID = 2 | (1<<6) | (1<<7),
  SD_CMD3_SEND_RELATIVE_ADDR = 3 | (1<<6),
  SD_CMD4_SET_DSR = 4,
  SD_CMD7_SELECT_CARD = 7 | (1<<6),
  SD_CMD8_SEND_IF_COND = 8 | (1<<6),
  SD_CMD9_SEND_CSD = 9 | (1<<6) | (1<<7),
  SD_CMD10_SEND_CID = 10 | (1<<6) | (1<<7),
  SD_CMD12_STOP_TRANSMISSION = 12 | (1<<6),
  // Sends status register except if CQ is enabled and [15]=1, then it sends task status 
  SD_CMD13_SEND_STATUS_OR_TASK_STATUS = 13 | (1<<6),
  SD_CMD15_GO_INACTIVE_STATE = 15,
  SD_CMD16_SET_BLOCK_LEN = 16 | (1<<6),
  SD_CMD17_READ_SINGLE_BLOCK = 17 | (1<<6) | (1<<9),
  SD_CMD18_READ_MULTIPLE_BLOCKS = 18 | (1<<6) | (1<<9),
  SD_CMD24_WRITE_BLOCK = 24 | (1<<10) | (1<<9) | (1<<6),
  SD_CMD27_PROGRAM_CSD = 27 | (1<<6),

  SD_CMD55_APP_CMD = 55 | (1<<6),

  SD_ACMD6_SET_BUS_WIDTH = 6 | (1<<6),
  SD_ACMD13_SD_STATUS = 13 | (1<<6),
  SD_ACMD41_SEND_OP_COND = 41 | (1<<6),
  SD_ACMD51_SEND_SCR = 51 | (1<<6),
  
  /*
  Unimplemented:
  18 read multiple blk
  25 write multiple
  32 erase wr blk start
  33 erase wr blk end
  56 gen cmd

  required 1.10: 6
  required 2.00: 8 42
  required for UHS-I: 11 19

  acmd 42
  acmd 23
  acmd 22
  */
};

// VHS argument 2.7v to 3.6v for CMD8
// Specifies which voltage the host can operate on
#define SD_ARG_CMD8_VHS_27_TO_36 0x100
// 10101010 or 0xaa is the recommended pattern but you can use whatever you want
// This part of the argument is for the least signifcant byte
#define SD_ARG_CMD8_REC_CHECK_PATTERN 0xaa





enum sd_card_status_e {
  SD_CARD_STATUS_ERROR = (1<<19),
  SD_CARD_STATUS_CC_ERROR = (1<<20),
  SD_CARD_STATUS_CARD_ECC_ERROR = (1<<21),
  SD_CARD_STATUS_CARD_ILLEGAL_COMMAND = (1<<22),
  SD_CARD_STATUS_COM_CRC_ERROR = (1<<23),
  SD_CARD_STATUS_LOCK_UNLOCK_FAILED = (1<<24),
  SD_CARD_STATUS_CARD_IS_LOCKED = (1<<25),
  SD_CARD_STATUS_WP_VIOLATION = (1<<26),
  SD_CARD_STATUS_ERASE_PARAM = (1<<27),
  SD_CARD_STATUS_ERASE_SEQ_ERROR = (1<<28),
  SD_CARD_STATUS_BLOCK_LEN_ERROR = (1<<29),
  SD_CARD_STATUS_ADDRESS_ERROR = (1<<30),
  SD_CARD_STATUS_OUT_OF_RANGE = (1<<31),

  // Any error which could have been the result of the most recent command
  SD_CARD_STATUS_ANY_RESULTING_ERROR_MASK = 0xed380000,
};

struct SDResponse {
  // has no response
  bool none;
  bool is_long;
  u8 command;
  union {
    u32 short_data;
    u32 long_data[4];
    
  };
};

// The Cubieboard has the VDD directly connected to 3.3v
// Thus we set the acceptable voltage range to 3.2-3.4 (Bits 20 and 21 shifted down to 12 and 13)
#define SD_HOST_INFO_VWF_32_TO_34 (0x3<<12)

// Host is assumed to support sdhc
struct SDHostInfo {
  // Corresponds with bits 23:8 in VDD voltage window
  u16 voltage_window_field;
};


enum sd_card_type_e {
  SD_CARD_TYPE_UNKNOWN = 0,
  SD_CARD_TYPE_SDSC = 1,
  SD_CARD_TYPE_SDHC = 2,
};

struct SDCardInfo {
  u64 card_size;
  // OCR[23:8]
  u16 ocr_supported_voltages;
  u16 rca;
  u16 block_length;
  struct {
    // [55:24] Serial number 
    u32 psn;
    // [127:120] Manufacturer ID
    u8 mid;
    // [119:104] OEM/Application id (2 char ascii) 
    u8 oid[2];
    // [103:64] Product name (5 char ascii) 
    u8 pnm[5];
    // [63:56] Product revision in the format n.m
    // (n and m are 4 bits each and are BCD digits) 
    struct {
      u8 n;
      u8 m;
    } prv;
    // [19:8] Manufacturing date
    struct {
      // [19:12] Year since 2000
      u8 year;
      // [11:8] 1 = January
      u8 month;
    } mdt;
  } cid;
  struct {
    // [76] True if dsr is implemented
    bool dsr_imp;
    // Sector size [45:39], the size of an eraseable sector in write blocks.
    // e.g. 0 = 1 eraseable sector is 1 write block
    // e.g. 15 = 1 eraseable sector is 16 write blocks
    u8 sector_size;
    // Maximum write data block length [25:22] the size is equal to 2^write_bl_len
    // 9, 10 and 11 are valid values for SDSC equal to 512, 1024 and 2048 bytes respectively
    // For SDHC the value is fixed to 9, i.e. 512B
    u8 write_bl_len;
    // [83:80] Same as write_bl_len but for reads, same values apply
    u8 read_bl_len;
    // [46] If true then you can erase individual blocks instead of just sector_size granularity.
    // Always true for SDHC
    bool erase_blk_en;
  } csd;
  enum sd_card_type_e card_type;
};


error_code_e sd_init(struct SDHostInfo host_info, struct SDCardInfo* card_info);

error_code_e sd_read_block(struct SDCardInfo* card_info, u32 blk_addr, void* dest);

error_code_e sd_read_multiple_blocks(struct SDCardInfo* card_info, u32 blk_addr, size_t count, void* dest);

struct SDResponse sd_send_command(enum sd_command_e, u32 argument);

//error_code_e read_blocks(struct SDCardInfo* card_info, u32 blk_addr, u32 count, void* dest,
//                          struct SDDMADescriptor* desc_buff, size_t buff_size);
#endif
