.extern main
.globl _start
.section .text.start
.quad 0x00736b6962696469
.word 0x40004000
.word _start
_start:
bl main

infinite_loop:
mov r2, #0xffff
mov sp, #0x50000000
b infinite_loop

