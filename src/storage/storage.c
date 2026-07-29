#include "storage.h"
#include "../common/units.h"
#include "../utils/log.h"
#include "../common/memory.h"

#include "../common/string.h"

inline u16 storage_fat16_time_encode(u8 hours, u8 minutes, u8 seconds) {
  return ((hours & 0x1f) << 11) | ((minutes & 0x3f) << 5) | ((seconds / 2) & 0x1f);
}

inline u8 storage_fat16_time_decode_hours(u16 time) {
  return time>>11;
}
inline u8 storage_fat16_time_decode_minutes(u16 time) {
  return (time>>5)&0x3f;
}
inline u8 storage_fat16_time_decode_seconds(u16 time) {
  return (time&0x1f)*2;
}

// 1 = January
inline u16 storage_fat16_date_encode(u16 year, u8 month, u8 day) {
  return (((year-1980)&0x7f)<<9) | ((month&0xf)<<5) | (day&0x1f);
}

inline u16 storage_fat16_date_decode_year(u16 date) {
  return ((date>>9)&0x7f)+1980;
}

inline u8 storage_fat16_date_decode_month(u16 date) {
  return (date>>5)&0xf;
}

inline u8 storage_fat16_date_decode_day(u16 date) {
  return date&0x1f;
}


static struct SDCardInfo *card_info;

error_code_e storage_init(struct SDCardInfo *card_info_ptr) {
  if (card_info_ptr == NULL) {
    return ERRC_NULL_PTR;
  }
  card_info = card_info_ptr;
  return ERRC_NONE;
}

error_code_e storage_mbr_read(struct MBR* mbr) {
  error_code_e err = sd_read_block(card_info, 0, mbr);
  if (err != ERRC_NONE) {
    return err;
  }
  if (mbr->boot_signature != 0xaa55) {
    return ERRC_STORAGE_INVALID_BOOT_SIGNATURE;
  }
  return ERRC_NONE;
}

// if less than 4085 clusters then it is considered fat 12
error_code_e storage_fat16_bootsector_read(struct FAT16BootSector* boot_sector, struct MBRPartitionEntry* partition_entry) {
  if (boot_sector == NULL || partition_entry == NULL) {
    return ERRC_NULL_PTR;
  }
  if (partition_entry->lba_start == 0) {
    return ERRC_STORAGE_INVALID_LBA;
  }
  if (!(partition_entry->attributes & MBR_PARTITION_ENTRY_ATTR_BOOTABLE)) {
    return ERRC_STORAGE_ENTRY_NOT_BOOTABLE;
  }
  switch ((enum mbr_parition_type_e)partition_entry->partition_type) {
    // Less than 65536 sectors and must reside in the first 32 MiB if primary
    case MBR_PTYPE_FAT16:
      if (partition_entry->size >= 65536) {
        return ERRC_STORAGE_INVALID_PARTITION_TYPE;
      }
      if (partition_entry->lba_start >= 32 * MiB / 512) {
        return ERRC_STORAGE_INVALID_LBA;
      }
      break;
    // More than or equal to 65536 sectors or if outside of first 32 MiB,
    // must reside in the first 8 GiB of disk if primary
    case MBR_PTYPE_FAT16B:
      if (partition_entry->lba_start > 8 * GiB / 512) {
        return ERRC_STORAGE_INVALID_LBA;
      }
      if (partition_entry->lba_start < 32 * MiB / 512 && partition_entry->size < 65536) {
        return ERRC_STORAGE_INVALID_PARTITION_TYPE;
      }
      break;
    default:
      return ERRC_STORAGE_INVALID_PARTITION_TYPE;
  }
  error_code_e err = sd_read_block(card_info, partition_entry->lba_start, boot_sector);
  if (err != ERRC_NONE) {
    return err;
  }
  if (boot_sector->boot_signature != 0xaa55) {
    return ERRC_STORAGE_INVALID_BOOT_SIGNATURE;
  }
  return ERRC_NONE;
}


