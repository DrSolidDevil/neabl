@ Initial stuff for getting loaded by the boot rom (BROM)
@ Do not fuck with the section placement in the linker, the sections should be ordered like they are here!


.extern main
.globl _start
.section .text.start
_start:
bl give_nonsecure_permissions
bl disable_secure_world
bl enable_vfp_and_neon
bl stack_setup
@ bl disable_strict_alignment
bl main

infinite_loop:
b infinite_loop

give_nonsecure_permissions:
ldr r0, =nacr_config
ldr r0, [r0]
mcr p15, 0, r0, c1, c1, 2 
ldr r0, =cacr_config
ldr r0, [r0]
mcr p15, 0, r0, c1, c0, 2 
isb
bx lr

@ If one was to try to access the Secure Configuration Register
@ while not being in secure world then it generates an UND exception
disable_secure_world:
ldr r0, =scr_config
ldr r0, [r0]
mcr p15, 0, r0, c1, c1, 0
bx lr

stack_setup:
ldr r0, =stack_top
ldr sp, [r0]
bx lr

enable_vfp_and_neon:
ldr r0, =fpexc_config
ldr r0, [r0]
vmsr fpexc, r0
bx lr

disable_strict_alignment:
mrc p15, 0, r0, c1, c0, 0
bic r0, #1<<1
mcr p15, 0, r0, c1, c0, 0
isb
bx lr

.section .rodata.start
.align 2
@ PLE [18]: 1 = PLE registers can be used in nonsecure state
@ TL [17]: 1 = Lockable TLB entries can be allocated in nonsecure state
@ CL [16]: 1 = lockdown entries can be allocated in nonsecure state
@ CP<n> [13:0]: 1 = coprocessor can be accessed in non secure state
nacr_config: .word 0x73fff
@ CP<n> [27:0]: b01 = Privileged mode access only
cacr_config: .word 0x5555555
@ NS [0]: 1 = nonsecure
@ IRQ [1]: 0 = branch to IRQ mode on an IRQ exception
@ FIQ [2]: 0 = branch to FIQ mode on an FIQ exception 
@ EA [3]: 0 = branch to abort mode on an External Abort exception
@ FW [4]: 1 = enable modification of the F bit in the CPSR in the Nonsecure state.
@ AW [5]: 1 = enable modification of the A bit in the CPSR in the Nonsecure state.
scr_config: .word 0x31
@ EX [31]: 0 = Only significant state is saved upon an exception occuring
@ EN [30]: 1 = Enable Advanced SIMD and Floating point extensions
fpexc_config: .word 0x40000000
@ Top of SRAM is 0xbfff, 0xbffc is the highest aligned address.
stack_top: .word 0xbffc






