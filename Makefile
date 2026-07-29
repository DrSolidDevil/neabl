SHELL:=/usr/bin/bash
.SHELLFLAGS:=-eu -o pipefail -c
CHAIN:=arm-none-eabi
CC:=$(CHAIN)-gcc
C_VERSION:=gnu99
OPTIMIZATION_LEVEL:=1
WARNINGS:=-Wall -Wextra -Wno-sign-compare
TARGET_FLAGS:=-march="armv7-a+neon-vfpv3" -mlittle-endian -mfloat-abi=hard 
CFLAGS:=$(WARNINGS) -std=$(C_VERSION) -O$(OPTIMIZATION_LEVEL) $(TARGET_FLAGS) -mabi=aapcs \
-ffreestanding -mapcs-frame -nostdlib -mno-unaligned-access
ASFLAGS=$(TARGET_FLAGS)
AS:=$(CHAIN)-as
LDFLAGS:=
LD_SEARCHDIR:=$(shell dirname $(shell $(CC) -print-libgcc-file-name))
LDLIBS:=gcc


CONF_SHORT_LOGS:=false
CONF_DEBUG:=false
CONF_PROGRAM_NAME:=kern

CFLAGS+=-DPROGRAM_NAME=$(CONF_PROGRAM_NAME)

ifeq ($(CONF_SHORT_LOGS),true)
CFLAGS+=-DSHORT_LOGS
endif
ifeq ($(CONF_DEBUG),true)
CFLAGS+=-DDEBUG
endif

_SETUP_COMMAND:=$(shell if [ ! -d $(build_dir) ]; then mkdir $(build_dir); fi)

build_dir:=./build
src_dir:=./src

core_files:=$(shell find $(src_dir)/core -name *.c)
hardware_files:=$(shell find $(src_dir)/hardware -name *.c)
storage_files:=$(shell find $(src_dir)/storage -name *.c)
common_files:=$(shell find -L $(src_dir)/common -name *.c)

# Allows unit suffixes
bootimg_size:=8M

# In sectors
fs_start:=2048
fs_size:=8192

# In sectors
fs_cluster_size:=2
fs_num_fats:=1

ifeq ($(shell expr $(fs_size) / $(fs_cluster_size) \< 4085), 1)
$(error Total clusters is less than 4085 (FAT12))
endif
ifeq ($(shell expr $(fs_size) / $(fs_cluster_size) \>= 65525), 1)
$(error Total clusters is equal or greater than 65525 (FAT32))
endif

fs_id:=4
# If number of sectors is larger than 65536 or after first 32 MiB then it is 0x6
ifeq ($(shell expr $(fs_size) \>= 65536),1)
fs_id:=6
endif
ifeq ($(shell expr $(fs_start) \>= 65536),1)
fs_id:=6
endif

.PHONY: all mkbin mkboot clean

all: mkboot

mkbin: neabl.o
	$(CHAIN)-objcopy $(build_dir)/neabl.o $(build_dir)/neabl.bin -O binary

base.img:
	dd if=/dev/zero of=$(build_dir)/base.img bs=$(bootimg_size) count=1
	printf '$(fs_start),$(fs_size),$(fs_id),*\n' | sfdisk -uS $(build_dir)/base.img
	mkfs.fat -F 16 -f $(fs_num_fats) -S 512 -s $(fs_cluster_size) -D 0x80 -M 0xf8 --offset=$(fs_start) $(build_dir)/base.img

mkboot: base.img mkbin
	cat <(head -c 8192 $(build_dir)/base.img) $(build_dir)/neabl.bin > $(build_dir)/0.img
	truncate -s 64K $(build_dir)/0.img
	cat $(build_dir)/0.img <(tail -c +2 <(tail -c +64K $(build_dir)/base.img)) \
	> $(build_dir)/bootable.img

	

neabl.o: core.o hardware.o common.o storage.o
	$(AS) $(ASFLAGS) $(src_dir)/start.s -o $(build_dir)/start.o
	$(CHAIN)-ld $(foreach f,$^,$(build_dir)/$(f)) $(build_dir)/start.o \
	-T linker.ld $(foreach d,$(LD_SEARCHDIR),-L $(d)) \
	$(foreach lib,$(LDLIBS),-l $(lib)) -o $(build_dir)/neabl.o 

core.o: 
	$(CC) $(CFLAGS) $(core_files) -r -o $(build_dir)/core.o
hardware.o: 
	$(CC) $(CFLAGS) $(hardware_files) -r -o $(build_dir)/hardware.o
storage.o: 
	$(CC) $(CFLAGS) $(storage_files) -r -o $(build_dir)/storage.o
common.o:
	$(CC) $(CFLAGS) $(common_files) -r -o $(build_dir)/common.o

clean:
	-rm $(build_dir)/*.o
	-rm $(build_dir)/neabl.bin
	-rm $(build_dir)/base.img