error_code_e storage_path_component_83(u8* path, u8 level, u8 name[8], u8 ext[3]) {
    u8* p = &path[1];
    u8* start = NULL;
    u8* end = NULL;
    u16 current = 0;
    for (u8 i = 0; i<8; ++i) {
      name[i] = ' ';
    }
    for (u8 i = 0; i<3; ++i) {
      ext[i] = ' ';
    }
    while (*p != '\0') {
        start = p;
        while (*p != '\0' && *p != '/') {
            ++p;
        }
        end = p;
        if (current == level) {
            break;
        }   
        ++current;
        ++p;
    }
    if (current != level || start == end) {
        return ERRC_BAD_ARGUMENT;
    }
    u8* dot = NULL;
    for (u8* q = start; q < end; q++) {
        if (*q == '.') {
            dot = q;
            break;
        }
    }
    if (dot) {
        u8 len = dot - start;
        u8 extlen = end - dot - 1;
        if (len > 8) { len = 8; }
        if (extlen > 3) { extlen = 3; }
        for (u8 i = 0; i<len; ++i) {
          name[i] = start[i];
        }
        for (u8 i = 1; i<=extlen; ++i) {
          ext[i] = dot[i];
        }
    } else {
        u8 len = end - start;
        if (len > 8) { len = 8; }
        for (u8 i = 0; i<len; ++i) {
          name[i] = start[i];
        }
    }
    return 0;
}

error_code_e storage_fat16_find_dir_entry(u32 partition_lba_base, struct FAT16BootSector* boot_sector, struct FAT16DirEntry directory, struct FAT16DirEntry* entry, u8 name[11]) {
  u32 cluster = directory.first_cluster;
  static u8 sector[512];
  error_code_e err;
  u32 data_base = partition_lba_base + boot_sector->bpb.reserved_sectors
                          + boot_sector->bpb.sectors_per_fat * boot_sector->bpb.num_fats +
                          (boot_sector->bpb.num_root_dir_entries*sizeof(struct FAT16DirEntry)/boot_sector->bpb.sector_size); 
  while (cluster > 1 && cluster < 0xfff7 ) {
    u32 cluster_data_base = data_base + (cluster-2)*boot_sector->bpb.sectors_per_cluster;
    for (u8 j = 0; j<boot_sector->bpb.sectors_per_cluster; ++j) {
      err = sd_read_block(card_info, cluster_data_base + j, sector);
      if (err != ERRC_NONE) {
        return err;
      }
      for (u8 k = 0; k<512/sizeof(struct FAT16DirEntry); ++k) {
        if (memcmp(((struct FAT16DirEntry*)sector)[k].name.full, name, 11)) {
          if (memcpy(&((struct FAT16DirEntry*)sector)[k], entry, sizeof(struct FAT16DirEntry)) != sizeof(struct FAT16DirEntry)) {
            return ERRC_INCOMPLETE_MEMCPY;
          }
          return ERRC_NONE;
        }
      }
    }
    u32 fat_sector = partition_lba_base + boot_sector->bpb.reserved_sectors + (cluster*2/boot_sector->bpb.sector_size);
    err = sd_read_block(card_info, fat_sector, sector);
    if (err != ERRC_NONE) {
      return err;
    }
    cluster = ((u16*)sector)[cluster%boot_sector->bpb.sector_size];
  }
  if (cluster == 0xfff7) {
    return ERRC_STORAGE_BAD_CLUSTER;
  }
  return ERRC_STORAGE_FILE_NOT_FOUND;
}

