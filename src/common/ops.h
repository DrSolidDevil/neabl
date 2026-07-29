#ifndef COMMON_OPS_H
#define COMMON_OPS_H

#define cops_ispwr2(x) (x!=0&&(x&(x-1))==0)

#define cops_inrange(value, min, max) (min <= value && value <= max)


#endif
