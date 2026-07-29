#ifndef COMMON_STRING_H
#define COMMON_STRING_H
#include "types.h"

// Returns the lower-case string equivalent of the boolean value
// The string that it returns is read-only
u8* bool_to_ascii(bool value);
// Convert a word to a binary ascii string in big-endian
// when you need to convert a whole word
// Appends null terminator if str_len is larger than word size
u8* word_to_big_bin_ascii(uword word, u8* str, size_t str_len);
// Reads byte and writes to a buffer the ascii string equivalent in big-endian
// Appends null terminator if str_len is larger than 8
u8* byte_to_big_bin_ascii(u8 byte, u8* str, size_t str_len);
u8* byte_to_big_bin_ascii(u8 byte, u8* str, size_t str_len);
// Appends null terminator if str_len is larger than value
u8* int32_to_ascii(i32 value, u8* str, size_t str_len);
u8* int64_to_ascii(i64 value, u8* str, size_t str_len);

#endif

