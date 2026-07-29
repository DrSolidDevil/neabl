#ifndef COMMON_BITOPS_H
#define COMMON_BITOPS_H

// Count leading zeroes
#define cbitops_clz(x) (__builtin_clz(x))
// Count trailing zeroes
#define cbitops_ctz(x) (__builtin_ctz(x))

#endif

