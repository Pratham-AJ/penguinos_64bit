BITS 64

global gdt_flush

; Load 64-bit GDT
; Arguments (System V AMD64 ABI):
;   rdi = pointer to GDT descriptor
gdt_flush:
    lgdt [rdi]          ; Load GDT descriptor

    ; In 64-bit mode, just reload the segment registers
    ; No far jump needed - we're already in 64-bit code
    mov ax, 0x10        ; Data segment selector
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    ret

; Mark stack as non-executable
section .note.GNU-stack noalloc noexec
