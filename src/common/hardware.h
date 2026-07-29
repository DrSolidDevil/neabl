#ifndef COMMON_HARDWARE_H
#define COMMON_HARDWARE_H
#include "types.h"
#include "debug.h"


enum INTERNAL_CpuArchitecture {
  CPU_ARCH_UNKNOWN = 0x0,
  CPU_ARCH_ARMV7 = 0x7,
};
typedef u8 CpuArchitecture;
STATIC_ASSERT(sizeof(INTERNAL_CpuArchitecture)<=sizeof(CpuArchitecture));

enum INTERNAL_CpuFamily {
  CPU_FAMILY_ARMV7_UNKNOWN = 0x0,
  CPU_FAMILY_ARMV7_A8 = 0xa10,
};
typedef u16 CpuFamily;
STATIC_ASSERT(sizeof(INTERNAL_CpuFamily)<=sizeof(CpuFamily));

enum INTERNAL_CpuModel {
  CPU_MODEL_UNKNOWN = 0x0,
  CPU_MODEL_ALLWINNER_A10 = 0xa10,
};
typedef u16 CpuModel;
STATIC_ASSERT(sizeof(INTERNAL_CpuModel)<=sizeof(CpuModel));

struct CpuInfo {
  CpuArchitecture arch;
  CpuFamily family;
  CpuModel model;
};

struct RamInfo {
  void* base;
  u64 size;
};

struct HWInfo {
  struct CpuInfo cpu;
  struct RamInfo ram;
  u8 reserved[256 - sizeof(struct CpuInfo) - sizeof(struct RamInfo)];
};
STATIC_ASSERT(sizeof(struct HWInfo) == 256)


#endif
