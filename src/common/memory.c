#include "memory.h"

void* memset32(u32 value, void* base, size_t count) {
  if (base == NULL) {
    return NULL;
  } else if ((uword)base % 4 != 0) {
    return NULL;
  }
  u32* current_addr = base;
  size_t num_full_iter = count / 32;
  if (num_full_iter != 0) {
    u32* end_addr = ((u32*)base)+(num_full_iter*32);
    __asm__ volatile (
        "vdup.32 q0, %1\n\t"
        "vmov.32 q1, q0\n\t"
        "vmov.32 q2, q0\n\t"
        "vmov.32 q3, q0\n\t"
        "vmov.32 q4, q0\n\t"
        "vmov.32 q5, q0\n\t"
        "vmov.32 q6, q0\n\t"
        "vmov.32 q7, q0\n\t"
        "1:\n\t"
        "vstmia.32 %0!, {d0-d15}\n\t"
        "cmp %2, %0\n\t"
        "bne 1b\n\t"
        : "+r"(current_addr)
        : "r"(value), "r"(end_addr)
        : "memory", "cc", "q0", "q1", "q2", "q3", "q4", "q5", "q6", "q7"
    );
  }
  u8 additional_writes = count % 32;
  if (additional_writes != 0) {
    for (u8 i = 0; i<additional_writes; ++i) {
      current_addr[i] = value;
    }
  }
  return base;
}
// Unsafe, can overwrite dest or src if incorrectly used
// For now just a simple copy, can't be asked to make it vector even if it's easy
// Since it copies one byte at a time it does not need 4 byte alignment
/*size_t memcpy(void* src, void* dest, size_t count) {
  if (src == NULL) {
    return 0;
  } else if (dest == NULL) {
    return 0;
  }
  u8* restrict dest_addr = dest;
  u8* restrict src_addr = src;
  for (u8 i = 0; i<count; ++i) {
    dest_addr[i] = src_addr[i];
  }
  return count;
}

*/
bool memcmp(void* const a, void* const b, size_t n) {
  for (size_t i = 0; i<n; ++i) {
    if (((u8*)a)[i]!=((u8*)b)[i]) {
      return false;
    }
  }
  return true;
}


// Allows unaligned copies up to 128B
size_t memcpy(void* src, void* dest, size_t count) {
  __asm__ volatile (
    "vdup.32 d22, %0\n\t"
    :
    : "r"(src)
  );
  __asm__ volatile (
    "vdup.32 d23, %0\n\t"
    :
    : "r"(dest)
  );
  if (src == NULL || dest == NULL) {
    return 0;
  }
  u8* current_src_addr = src; 
  u8* current_dest_addr = dest; 
  u8 src_alignment = (size_t)src % 4;
  u8 dest_alignment = (size_t)dest % 4;
  if (src_alignment != dest_alignment && count > 128) {
    return 0;
  } if (src_alignment != 0) {
    for (u8 i = 0; i<src_alignment; ++i) {
      *(current_dest_addr++) = *(current_src_addr++);
    }
    count -= src_alignment;
  }
  size_t num_full_iter = count / 128;
  if (num_full_iter != 0) {
    u8* end_src_addr = ((u8*)src) + num_full_iter*128; 
    __asm__ volatile (
      "1:\n\t"
      "vldmia.8 %0!, {d0-d15}\n\t"
      "vstmia.8 %1!, {d0-d15}\n\t"
      "cmp %2, %0\n\t"
      "bne 1b\n\t"
      : "+r"(current_src_addr), "+r"(current_dest_addr)
      : "r"(end_src_addr)
      : "memory", "cc", "q0", "q1", "q2", "q3", "q4", "q5", "q6", "q7"
    );
  }
  u8 additional_writes = count % 128;
  if (additional_writes != 0) {
    for (u8 i = 0; i<additional_writes; ++i) {
      *(current_dest_addr++) = *(current_src_addr++);
    }
  }
  __asm__ volatile (
    "vdup.32 d20, %0\n\t"
    :
    : "r"(count)
  );
  __asm__ volatile (
    "vdup.32 d21, %0\n\t"
    :
    : "r"(current_src_addr)
  );
  return (size_t)current_src_addr - (size_t)src;
}
