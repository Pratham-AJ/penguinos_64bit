BITS 32

; ============================================================
; Multiboot2 header for GRUB2 with 64-bit support
; ============================================================
MB_HEADER_MAGIC     equ 0xE85250D6
MB_ARCH_I386        equ 0
MB_HEADER_LEN       equ (MB_HEADER_END - MB_HEADER_START)
MB_CHECKSUM         equ -(MB_HEADER_MAGIC + MB_ARCH_I386 + MB_HEADER_LEN)

SECTION .multiboot_header
align 8
MB_HEADER_START:
    dd MB_HEADER_MAGIC          ; Magic number
    dd MB_ARCH_I386             ; Architecture
    dd MB_HEADER_LEN            ; Header length
    dd MB_CHECKSUM              ; Checksum

    ; Framebuffer tag for graphics mode
    align 8
    dw 5                        ; Tag type (framebuffer)
    dw 0                        ; Flags
    dd 20                       ; Tag size
    dd 800                      ; Width
    dd 600                      ; Height
    dd 32                       ; Depth

    ; End tag
    align 8
    dw 0                        ; Tag type (end)
    dw 0                        ; Flags
    dd 8                        ; Tag size
MB_HEADER_END:

; ============================================================
; 32-bit boot code - prepare for 64-bit long mode
; ============================================================
SECTION .text
global start
extern kernel_entry

start:
    cli
    mov esp, stack_top

    ; Save multiboot data
    mov [mb_magic], eax
    mov [mb_info],  ebx

    ; Enable A20 line (required for accessing memory > 1MB)
    call enable_a20

    ; Setup page tables for long mode
    call setup_page_tables

    ; Setup GDT for long mode
    call setup_gdt_long_mode

    ; Enable PAE (Physical Address Extension)
    mov eax, cr4
    or  eax, 0x00000020         ; Set PAE bit
    mov cr4, eax

    ; Set LM bit in EFER MSR to enable long mode
    mov ecx, 0xC0000080         ; EFER MSR
    rdmsr
    or  eax, 0x00000100         ; Set LM bit
    wrmsr

    ; Enable paging (page directory is in ebx)
    mov eax, [page_directory_ptr]
    mov cr3, eax

    mov eax, cr0
    or  eax, 0x80000001         ; Set PG bit (paging) and PE bit
    mov cr0, eax

    ; Long jump to 64-bit code
    jmp 0x08:start_64bit

; ============================================================
; 64-bit boot code
; ============================================================
BITS 64

start_64bit:
    ; Reload segment registers for 64-bit
    mov ax, 0x10                ; Data segment selector
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    ; Set up stack
    mov rsp, stack_top_64

    ; Get multiboot info pointers (load 32-bit values, zero-extended)
    mov edi, [mb_magic]
    mov esi, [mb_info]

    ; Call C kernel entry (rdi=magic, rsi=addr parameters)
    call kernel_entry

hang:
    hlt
    jmp hang

; ============================================================
; Helper functions (32-bit)
; ============================================================
BITS 32

