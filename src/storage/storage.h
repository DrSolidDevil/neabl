#ifndef NEABL_STORAGE_H
#define NEABL_STORAGE_H

#include "../error.h"
#include "../common/types.h"
#include "../hardware/sd.h"

// BC we use little endian the values are reversed when comparing the u16
#define BOOT_SIGNATURE 0xaa55
enum mbr_parition_type_e {
  // For FAT16 partitions less than or equal to 32 MiB
  MBR_PTYPE_FAT16 = 0x4,
  // For FAT16 partitions greater than to 32 MiB
  MBR_PTYPE_FAT16B = 0x6,
};

#define MBR_PARTITION_ENTRY_ATTR_BOOTABLE 0x80

struct MBRPartitionEntry {
  u8 attributes;
  // Unused bc IDC about CHS
  u8 chs_start[3];
  u8 partition_type;
  u8 chs_end[3];
  u32 lba_start;
  // Number of sectors in partition
  u32 size;
} __attribute__((packed));
_Static_assert(sizeof(struct MBRPartitionEntry) == 16, "MBR partition entry is incorrect size");

struct MBR {
  u8 boot_code[446];
  struct MBRPartitionEntry entry1;
  struct MBRPartitionEntry entry2;
  struct MBRPartitionEntry entry3;
  struct MBRPartitionEntry entry4;
  // should be 0xaa55
  u16 boot_signature;
} __attribute__((packed));
_Static_assert(sizeof(struct MBR) == 512, "MBR is incorrect size");

// GCC can handle these packed structs without performing an (illegal) unaligned r/w.
struct FAT16BPB {
    // set to  EB 3C 90 x86 legacy stuff 
    u8 jmp[3];
    // Does not really matter
    u8 oem[8];
    // Bytes per sector
    u16 sector_size;
    u8 sectors_per_cluster;
    // Reserved sectors, (boot record included)
    u16 reserved_sectors;
    u8 num_fats;
    u16 num_root_dir_entries;
    // Total sectors in volume, if set to 0 then total_sectors_long is used instead
    u16 total_sectors_short;
    u8 media_descriptor;
    u16 sectors_per_fat;
    u16 sectors_per_track;
    u16 num_heads;
    // Number of hidden sectors (i.e. LBA of the beginning of the partition)
    u32 num_hidden_sectors;
    // Used instead of total_sectors_short when total_sectors_short is 0
    u32 total_sectors_long;
} __attribute__((packed));

struct FAT16EBPB {
  u8 drive_number;
  u8 reserved;
  // Should be set to 0x29
  u8 boot_signature;
  // Volume serial number 
  u32 volume_id;
  u8 volume_label[11];
  // System identifier string, string representation of the FAT fs type padded with spaces
  // e.g. "FAT16   ". Spec say never to trust it so you can just ignore it
  u8 sys_id_str[8];
} __attribute__((packed));

struct FAT16BootSector {
  struct FAT16BPB bpb;
  struct FAT16EBPB ebpb;
  u8 boot_code[448];
  // should be 0xaa55
  u16 boot_signature;
} __attribute__((packed));
_Static_assert(sizeof(struct FAT16BootSector) == 512, "FAT16 boot record is incorrect size");



struct FAT16DirEntry {
  union {
    struct {
      u8 base[8];
      u8 extension[3];
    };
    u8 full[11]; 
  } name;
  u8 attributes;
  u8 reserved0;
  u8 creation_time_tenth;
  u16 creation_time;
  u16 creation_date;
  u16 last_access_date;
  u16 reserved1;
  u16 write_time;
  u16 write_date;
  u16 first_cluster;
  u32 file_size;
} __attribute__((packed));
_Static_assert(sizeof(struct FAT16DirEntry) == 32, "FAT16 directory entry is incorrect size");

/*
struct FAT16Entry {
  u8 file_name[8];
  u8 extension[3];
  u8 attributes;
  u8 reserved[10];
  // Value must be eqal to DIR_CrtTime at file creation
  u16 modify_time;
  // Value must be eqal to DIR_CrtDate at file creation
  u16 modify_date;
  u16 starting_cluster;
  // Size in bytes
  u32 file_size;
} __attribute__((packed));
  */


enum {
  FAT16_FATTR_RO = 1,
  FAT16_FATTR_HIDDEN = 1<<1,
  FAT16_FATTR_SYSTEM = 1<<2,
  FAT16_FATTR_VOL_LBL = 1<<3,
  FAT16_FATTR_SUBDIR = 1<<4,
  FAT16_FATTR_ARCHIVE = 1<<5,
};


// Reads the default drive

error_code_e storage_init(struct SDCardInfo *card_info_ptr);
error_code_e storage_mbr_read(struct MBR* mbr);
error_code_e storage_fat16_bootsector_read(struct FAT16BootSector* boot_sector, struct MBRPartitionEntry* partion_entry);
error_code_e storage_fat16_get_file(u8* abspath, u32 partition_size_sectors, struct FAT16BootSector* boot_sector, struct FAT16DirEntry* entry);
error_code_e storage_fat16_file_to_mem(struct FAT16DirEntry entry, void* base, u32 partition_lba_base, struct FAT16BootSector* boot_sector);

#endif

