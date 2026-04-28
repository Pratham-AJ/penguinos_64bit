# PenguinOS 64-bit with FAT32 - Build Guide

## Overview
This document describes the upgraded **PenguinOS** which has been migrated from a 32-bit (i686) architecture with FAT16 file system to a modern **64-bit (x86-64) architecture with FAT32** file system.

## What Changed

### 1. **Architecture Upgrade: 32-bit → 64-bit (x86-64)**
- **Boot Process**: Complete overhaul from 32-bit protected mode to 64-bit long mode
- **Bootloader**: GRUB2 with Multiboot2 support
- **Memory Addressing**: Full 64-bit virtual address space (0xFFFFFFFF80000000 for kernel)
- **Calling Convention**: System V AMD64 ABI (rdi, rsi, rdx, rcx, r8, r9 for parameters)

### 2. **File System: FAT16 → FAT32**
- **Cluster Size**: Support for larger partitions (> 2GB)
- **Root Directory**: Now a cluster instead of fixed-size region
- **FAT Chain**: 32-bit cluster entries (vs 16-bit in FAT16)
- **API Compatibility**: Existing functions (`fat16_*`) still work with FAT32

### 3. **Key Files Modified**

#### Boot & Kernel
- `boot/boot.asm` - 64-bit boot code with long mode setup
- `kernel/kernel.asm` - 64-bit kernel entry point
- `kernel/kernel.c` - Updated to use 64-bit types and Multiboot2
- `kernel/linker.ld` - 64-bit memory layout

#### CPU Management
- `cpu/gdt.c/.asm/.h` - 64-bit GDT structures
- `cpu/idt.c/.asm/.h` - 64-bit IDT with 16-byte entries
- `cpu/isr.asm/.c/.h` - 64-bit exception handlers
- `cpu/irq.asm/.c/.h` - 64-bit interrupt handlers

#### File System
- `fs/fat16.c/.h` - FAT32 implementation (backward compatible naming)
- `include/fat16.h` - FAT32 structures and API

#### Build System
- `Makefile` - Updated for x86_64-linux-gnu compiler and elf64 format

## Prerequisites

### Linux/WSL Development Environment
```bash
# Ubuntu/Debian
sudo apt-get install build-essential nasm grub-pc xorriso qemu-system-x86-64 gcc-x86-64-linux-gnu binutils-x86-64-linux-gnu

# Alternative cross-compiler setup (if not in standard repos)
# See tools/cross-compiler.txt for detailed setup
```

### Verify Cross-Compiler Installation
```bash
x86_64-linux-gnu-gcc --version    # Should be version 10+
x86_64-linux-gnu-ld --version
nasm -version
grub-mkrescue --version
```

## Building PenguinOS 64-bit

### Step 1: Clean Previous Builds
```bash
cd /path/to/penguinos
make clean
```

### Step 2: Build Kernel
```bash
make all
```

This will:
- Compile all C files with x86_64-linux-gnu-gcc
- Assemble all ASM files with nasm -f elf64
- Link everything into iso/boot/kernel.bin
- Create the bootable ISO

### Step 3: Build ISO Image
```bash
make iso
```

This creates `build/os.iso` - a bootable ISO image.

### Step 4: Test with QEMU
```bash
# 64-bit mode with framebuffer
qemu-system-x86_64 -cdrom build/os.iso -m 2G -vga vmware

# With debugging output
qemu-system-x86_64 -cdrom build/os.iso -m 2G -vga vmware -serial stdio

# For KVM acceleration (if available)
qemu-system-x86_64 -cdrom build/os.iso -m 2G -vga vmware -enable-kvm
```

## Boot Sequence (64-bit)

1. **GRUB2 Bootloader** → Loads kernel in 32-bit protected mode
2. **boot.asm (32-bit)** → A20 line enable → Page table setup
3. **GDT Setup** → Load 64-bit GDT
4. **Long Mode Transition** → Enable PAE, set LM bit in EFER MSR, enable paging
5. **Kernel Jump** → Far jump to 64-bit code
6. **kernel.asm (64-bit)** → Call kernel_main()
7. **Kernel Main** → Initialize GDT, IDT, IRQ, devices, filesystem

## Memory Layout (64-bit)

```
0x0000000000000000 ─────────────────┐
                                    │ User space
                                    │ (not used in this kernel)
0x0000800000000000 ─────────────────┤
                                    │ (reserved)
                                    │
0xFFFF800000000000 ─────────────────┤
                                    │ Kernel space
0xFFFFFFFF80000000 ─────────────────┼─ Kernel code/data start
                                    │
                                    │ Kernel heap/stack
                                    │
0xFFFFFFFFFFFFFFFF ─────────────────┘
```

