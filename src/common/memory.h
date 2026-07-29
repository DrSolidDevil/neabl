
#ifndef COMMON_MEMORY_H
#define COMMON_MEMORY_H
#include "types.h"

// Write a number of 32 bit ints to a 4 byte aligned address
// Returns base if success else NULL
void* memset32(u32 value, void* base, size_t count);
// Ensure src and dest don't overlap, returns number of bytes transfered
size_t memcpy(void* src, void* dest, size_t count);

bool memcmp(void* restrict a, void* restrict b, size_t n);

#endif
