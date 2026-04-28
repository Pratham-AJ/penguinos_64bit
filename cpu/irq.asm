BITS 64

extern irq_handler

%macro IRQ 2
global irq%1
irq%1:
    cli
    push 0              ; Error code (not used for IRQs)
    push %2             ; IRQ number
    jmp irq_common_stub
%endmacro

IRQ  0, 32
IRQ  1, 33
IRQ  2, 34
IRQ  3, 35
IRQ  4, 36
IRQ  5, 37
IRQ  6, 38
IRQ  7, 39
IRQ  8, 40
IRQ  9, 41
IRQ 10, 42
IRQ 11, 43
IRQ 12, 44
IRQ 13, 45
IRQ 14, 46
IRQ 15, 47

irq_common_stub:
    ; Save all general purpose registers
    push rbx
    push rcx
    push rdx
    push rsi
    push rdi
    push rbp
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15

    ; Save segment registers
    mov rax, ds
    push rax
    mov rax, es
    push rax

    ; Set kernel data segments
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    ; Stack layout at this point (lower address first):
    ;   [rsp + 0*8 .. 13*8] : 14 saved general-purpose regs (rbx..r15)
    ;   [rsp + 14*8 .. 15*8]: saved ds, es
    ;   [rsp + 16*8]        : IRQ number    (pushed by IRQ macro)
    ;   [rsp + 17*8]        : dummy err 0   (pushed by IRQ macro)
    ;   [rsp + 18*8 ..]     : CPU iret frame (rip, cs, rflags, rsp, ss)
    ; IRQ handler in System V AMD64 calling convention:
    ;   rdi = irq_number, rsi = saved-register frame
    mov rdi, [rsp + 16*8]            ; Get IRQ number
    mov rsi, rsp                     ; Pass stack pointer
    call irq_handler

    ; Restore segment registers
    pop rax
    mov es, ax
    pop rax
    mov ds, ax

    ; Restore general purpose registers
    pop r15
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop rbp
    pop rdi
    pop rsi
    pop rdx
    pop rcx
    pop rbx

    add rsp, 16         ; Remove error code and IRQ number

    sti
    iretq

; Mark stack as non-executable
section .note.GNU-stack noalloc noexec
