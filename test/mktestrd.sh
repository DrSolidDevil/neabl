if [ ! -d build ]; then
  mkdir build
fi
arm-none-eabi-as -march="armv7-a+neon-vfpv3" -mlittle-endian -mfloat-abi=hard test.s -o build/testa.o
arm-none-eabi-gcc test.c -O1 -std=gnu99 -Wall -Wextra -Wno-sign-compare -r -o build/testc.o -march="armv7-a+neon-vfpv3" -mlittle-endian -mfloat-abi=hard -mabi=aapcs -ffreestanding -mapcs-frame -nostdlib -mno-unaligned-access
arm-none-eabi-gcc ../src/hardware/uart.c -O1 -std=gnu99 -Wall -Wextra -Wno-sign-compare -r -o build/uart.o -march="armv7-a+neon-vfpv3" -mlittle-endian -mfloat-abi=hard -mabi=aapcs -ffreestanding -mapcs-frame -nostdlib -mno-unaligned-access
arm-none-eabi-ld build/testa.o build/testc.o build/uart.o -T test.ld -L $(dirname $(arm-none-eabi-gcc -print-libgcc-file-name)) -lgcc -o build/out.o 
arm-none-eabi-objcopy build/out.o build/kern -O binary
cp build/kern .
echo kern | cpio -ov -H bin > build/RAMDISK
rm kern





