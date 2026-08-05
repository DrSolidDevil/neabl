# Neabl
*Not Even an Actual BootLoader* \
It is not pretty, it is not efficient, but it works.

### Process
Reads FAT16 from MBR entry 1 and finds /RAMDISK which is in the old binary CPIO format \
it then loads that ramdisk into memory then it copies a file <CONF_PROGRAM_NAME> to \
a specified location then calls it, passing the base address of the ramdisk as an argument. \

### Header
First 8 bytes of the image to be the magic numbers: 0x00736b6962696469 \
After that a pointer for the location the file should be placed at; \
After that a it expects a pointer to the entry point \
The pointers are sized according to architecture (ARM 32 bit means 4B pointers). \

### Build and run test
If it everything is ok then you should see "SUCCESS!!!"
```bash
make
cd test && bash mktestrd.sh && cd ..
bash put_file.sh test/build/RAMDISK RAMDISK
qemu-system-arm -machine cubieboard -drive file=./build/bootable.img,format=raw,if=sd -m 512 -d unimp,mmu,int -serial stdio
```

### Make options
CONF_SHORT_LOGS: Shorter runtime logs \
CONF_DEBUG: enable debug stuff, e.g. debug logs \
CONF_PROGRAM_NAME: The name of the program to load. \

Due to alignment which i don't care enough to fix you may only \
use paths which are a multiple of four for the ramdisk entry. \

### Guest mount/unmount
mount: guestmount -a <image> <mountpoint> -m '/dev/sda1' -o uid=$UID \
unmount: fusermount -u <mountpoint>

