#include "cpio.h"
#include "../common/memory.h"
#include "../utils/log.h"

error_code_e storage_cpio_find_file(void* base, u8* path, struct CPIOFileEntry** found_entry, size_t found_entry_str_max_sz) {
  struct CPIOFileEntry* file_entry = base; 
  // Including null terminator
  u16 sz = 0;
  while (path[sz] != '\0') { ++sz; };
  if (sz > found_entry_str_max_sz) {
    return ERRC_RETURN_MAX_TOO_SMALL;
  }
  ++sz;
  while (true) {
    if (file_entry->signature != CPIO_SIGNATURE) {
      return ERRC_STORAGE_INVALID_CPIO_SIGNATURE;
    } else if (file_entry->path_str_sz != sz) {
      #ifdef DEBUG
      LOG_DEBUG("RDFILE   ", false);
      LOG_NPRINT(file_entry->path_str, file_entry->path_str_sz);
      LOG_PRINT("\n");
      #endif
      if (file_entry->path_str_sz == 10 && memcmp(file_entry->path_str, "TRAILER!!!", 10)) {
        return ERRC_STORAGE_FILE_NOT_FOUND;
      }
    } else if (memcmp(file_entry->path_str, path, sz)) {
      #ifdef DEBUG
      LOG_DEBUG("RDFILE X ", false);
      LOG_NPRINT(file_entry->path_str, file_entry->path_str_sz);
      LOG_PRINT("\n");
      #endif
      *found_entry = file_entry;
      break;
    }
    void* data_start = ((void*)file_entry) + sizeof(struct CPIOFileEntry) + file_entry->path_str_sz;
    // Ensure 16 bit alignment with padding
    data_start += ((size_t)data_start) % 2 != 0 ? 1 : 0;
    void* data_end = data_start + file_entry->file_size.least_sig + (file_entry->file_size.most_sig<<16);
    // Ensure 16 bit alignment with padding
    file_entry = data_end + (((size_t)data_end) % 2 != 0 ? 1 : 0); 
  }
  return ERRC_NONE;
}




