; ================================
; kernel.asm - 64-bit Kernel ASM entry
; ================================
BITS 64

SECTION .text
global kernel_entry
extern kernel_main

; Kernel entry point (64-bit)
; Parameters in 64-bit calling convention:
;   rdi = multiboot magic
;   rsi = multiboot info pointer
kernel_entry:
    ; Ensure stack is 16-byte aligned for System V AMD64 ABI
    and rsp, ~15

    ; Arguments already in rdi, rsi (64-bit calling convention)
    ; Call kernel_main(magic, info)
    call kernel_main

halt:
    cli
    hlt
    jmp halt

; Mark stack as non-executable (required for modern x86-64)
section .note.GNU-stack noalloc noexec