enable_a20:
    ; Enable A20 line using keyboard controller
    cli
    call a20_wait_input
    mov al, 0xAD                ; Disable keyboard
    out 0x64, al

    call a20_wait_input
    mov al, 0xD0                ; Read controller output port
    out 0x64, al

    call a20_wait_output
    in  al, 0x60
    push eax                    ; Use 32-bit eax (we're still in 32-bit mode)

    call a20_wait_input
    mov al, 0xD1                ; Write controller output port
    out 0x64, al

    call a20_wait_input
    pop eax                     ; Use 32-bit eax (we're still in 32-bit mode)
    or  al, 0x02                ; Set A20 bit
    out 0x60, al

    call a20_wait_input
    mov al, 0xAE                ; Enable keyboard
    out 0x64, al

    call a20_wait_input
    ; Leave interrupts disabled here. The kernel will enable them once the
    ; IDT and PIC are fully initialised. Re-enabling early can cause IRQs to
    ; fire before the IDT/PIC are ready, which triple-faults to a reset and
    ; leaves the screen black on hypervisors like VirtualBox.
    ret

a20_wait_input:
    in  al, 0x64
    test al, 0x02
    jnz a20_wait_input
    ret

a20_wait_output:
    in  al, 0x64
    test al, 0x01
    jz  a20_wait_output
    ret

setup_gdt_long_mode:
    ; Load 64-bit GDT
    lgdt [gdt64_desc]
    ret

setup_page_tables:
    ; Clear 24KB (6 page tables: PML4, PDPT, PD0..PD3)
    mov edi, page_directory
    mov ecx, 4096 * 6 / 4
    xor eax, eax
    rep stosd

    ; PML4[0] → PDPT (at page_directory + 4096)
    mov eax, page_directory
    add eax, 4096
    or  eax, 0x03
    mov [page_directory], eax

    ; PDPT[0] → PD0 (page_directory + 8192)  — 0 GB to 1 GB
    mov eax, page_directory
    add eax, 8192
    or  eax, 0x03
    mov ebx, page_directory
    add ebx, 4096
    mov [ebx + 0], eax

    ; PDPT[1] → PD1 (page_directory + 12288) — 1 GB to 2 GB
    mov eax, page_directory
    add eax, 12288
    or  eax, 0x03
    mov [ebx + 8], eax

    ; PDPT[2] → PD2 (page_directory + 16384) — 2 GB to 3 GB
    mov eax, page_directory
    add eax, 16384
    or  eax, 0x03
    mov [ebx + 16], eax

    ; PDPT[3] → PD3 (page_directory + 20480) — 3 GB to 4 GB
    mov eax, page_directory
    add eax, 20480
    or  eax, 0x03
    mov [ebx + 24], eax

    ; Fill PD0: 512 × 2MB identity-mapped pages covering 0–1 GB
    mov eax, 0x83               ; Present | Write | PS (2MB page)
    mov ebx, page_directory
    add ebx, 8192
    mov ecx, 512
.fill_pd0_loop:
    mov [ebx], eax
    add eax, 0x200000
    add ebx, 8
    loop .fill_pd0_loop

    ; Fill PD1: 512 × 2MB pages covering 1–2 GB  (eax = 0x40000083 here)
    mov ebx, page_directory
    add ebx, 12288
    mov ecx, 512
.fill_pd1_loop:
    mov [ebx], eax
    add eax, 0x200000
    add ebx, 8
    loop .fill_pd1_loop

    ; Fill PD2: 512 × 2MB pages covering 2–3 GB  (eax = 0x80000083 here)
    mov ebx, page_directory
    add ebx, 16384
    mov ecx, 512
.fill_pd2_loop:
    mov [ebx], eax
    add eax, 0x200000
    add ebx, 8
    loop .fill_pd2_loop

    ; Fill PD3: 512 × 2MB pages covering 3–4 GB  (eax = 0xC0000083 here)
    mov ebx, page_directory
    add ebx, 20480
    mov ecx, 512
.fill_pd3_loop:
    mov [ebx], eax
    add eax, 0x200000
    add ebx, 8
    loop .fill_pd3_loop

    ; Save PML4 address for CR3
    mov eax, page_directory
    mov [page_directory_ptr], eax
    ret

SECTION .data
align 16

; GDT for 64-bit long mode
gdt64:
    dq 0x0000000000000000       ; NULL descriptor
    dq 0x00209A0000000000       ; 64-bit code segment (offset 0x08)
    dq 0x0000920000000000       ; 64-bit data segment (offset 0x10)

gdt64_desc:
    dw (gdt64_desc - gdt64 - 1) ; GDT limit
    dq gdt64                    ; GDT base

; Page table pointers
page_directory_ptr: dd 0

align 4096
page_directory:
    times 4096 db 0             ; PML4  (offset 0x0000)
    times 4096 db 0             ; PDPT  (offset 0x1000)
    times 4096 db 0             ; PD0   (offset 0x2000) — 0–1 GB
    times 4096 db 0             ; PD1   (offset 0x3000) — 1–2 GB
    times 4096 db 0             ; PD2   (offset 0x4000) — 2–3 GB
    times 4096 db 0             ; PD3   (offset 0x5000) — 3–4 GB

page_directory_pdpt_offset equ 0x1000    ; PDPT at 4 KB offset
page_directory_pd_offset   equ 0x2000    ; PD0  at 8 KB offset

SECTION .bss
align 16
    stack_bottom:
        resb 32768              ; 32 KB stack (32-bit)
    stack_top:

align 16
    stack_bottom_64:
        resb 65536              ; 64 KB stack (64-bit)
    stack_top_64:

SECTION .data
    mb_magic: dd 0
    mb_info:  dd 0

; Mark stack as non-executable
section .note.GNU-stack noalloc noexec
