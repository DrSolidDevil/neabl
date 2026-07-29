#ifndef NEABL_STORAGE_CPIO_H
#define NEABL_STORAGE_CPIO_H
#include "../common/types.h"
#include "../error.h"

#define CPIO_SIGNATURE 0x71c7

struct CPIOFileEntry {
  // Should be 0x71c7 
  u16 signature;
  u16 dev_number;
  u16 inode_number;
  u16 mode;
  u16 uid;
  u16 gid;
  u16 num_links;
  u16 rdev;
  u32 mod_time;
  u16 path_str_sz;
  struct {
    u16 most_sig;
    u16 least_sig;
  } file_size;
  u8 path_str[];
} __attribute__((packed));


error_code_e storage_cpio_find_file(void* base, u8* path, struct CPIOFileEntry** found_entry, size_t found_entry_str_max_sz);

#endif