## FAT32 Support

The filesystem implementation handles FAT32 transparently through the existing API:

```c
/* Initialize FAT32 filesystem */
fat16_fs_t fs;
fat16_init(&fs);

/* Read file */
fat16_file_t file;
fat16_open_file(&fs, "CONFIG.TXT", &file);
uint8_t buffer[512];
fat16_read_file(&fs, &file, buffer, sizeof(buffer));
```

### Key FAT32 Constants
- **EOC (End Of Cluster)**: `0x0FFFFFF8` (vs 0xFFF8 in FAT16)
- **Bad Cluster**: `0x0FFFFFF7`
- **Free Cluster**: `0x00000000`
- **Root Cluster**: Usually `0x00000002`

## GDT/IDT Changes for 64-bit

### GDT (Global Descriptor Table)
- Simpler: Only code and data segments (no separate 64-bit TSS in this kernel)
- Code Descriptor: `0x00209A0000000000` (Present, Long Mode, Executable)
- Data Descriptor: `0x0000920000000000` (Present, Writable)

### IDT (Interrupt Descriptor Table)
- **16 bytes per entry** (vs 8 bytes in 32-bit)
- Supports up to 256 interrupt handlers
- IST (Interrupt Stack Table) support

### Exception Handlers
- **ISR 0-31**: CPU exceptions (divide by zero, page fault, etc.)
- **ISR 32-47**: Hardware interrupts (timer, keyboard, etc.)
- **ISR 48-255**: Available for user ISRs

## Calling Convention (System V AMD64 ABI)

```c
void func(uint64_t a, uint64_t b, uint64_t c, uint64_t d, uint64_t e, uint64_t f) {
    // a = rdi, b = rsi, c = rdx, d = rcx, e = r8, f = r9
    // Additional parameters on stack (rbp + offset)
}

// Example ISR handler
void isr_handler(uint64_t int_no, uint64_t err_code, registers_t *regs) {
    // int_no in rdi, err_code in rsi, regs in rdx
}
```

## Compiler Flags Explanation

```make
CFLAGS = -std=c99 -ffreestanding -fno-builtin -O2 \
         -mcmodel=kernel -mno-red-zone -mno-sse -mno-sse2
```

- **`-mcmodel=kernel`**: Kernel code model (rip-relative addressing)
- **`-mno-red-zone`**: Disable AMD64 red zone (not allowed in kernel)
- **`-mno-sse*`**: Disable SSE instructions (OS-specific context preservation needed)
- **`-ffreestanding`**: Don't link standard C library
- **`-fno-builtin`**: Don't use compiler built-in functions

## Troubleshooting

### Build Errors

**"x86_64-linux-gnu-gcc: command not found"**
- Install the cross-compiler package for your distro
- Or set up cross-compiler from source (see tools/cross-compiler.txt)

**"elf64: Unknown format"**
- Verify NASM version: `nasm -version` (must be 2.10+)
- Check Makefile for correct -f format

### Runtime Issues

**Kernel doesn't boot in QEMU**
- Verify GRUB2 can load the kernel
- Check console for error messages
- Try simpler test: replace kernel_main() with `while(1) __asm__("hlt");`

**Page Fault on startup**
- Check page table setup in boot.asm
- Verify kernel memory mapping in linker.ld

**Filesystem initialization fails**
- Ensure ISO has FAT32 filesystem (not FAT16)
- Check ATA driver initialization

## Next Steps

1. **Create a bootable USB drive**:
```bash
sudo dd if=build/os.iso of=/dev/sdX bs=4M status=progress
# (Replace /dev/sdX with your USB device)
```

2. **Test on real hardware**
   - Boot from USB on an x86-64 machine
   - Check serial console for debugging output

3. **Further development**
   - Implement TSS (Task State Segment) for proper privilege levels
   - Add syscall/sysret support for fast system calls
   - Implement full paging with demand loading
   - Add more device drivers

## References

- [System V AMD64 ABI](https://gitlab.com/x86-psABIs/x86-64-ABI)
- [Intel 64 and IA-32 Architectures Manual](https://software.intel.com/content/www/us/en/develop/articles/intel-sdm.html)
- [FAT32 Specification](https://en.wikipedia.org/wiki/File_Allocation_Table#FAT32)
- [GRUB2 Documentation](https://www.gnu.org/software/grub/manual/)
