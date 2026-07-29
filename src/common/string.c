#include "string.h"


u8* bool_to_ascii(bool value) {
  static u8* const t = (u8*)"true";
  static u8* const f = (u8*)"false";
  return value ? t : f;
}

u8* word_to_big_bin_ascii(uword word, u8* str, size_t str_len) {
  if (str_len < WORD_SIZE*8) {
    return NULL;
  }
  u8 pos = 0;
  for (i8 i = WORD_SIZE*8-1; i>=0; --i) {
    str[pos++] = word&(1<<i) ? '1' : '0';
  }
  if (str_len > WORD_SIZE*8) {
    str[WORD_SIZE*8] = '\0';
  }
  return str;
}

u8* byte_to_big_bin_ascii(u8 byte, u8* str, size_t str_len) {
  if (str_len < 8) {
    return NULL;
  }
  u8 pos = 0;
  for (i8 i = 7; i>=0; --i) {
    str[pos++] = byte&(1<<i) ? '1' : '0';
  }
  if (str_len > 8) {
    str[8] = '\0';
  }
  return str;
}

u8* int32_to_ascii(i32 value, u8* str, size_t str_len) {
  if (str_len<1) {
    return NULL;
  }
  u8 pos = 0;
  bool neg = value < 0; 
  bool imin = value == I32_MIN;
  if (imin) {
    ++value;
  }
  if (neg) {
    str[pos++] = '-';
    value *= neg*-1;
  }
  if (value == 0) {
    str[pos++] = '0';
  } else {
    for (; pos<str_len && value != 0; ++pos) {
      str[pos] = '0' + value % 10;
      value /= 10;
    }
  }
  if (pos == str_len && value != 0) {
    return NULL;
  }
  if (pos != str_len) {
    str[pos] = '\0';
  }
  for (u8 i = neg; i<(pos-neg)/2+neg; ++i) {
    u8 tmp = str[i];
    str[i] = str[pos-!neg-i];
    str[pos-!neg-i] = tmp;
  }
  // if the value is i32 min then it has to be decremented in order to change sign
  // we then replace that digit with the last digit of i32 min
  if (imin) {
    str[pos-1] = '8';
  }
  return str;
}

// Copy of int32_to_ascii but with some values changed
u8* int64_to_ascii(i64 value, u8* str, size_t str_len) {
  if (str_len<1) {
    return NULL;
  }
  u8 pos = 0;
  bool neg = value < 0; 
  bool imin = value == I64_MIN;
  if (imin) {
    ++value;
  }
  if (neg) {
    str[pos++] = '-';
    value *= neg*-1;
  }
  if (value == 0) {
    str[pos++] = '0';
  } else {
    for (; pos<str_len && value != 0; ++pos) {
      str[pos] = '0' + value % 10;
      value /= 10;
    }
  }
  if (pos == str_len && value != 0) {
    return NULL;
  }
  if (pos != str_len) {
    str[pos] = '\0';
  }
  for (u8 i = neg; i<(pos-neg)/2+neg; ++i) {
    u8 tmp = str[i];
    str[i] = str[pos-!neg-i];
    str[pos-!neg-i] = tmp;
  }
  if (imin) {
    str[pos-1] = '8';
  }
  return str;
}

