#ifndef COMMON_TYPES_H
#define COMMON_TYPES_H
// Based on the ARM C/C++ implementation details


_Static_assert(sizeof(char) == 1);
#define U8_MIN ((u8)0)
#define U8_MAX ((u8)~0)
typedef unsigned char u8;
#define I8_MIN ((i8)1<<7)
#define I8_MAX (~I8_MIN)
typedef signed char i8;

_Static_assert(sizeof(short) == 2);
#define U16_MIN ((u16)0)
#define U16_MAX ((u16)~0)
typedef unsigned short u16;
#define I16_MIN ((i16)1<<15)
#define I16_MAX (~I16_MIN)
typedef signed short i16;

_Static_assert(sizeof(int) == 4);
_Static_assert(sizeof(long) == 4);
#define U32_MIN ((u32)0)
#define U32_MAX ((u32)~0)
typedef unsigned int u32;
#define I32_MIN ((i32)1<<31)
#define I32_MAX (~I32_MIN)
typedef signed int i32;

_Static_assert(sizeof(long long) == 8);
#define U64_MIN ((u64)0)
#define U64_MAX ((u64)~0)
typedef unsigned long long u64;
#define I64_MIN ((i64)1<<63)
#define I64_MAX (~I64_MIN)
typedef signed long long i64;

_Static_assert(sizeof(float) == 4);
typedef float f32;

_Static_assert(sizeof(double) == 8);
_Static_assert(sizeof(long double) == 8);
typedef double f64;


#define WORD_SIZE (sizeof(void*))
_Static_assert(WORD_SIZE == 4);
typedef unsigned int uword;
typedef signed int iword;
typedef unsigned int size_t; 
typedef signed int ptrdiff_t;

typedef _Bool bool;
_Static_assert(sizeof(bool) == 1);

#define true 1
#define false 0

#define NULL ((void*)0x0)


#endif