error_code_e storage_fat16_get_file(u8* abspath, u32 partition_lba_base, struct FAT16BootSector* boot_sector, struct FAT16DirEntry* entry) {
  if (boot_sector == NULL || entry == NULL) {
    return ERRC_NULL_PTR;
  }
  u32 root_dir_lba_base = partition_lba_base + boot_sector->bpb.reserved_sectors
                          + boot_sector->bpb.sectors_per_fat * boot_sector->bpb.num_fats; 
  #define DIR_ENTRIES_PER_SECTOR (512/sizeof(struct FAT16DirEntry))
  struct FAT16DirEntry dir_entries[DIR_ENTRIES_PER_SECTOR];
  u32 current_root_dir_sector = root_dir_lba_base;
  u8 highest_level = 0;
  u8 c;
  u16 i = 1;
  while ((c=abspath[i++])!='\0') {
    if (c == '/') {
      ++highest_level;
    }
  }
  struct FAT16DirEntry dir_entry;
  u8 root_dir_entry_name[11];
  error_code_e err = storage_path_component_83(abspath, 0, root_dir_entry_name, &root_dir_entry_name[8]);
  if (err != ERRC_NONE) {
    return err;
  }
  for (u16 i = 0; i<boot_sector->bpb.num_root_dir_entries/DIR_ENTRIES_PER_SECTOR; ++i, ++current_root_dir_sector) {
    sd_read_block(card_info, current_root_dir_sector, dir_entries);
    for (u16 j = 0; j<DIR_ENTRIES_PER_SECTOR; ++j) {
      if (dir_entries[j].name.base[0] == 0xe5 || dir_entries[j].name.base[0] == 0x0) {
        continue;
      }
      if (memcmp(root_dir_entry_name, dir_entries[j].name.full, 11)) {
        dir_entry = dir_entries[j];
        goto dir_entry_found;
      }
    } 
  }
  return ERRC_STORAGE_FILE_NOT_FOUND;
  dir_entry_found:
  if (highest_level == 0) {
    if (memcpy(&dir_entry, entry, sizeof(struct FAT16DirEntry)) != sizeof(struct FAT16DirEntry)) {
      return ERRC_INCOMPLETE_MEMCPY;
    }
    return ERRC_NONE;
  }

  struct FAT16DirEntry found_entry;
  u8 name[11];
  for (u8 i = 1; i<=highest_level; ++i) {
    err = storage_path_component_83(abspath, i, name, &name[8]);
    if (err != ERRC_NONE) {
      return err;
    }
    err = storage_fat16_find_dir_entry(partition_lba_base, boot_sector, dir_entry, &found_entry, name);
    if (err != ERRC_NONE) {
      return err;
    }
    if (memcpy(&found_entry, &dir_entry, sizeof(struct FAT16DirEntry)) != sizeof(struct FAT16DirEntry)) {
      return ERRC_INCOMPLETE_MEMCPY;
    }

  }
  if (memcpy(&dir_entry, entry, sizeof(struct FAT16DirEntry)) != sizeof(struct FAT16DirEntry)) {
    return ERRC_INCOMPLETE_MEMCPY;
  }
  return ERRC_NONE;
}


error_code_e storage_fat16_file_to_mem(struct FAT16DirEntry entry, void* base, u32 partition_lba_base, struct FAT16BootSector* boot_sector) {
  u32 cluster = entry.first_cluster;
  u8* current_addr = base;
  error_code_e err;
  u32 data_base = partition_lba_base + boot_sector->bpb.reserved_sectors
                          + boot_sector->bpb.sectors_per_fat * boot_sector->bpb.num_fats +
                          (boot_sector->bpb.num_root_dir_entries*sizeof(struct FAT16DirEntry)/boot_sector->bpb.sector_size); 
  u16 fat_sector[256];
  u32 current_cluster_sector_lba = ~0x0;
  while (cluster > 1 && cluster < 0xfff7 ) {
    u32 cluster_sector_lba = partition_lba_base + boot_sector->bpb.reserved_sectors + (cluster*2/boot_sector->bpb.sector_size);
    if (cluster_sector_lba != current_cluster_sector_lba) {
      current_cluster_sector_lba = cluster_sector_lba;
      err = sd_read_block(card_info, current_cluster_sector_lba, fat_sector);
      if (err != ERRC_NONE) {
        return err;
      }
    }
    u32 next_cluster = fat_sector[cluster%(boot_sector->bpb.sector_size/2)];
    u32 cluster_data_base = data_base + (cluster-2)*boot_sector->bpb.sectors_per_cluster;
    err = sd_read_multiple_blocks(card_info, cluster_data_base, boot_sector->bpb.sectors_per_cluster, current_addr);
    if (err != ERRC_NONE) {
      return err;
    }
    current_addr += boot_sector->bpb.sectors_per_cluster * 512;
    cluster = next_cluster;
  }
  if (cluster == 0xfff7) {
    return ERRC_STORAGE_BAD_CLUSTER;
  }
  return ERRC_NONE;
}



