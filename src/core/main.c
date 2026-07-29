//#include "../hardware/hardware.h"
//#include "storage.h"
#include "../common/types.h"
#include "../hardware/uart.h"
#include "../hardware/clock.h"
#include "../hardware/sd.h"
#include "../hardware/intc.h"
#include "../utils/log.h"
#include "../common/preprocessing.h"
#include "../common/string.h"
#include "../common/memory.h"
#include "../storage/storage.h"
#include "../storage/cpio.h"

#define MAGIC (u64)0x00736b6962696469
#define MAX_LOAD_FILE_RETRIES 1
#define BAUD_RATE 115200
#define STRBUFF_SIZE 512
#define MIN_RAM_ADDR ((void*)0x40000000)
#define MAX_RAM_ADDR ((void*)(MIN_RAM_ADDR + (512 * MiB)))
#define RD_LOAD_ADDR ((void*)(MAX_RAM_ADDR - (16 * MiB)))
#ifndef PROGRAM_NAME
#error "no program name"
#endif

struct KernelHeader {
  u64 magic;
  void* expected_memory_location;
  void (*entry_point)(void*);
};

void log_fat_boot_sector(struct FAT16BootSector* fat16_boot_sector, u8* strbuff);

void main(void) {
  clock_init();
  error_code_e err;
  err = uart_init(BAUD_RATE);
  if (err != ERRC_NONE) {
    switch (err) {
      case ERRC_UART_ALREADY_INITIALIZED:
        LOG_ERROR("UART Already initialized");
        break;
      default:
        goto generic_fatal;
    }
  }

  LOG_INFO("NEABL booting...");
  LOG_DEBUG("Compiled with GCC " PREPRO_TOSTRING(__GNUC__) "." PREPRO_TOSTRING(__GNUC_MINOR__) "." PREPRO_TOSTRING(__GNUC_PATCHLEVEL__));
  LOG_INFO("Device: Allwinner A10");
  LOG_INFO("Baud rate: " PREPRO_TOSTRING(BAUD_RATE));

  err = intc_init();
  if (err != ERRC_NONE) {
    goto generic_fatal;
  }
  
  struct SDHostInfo host_info = (struct SDHostInfo) {
    .voltage_window_field = SD_HOST_INFO_VWF_32_TO_34,    
  };
  struct SDCardInfo card_info;
  static u8 strbuff[STRBUFF_SIZE];
  #ifdef DEBUG
  LOG_DEBUG("SD0 Host info");
  LOG_DEBUG("Voltage Window Field[23:8]=", false);
  if (byte_to_big_bin_ascii((host_info.voltage_window_field&0xff00)>>8, strbuff, 8) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else if (byte_to_big_bin_ascii(host_info.voltage_window_field&0xff, &strbuff[8], 9) != &strbuff[8]) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
  }
  LOG_PRINT("\n");
  #endif
  err = sd_init(host_info, &card_info);
  if (err != ERRC_NONE) {
    LOG_FATAL("Failed to initialize SD0 (", false);
    if (int32_to_ascii(err, strbuff, STRBUFF_SIZE) != strbuff) {
      LOG_PRINT("COULD NOT CONVERT");
    } else {
      LOG_PRINT(strbuff);
    }
    LOG_PRINT(")\n");
    goto endless_spin;
  }

  #ifdef DEBUG
  LOG_DEBUG("SD0 Card Info");
  LOG_DEBUG("Card Type=", false);
  switch (card_info.card_type) {
    case SD_CARD_TYPE_SDSC:
      LOG_PRINT("SDSC");
      break;
    case SD_CARD_TYPE_SDHC:
      LOG_PRINT("SDHC");
      break;
    case SD_CARD_TYPE_UNKNOWN:
      LOG_PRINT("Unknown");
      break;
    default:
      LOG_PRINT("INVALID TYPE (");
      if (int32_to_ascii(card_info.card_type, strbuff, STRBUFF_SIZE) != strbuff) {
        LOG_PRINT("COULD NOT CONVERT");
      } else {
        LOG_PRINT(strbuff);
      }
  }
  LOG_PRINT("\n");
  LOG_DEBUG("OCR[23:8]=", false);
  byte_to_big_bin_ascii((card_info.ocr_supported_voltages&0xff00)>>8, strbuff, 8);
  byte_to_big_bin_ascii(card_info.ocr_supported_voltages&0xff, &strbuff[8], 9);
  LOG_PRINT(strbuff);
  LOG_PRINT("\n");
  LOG_DEBUG("MID(CID)=", false);
  if (int32_to_ascii(card_info.cid.mid, strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
  }
  LOG_PRINT("\n");
  LOG_DEBUG("OID(CID)=", false);
  LOG_NPRINT(card_info.cid.oid, 2);
  LOG_PRINT("\n");
  LOG_DEBUG("PNM(CID)=", false);
  LOG_NPRINT(card_info.cid.pnm, 5);
  LOG_PRINT("\n");
  LOG_DEBUG("PRV(CID)=", false);
  if (int32_to_ascii(card_info.cid.prv.n, strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
  }
  LOG_PRINT(".");
  if (int32_to_ascii(card_info.cid.prv.m, strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
  }
  LOG_PRINT("\n");
  LOG_DEBUG("PSN(CID)=", false);
  if (int64_to_ascii(card_info.cid.psn, strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
  }
  LOG_PRINT("\n");
  LOG_DEBUG("MDT(CID)=", false);
  if (int32_to_ascii(card_info.cid.mdt.year+2000, strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
  }
  LOG_PRINT("-");
  if (int32_to_ascii(card_info.cid.mdt.month, strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    if (strbuff[1] == '\0') {
      LOG_PRINT("0");
    }
    LOG_PRINT(strbuff);
  }
  LOG_PRINT("\n");
  LOG_DEBUG("Size=", false);
  if (int32_to_ascii(card_info.card_size/MiB, strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
  }
  LOG_PRINT(" MiB\n");
  LOG_DEBUG("Read Block Length(CSD)=", false);
  if (int32_to_ascii(1<<card_info.csd.read_bl_len, strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
  }
  LOG_PRINT("B\n");
  LOG_DEBUG("Write Block Length(CSD)=", false);
  if (int32_to_ascii(1<<card_info.csd.write_bl_len, strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
  }
  LOG_PRINT("B\n");
  LOG_DEBUG("DSR Implemented(CSD)=", false);
  LOG_PRINT(bool_to_ascii(card_info.csd.dsr_imp));
  LOG_PRINT("\n");
  LOG_DEBUG("Erase Block Enabled(CSD)=", false);
  LOG_PRINT(bool_to_ascii(card_info.csd.erase_blk_en));
  LOG_PRINT("\n");
  #endif

  err = storage_init(&card_info);
  if (err != ERRC_NONE) {
    goto generic_fatal;
  }
  static struct MBR mbr;
  err = storage_mbr_read(&mbr);
  if (err != ERRC_NONE) {
    goto generic_fatal;
  }
  LOG_INFO("MBR Read");
  #ifdef DEBUG
  LOG_DEBUG("MBR:");
  LOG_DEBUG("Signature(should be 43605)=", false);
  if (int32_to_ascii(mbr.boot_signature, strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
  }
  LOG_PRINT("\n");
  LOG_DEBUG("Bootable(MBR:1)=", false);
  LOG_PRINT(bool_to_ascii(mbr.entry1.attributes & MBR_PARTITION_ENTRY_ATTR_BOOTABLE));
  LOG_PRINT("\n");
  LOG_DEBUG("LBA Start(MBR:1)=", false);
  if (int64_to_ascii(mbr.entry1.lba_start, strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
  }
  LOG_PRINT("\n");

  LOG_DEBUG("Size(MBR:1)=", false);
  if (int32_to_ascii(mbr.entry1.size, strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
  }
  LOG_PRINT("\n");

  LOG_DEBUG("Type(MBR:1)=", false);
  switch ((enum mbr_parition_type_e)mbr.entry1.partition_type) {
    case MBR_PTYPE_FAT16:
      LOG_PRINT("FAT16");
      break;
    case MBR_PTYPE_FAT16B:
      LOG_PRINT("FAT16B");
      break;
    default:
      LOG_PRINT("UNKNOWN");
      break;
  }
  LOG_PRINT("\n");

  #endif
  static struct FAT16BootSector fat16_boot_sector;
  err = storage_fat16_bootsector_read(&fat16_boot_sector, &mbr.entry1);
  if (err != ERRC_NONE) {
    goto generic_fatal;
  }
  LOG_INFO("FAT16 Boot Sector Read");
  #ifdef DEBUG
  log_fat_boot_sector(&fat16_boot_sector, strbuff);
  #endif

  struct FAT16DirEntry file_entry;
  err = storage_fat16_get_file((u8*)"/RAMDISK", mbr.entry1.lba_start,
                               &fat16_boot_sector, &file_entry);
  if (err != ERRC_NONE) {
    goto generic_fatal;
  }
  LOG_INFO("", false);
  LOG_NPRINT(file_entry.name.base, 8);
  LOG_PRINT(".");
  LOG_NPRINT(file_entry.name.extension, 3);
  LOG_PRINT("Found\n");
  LOG_INFO("Size=", false);
  if (int64_to_ascii(file_entry.file_size, strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
    LOG_PRINT("B");
  }
  LOG_PRINT("\n");

  #ifdef DEBUG
  LOG_DEBUG("First Cluster=", false);
  if (int32_to_ascii(file_entry.first_cluster, strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
  }
  LOG_PRINT("\n");
  #endif
  
  err = storage_fat16_file_to_mem(file_entry, RD_LOAD_ADDR, mbr.entry1.lba_start, &fat16_boot_sector);
  if (err != ERRC_NONE) {
    goto generic_fatal;
  }

  struct CPIOFileEntry* found_entry;
  // Since cpio binary only pads to two bytes we all names have to be a multiple of four to ensure alignment
  err = storage_cpio_find_file(RD_LOAD_ADDR, (u8*)PREPRO_TOSTRING(PROGRAM_NAME), &found_entry, 32);
  if (err != ERRC_NONE) {
    goto generic_fatal;
  }
  LOG_DEBUG("FOUND");

  LOG_INFO("Size=", false);
  if (int64_to_ascii(found_entry->file_size.least_sig+(found_entry->file_size.most_sig<<16), strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
    LOG_PRINT("B");
  }
  LOG_PRINT("\n");
  void* data_start = ((void*)found_entry) + sizeof(struct CPIOFileEntry) + found_entry->path_str_sz;
  data_start += ((uword)data_start) % 2 == 0 ? 0 : 1; 

  static struct KernelHeader header;
  if (memcpy(data_start, &header, sizeof(struct KernelHeader)) != sizeof(struct KernelHeader)) {
    LOG_FATAL("Could not copy header");
    goto endless_spin;
  }

  if (header.magic != MAGIC) {
    LOG_FATAL("Program has bad or missing magic");
    if (int64_to_ascii((i64)header.magic, strbuff, STRBUFF_SIZE) != strbuff) {
      LOG_PRINT("COULD NOT CONVERT");
    } else {
      LOG_PRINT(strbuff);
    }
    LOG_PRINT("\n");
    goto endless_spin;
  }

  if (header.expected_memory_location < MIN_RAM_ADDR) {
    LOG_FATAL("Expected memory address is outside RAM (Expected=", false);
    if (int64_to_ascii((i64)header.expected_memory_location, strbuff, STRBUFF_SIZE) != strbuff) {
      LOG_PRINT("COULD NOT CONVERT");
    } else {
      LOG_PRINT(strbuff);
    }
    LOG_PRINT(", Min=");
    if (int64_to_ascii((i64)MIN_RAM_ADDR, strbuff, STRBUFF_SIZE) != strbuff) {
      LOG_PRINT("COULD NOT CONVERT");
    } else {
      LOG_PRINT(strbuff);
    }
    LOG_PRINT(")\n");
    goto endless_spin;
  }

  if (header.expected_memory_location > MAX_RAM_ADDR) {
    LOG_FATAL("Expected memory address is outside RAM (Expected=", false);
    if (int64_to_ascii((i64)header.expected_memory_location, strbuff, STRBUFF_SIZE) != strbuff) {
      LOG_PRINT("COULD NOT CONVERT");
    } else {
      LOG_PRINT(strbuff);
    }
    LOG_PRINT(", Max=");
    if (int64_to_ascii((i64)MAX_RAM_ADDR, strbuff, STRBUFF_SIZE) != strbuff) {
      LOG_PRINT("COULD NOT CONVERT");
    } else {
      LOG_PRINT(strbuff);
    }
    LOG_PRINT(")\n");
    goto endless_spin;
  }

  void* last_addr = header.expected_memory_location + found_entry->file_size.least_sig + (found_entry->file_size.most_sig<<16);
  if (last_addr > MAX_RAM_ADDR) {
    LOG_FATAL("File goes beyond RAM (Last=", false);
    if (int64_to_ascii((i64)last_addr, strbuff, STRBUFF_SIZE) != strbuff) {
      LOG_PRINT("COULD NOT CONVERT");
    } else {
      LOG_PRINT(strbuff);
    }
    LOG_PRINT(", Max=" PREPRO_TOSTRING(MAX_RAM_ADDR) ")\n");
    goto endless_spin;
  }

  if (header.expected_memory_location > (void*)header.entry_point) {
    LOG_FATAL("Entry point outside of program (Entry Point=", false);
    if (int64_to_ascii((i64)header.entry_point, strbuff, STRBUFF_SIZE) != strbuff) {
      LOG_PRINT("COULD NOT CONVERT");
    } else {
      LOG_PRINT(strbuff);
    }
    LOG_PRINT(", Expected=");
    if (int64_to_ascii((i64)header.expected_memory_location, strbuff, STRBUFF_SIZE) != strbuff) {
      LOG_PRINT("COULD NOT CONVERT");
    } else {
      LOG_PRINT(strbuff);
    }
    LOG_PRINT(")\n");
    goto endless_spin;
  }

  if (last_addr < (void*)header.entry_point) {
    LOG_FATAL("Entry point outside of program (Entry Point=", false);
    if (int64_to_ascii((i64)header.entry_point, strbuff, STRBUFF_SIZE) != strbuff) {
      LOG_PRINT("COULD NOT CONVERT");
    } else {
      LOG_PRINT(strbuff);
    }
    LOG_PRINT(", Last=");
    if (int64_to_ascii((i64)last_addr, strbuff, STRBUFF_SIZE) != strbuff) {
      LOG_PRINT("COULD NOT CONVERT");
    } else {
      LOG_PRINT(strbuff);
    }
    LOG_PRINT(")\n");
    goto endless_spin;
  }
  
  if (header.expected_memory_location >= RD_LOAD_ADDR && header.expected_memory_location < RD_LOAD_ADDR + file_entry.file_size) {
    LOG_FATAL("Expected location is inside ramdisk (Expected=", false);
    if (int64_to_ascii((i64)header.entry_point, strbuff, STRBUFF_SIZE) != strbuff) {
      LOG_PRINT("COULD NOT CONVERT");
    } else {
      LOG_PRINT(strbuff);
    }
    LOG_PRINT(", Base=");
    if (int64_to_ascii((i64)RD_LOAD_ADDR, strbuff, STRBUFF_SIZE) != strbuff) {
      LOG_PRINT("COULD NOT CONVERT");
    } else {
      LOG_PRINT(strbuff);
    }
    LOG_PRINT(", End=");
    if (int64_to_ascii((i64)(RD_LOAD_ADDR + file_entry.file_size), strbuff, STRBUFF_SIZE) != strbuff) {
      LOG_PRINT("COULD NOT CONVERT");
    } else {
      LOG_PRINT(strbuff);
    }
    LOG_PRINT(")\n");
    goto endless_spin;
  }

  if (last_addr >= RD_LOAD_ADDR && last_addr < RD_LOAD_ADDR + file_entry.file_size) {
    LOG_FATAL("Last addr is inside ramdisk (Last=", false);
    if (int64_to_ascii((i64)last_addr, strbuff, STRBUFF_SIZE) != strbuff) {
      LOG_PRINT("COULD NOT CONVERT");
    } else {
      LOG_PRINT(strbuff);
    }
    LOG_PRINT(", Base=");
    if (int64_to_ascii((i64)RD_LOAD_ADDR, strbuff, STRBUFF_SIZE) != strbuff) {
      LOG_PRINT("COULD NOT CONVERT");
    } else {
      LOG_PRINT(strbuff);
    }
    LOG_PRINT(", End=");
    if (int64_to_ascii((i64)(RD_LOAD_ADDR + file_entry.file_size), strbuff, STRBUFF_SIZE) != strbuff) {
      LOG_PRINT("COULD NOT CONVERT");
    } else {
      LOG_PRINT(strbuff);
    }
    LOG_PRINT(")\n");
    goto endless_spin;
  }
  
  if (header.expected_memory_location <= RD_LOAD_ADDR && last_addr >= RD_LOAD_ADDR + file_entry.file_size) {
    LOG_FATAL("Kernel overwrites is entire ramdisk (Expected=", false);
    if (int64_to_ascii((i64)header.expected_memory_location, strbuff, STRBUFF_SIZE) != strbuff) {
      LOG_PRINT("COULD NOT CONVERT");
    } else {
      LOG_PRINT(strbuff);
    }
    LOG_PRINT(", Last=");
    if (int64_to_ascii((i64)last_addr, strbuff, STRBUFF_SIZE) != strbuff) {
      LOG_PRINT("COULD NOT CONVERT");
    } else {
      LOG_PRINT(strbuff);
    }
    LOG_PRINT(", Base=");
    if (int64_to_ascii((i64)RD_LOAD_ADDR, strbuff, STRBUFF_SIZE) != strbuff) {
      LOG_PRINT("COULD NOT CONVERT");
    } else {
      LOG_PRINT(strbuff);
    }
    LOG_PRINT(", End=");
    if (int64_to_ascii((i64)(RD_LOAD_ADDR + file_entry.file_size), strbuff, STRBUFF_SIZE) != strbuff) {
      LOG_PRINT("COULD NOT CONVERT");
    } else {
      LOG_PRINT(strbuff);
    }
    LOG_PRINT(")\n");
    goto endless_spin;
  }


  LOG_INFO("Transferring program to ", false);
  if (int64_to_ascii((i64)header.expected_memory_location, strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
  }
  LOG_PRINT(" from ");
  if (int64_to_ascii((i64)data_start, strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
  }
  LOG_PRINT("\n");

  size_t b = memcpy(data_start, header.expected_memory_location, found_entry->file_size.least_sig+(found_entry->file_size.most_sig<<16));
  if (b != found_entry->file_size.least_sig+(found_entry->file_size.most_sig<<16)) {
    LOG_FATAL("Could not transfer all bytes (Transferred=", false);
    if (int64_to_ascii((i64)b, strbuff, STRBUFF_SIZE) != strbuff) {
      LOG_PRINT("COULD NOT CONVERT");
    } else {
      LOG_PRINT(strbuff);
    }
    LOG_PRINT(", Total=");
    if (int64_to_ascii((i64)(found_entry->file_size.least_sig+(found_entry->file_size.most_sig<<16)), strbuff, STRBUFF_SIZE) != strbuff) {
      LOG_PRINT("COULD NOT CONVERT");
    } else {
      LOG_PRINT(strbuff);
    }
    LOG_PRINT(")\n");
    goto endless_spin;
  }
  if (((struct KernelHeader*)header.expected_memory_location)->magic != MAGIC) {
    LOG_FATAL("Magic not found or incorrect at expected memory location");
    goto endless_spin;
  }
  LOG_INFO("Entering Program...");
  header.entry_point(RD_LOAD_ADDR);
  LOG_FATAL("Program returned from entry point");

  endless_spin:
  LOG_INFO("Starting endless spin");
  LOG_INFO("Please power off then on to try again (you may have to do it forcefully).");
  while(true);
  generic_fatal:
  LOG_FATAL("Fatal error occured (", false);
    if (int32_to_ascii(err, strbuff, STRBUFF_SIZE) != strbuff) {
      LOG_PRINT("COULD NOT CONVERT");
    } else {
      LOG_PRINT(strbuff);
    }
  LOG_PRINT(")\n");
  goto endless_spin;
}

void log_fat_boot_sector(struct FAT16BootSector* fat16_boot_sector, u8* strbuff) {
  LOG_DEBUG("JMP(BPB)=", false);
  if (int32_to_ascii(fat16_boot_sector->bpb.jmp[0], strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
  }
  LOG_PRINT(" ");
  if (int32_to_ascii(fat16_boot_sector->bpb.jmp[1], strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
  }
  LOG_PRINT(" ");
  if (int32_to_ascii(fat16_boot_sector->bpb.jmp[2], strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
  }
  LOG_PRINT("\n");
  LOG_DEBUG("OEM ID(BPB)=", false);
  LOG_NPRINT(fat16_boot_sector->bpb.oem, 8);
  LOG_PRINT("\n");
  LOG_DEBUG("Sector Size(BPB)=", false);
  if (int32_to_ascii(fat16_boot_sector->bpb.sector_size, strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
    LOG_PRINT("B");
  }
  LOG_PRINT("\n");
  LOG_DEBUG("Cluster Size(BPB)=", false);
  if (int32_to_ascii(fat16_boot_sector->bpb.sectors_per_cluster, strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
    LOG_PRINT("S");
  }
  LOG_PRINT("\n");
  LOG_DEBUG("Reserved Sectors(BPB)=", false);
  if (int32_to_ascii(fat16_boot_sector->bpb.reserved_sectors, strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
    LOG_PRINT("S");
  }
  LOG_PRINT("\n");
  LOG_DEBUG("Number of FATs(BPB)=", false);
  if (int32_to_ascii(fat16_boot_sector->bpb.num_fats, strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
  }
  LOG_PRINT("\n");

  LOG_DEBUG("Max root directory entries(BPB)=", false);
  if (int32_to_ascii(fat16_boot_sector->bpb.num_root_dir_entries, strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
  }
  LOG_PRINT("\n");
  LOG_DEBUG("Total Sectors, Short(BPB)=", false);
  if (int32_to_ascii(fat16_boot_sector->bpb.total_sectors_short, strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
    LOG_PRINT("S");
  }
  LOG_PRINT("\n");
  LOG_DEBUG("Media Descriptor(BPB)=", false);
  if (int32_to_ascii(fat16_boot_sector->bpb.media_descriptor, strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
  }
  LOG_PRINT("\n");
  LOG_DEBUG("Sectors per FAT(BPB)=", false);
  if (int32_to_ascii(fat16_boot_sector->bpb.sectors_per_fat, strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
    LOG_PRINT("S");
  }
  LOG_PRINT("\n");
  LOG_DEBUG("Track Size(BPB)=", false);
  if (int32_to_ascii(fat16_boot_sector->bpb.sectors_per_track, strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
    LOG_PRINT("S");
  }
  LOG_PRINT("\n");
  LOG_DEBUG("Heads(BPB)=", false);
  if (int32_to_ascii(fat16_boot_sector->bpb.num_heads, strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
  }
  LOG_PRINT("\n");
  LOG_DEBUG("Hidden Sectors(BPB)=", false);
  if (int64_to_ascii(fat16_boot_sector->bpb.num_hidden_sectors, strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
    LOG_PRINT("S");
  }
  LOG_PRINT("\n");
  LOG_DEBUG("Total Sectors, Long(BPB)=", false);
  if (int64_to_ascii(fat16_boot_sector->bpb.total_sectors_long, strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
    LOG_PRINT("S");
  }
  LOG_PRINT("\n");
  LOG_DEBUG("Drive number, 128 for hard disk(EBPB)=", false);
  if (int32_to_ascii(fat16_boot_sector->ebpb.drive_number, strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
  }
  LOG_PRINT("\n");
  LOG_DEBUG("Signature(EBPB)=", false);
  if (int32_to_ascii(fat16_boot_sector->ebpb.boot_signature, strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
  }
  LOG_PRINT("\n");
  LOG_DEBUG("Volume ID(EBPB)=", false);
  if (int64_to_ascii(fat16_boot_sector->ebpb.volume_id, strbuff, STRBUFF_SIZE) != strbuff) {
    LOG_PRINT("COULD NOT CONVERT");
  } else {
    LOG_PRINT(strbuff);
  }
  LOG_PRINT("\n");
  LOG_DEBUG("Volume Label(EBPB)=", false);
  LOG_NPRINT(fat16_boot_sector->ebpb.volume_label, 11);
  LOG_PRINT("\n");
  LOG_DEBUG("System identifier(EBPB)=", false);
  LOG_NPRINT(fat16_boot_sector->ebpb.sys_id_str, 8);
  LOG_PRINT("\n");
}
