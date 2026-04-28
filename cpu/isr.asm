
BITS 64

extern isr_handler

%macro ISR_NOERRCODE 1
global isr%1
isr%1:
    cli
    push 0              ; Dummy error code
    push %1             ; Interrupt number
    jmp isr_common_stub
%endmacro

%macro ISR_ERRCODE 1
global isr%1
isr%1:
    cli
    push %1             ; Interrupt number (error code already pushed by CPU)
    jmp isr_common_stub
%endmacro

; CPU exceptions 0-31
ISR_NOERRCODE  0    ; Divide by zero
ISR_NOERRCODE  1    ; Debug
ISR_NOERRCODE  2    ; NMI
ISR_NOERRCODE  3    ; Breakpoint
ISR_NOERRCODE  4    ; Overflow
ISR_NOERRCODE  5    ; Bound range exceeded
ISR_NOERRCODE  6    ; Invalid opcode
ISR_NOERRCODE  7    ; Device not available
ISR_ERRCODE    8    ; Double fault
ISR_NOERRCODE  9    ; Coprocessor segment overrun
ISR_ERRCODE   10    ; Invalid TSS
ISR_ERRCODE   11    ; Segment not present
ISR_ERRCODE   12    ; Stack-segment fault
ISR_ERRCODE   13    ; General protection fault
ISR_ERRCODE   14    ; Page fault
ISR_NOERRCODE 15
ISR_NOERRCODE 16    ; x87 FPU error
ISR_NOERRCODE 17    ; Alignment check
ISR_NOERRCODE 18    ; Machine check
ISR_NOERRCODE 19    ; SIMD FP exception
ISR_NOERRCODE 20
ISR_NOERRCODE 21
ISR_NOERRCODE 22
ISR_NOERRCODE 23
ISR_NOERRCODE 24
ISR_NOERRCODE 25
ISR_NOERRCODE 26
ISR_NOERRCODE 27
ISR_NOERRCODE 28
ISR_NOERRCODE 29
ISR_NOERRCODE 30
ISR_NOERRCODE 31

isr_common_stub:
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
    ;   [rsp + 16*8]        : interrupt number (pushed by ISR macro)
    ;   [rsp + 17*8]        : error code (CPU-pushed for vectors with err code,
    ;                          dummy 0 pushed by ISR_NOERRCODE otherwise)
    ;   [rsp + 18*8 ..]     : CPU iret frame (rip, cs, rflags, rsp, ss)
    ; ISR handler in System V AMD64 calling convention:
    ;   rdi = interrupt_number, rsi = error_code, rdx = saved-register frame
    mov rdi, [rsp + 16*8]            ; Get interrupt number
    mov rsi, [rsp + 17*8]            ; Get error code
    mov rdx, rsp                     ; Pass stack pointer
    call isr_handler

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

    add rsp, 16         ; Remove error code and interrupt number

    iretq

; Mark stack as non-executable
section .note.GNU-stack noalloc noexec
