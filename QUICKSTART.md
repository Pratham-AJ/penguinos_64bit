# PenguinOS 64-bit - Quick Start Guide

## System Requirements

This project requires a Linux, WSL2, or macOS environment with the x86_64 cross-compiler toolchain.

### Prerequisites

#### Ubuntu/Debian Linux
```bash
sudo apt-get update
sudo apt-get install -y \
    build-essential \
    gcc-x86-64-linux-gnu \
    binutils-x86-64-linux-gnu \
    nasm \
    grub-pc \
    xorriso \
    qemu-system-x86-64
```

#### Fedora/RHEL
```bash
sudo dnf install -y \
    gcc \
    gcc-x86_64-linux-gnu \
    binutils \
    nasm \
    grub2-tools \
    xorriso \
    qemu-system-x86
```

#### macOS (using Homebrew)
```bash
brew install nasm x86_64-elf-binutils qemu grub xorriso
```

#### Windows (using WSL2)
1. Install WSL2 with Ubuntu: [WSL Installation Guide](https://docs.microsoft.com/en-us/windows/wsl/)
2. Run from Windows Command Prompt:
```cmd
build_64bit.bat
```

Or manually in WSL:
```bash
bash build_64bit.sh
```

---

## Building

### Linux / macOS / WSL2 (Manual)

```bash
# 1. Enter project directory
cd penguinos

# 2. Run build script (automatically handles all steps)
bash build_64bit.sh

# Build output: build/os.iso
```

### Windows (via WSL2)

```cmd
REM From Command Prompt or PowerShell
cd penguinos
build_64bit.bat
```

### Manual Build (Step-by-Step)

If you prefer to build manually:

```bash
cd penguinos

# Clean previous build
rm -rf build iso/boot/kernel.bin

# Compile C files
x86_64-linux-gnu-gcc -std=c99 -ffreestanding -fno-builtin -O2 \
    -Wall -Wextra -I./include -I. -U_FORTIFY_SOURCE \
    -mcmodel=kernel -mno-red-zone -mno-sse -mno-sse2 \
    -c kernel/kernel.c -o kernel/kernel.o

# (Repeat for all .c files)

# Assemble ASM files
nasm -f elf64 boot/boot.asm -o boot/boot.o
nasm -f elf64 kernel/kernel.asm -o kernel/kernel_asm.o
nasm -f elf64 cpu/gdt.asm -o cpu/gdt_asm.o
# (Repeat for idt.asm, irq.asm, isr.asm)

# Link kernel
mkdir -p iso/boot/grub
x86_64-linux-gnu-ld -T kernel/linker.ld -o iso/boot/kernel.bin *.o cpu/*.o ...

# Create ISO
mkdir -p build
grub-mkrescue -o build/os.iso iso/
```

---

## Testing

### QEMU (Recommended)

```bash
# Basic test
qemu-system-x86_64 -cdrom build/os.iso -m 2G -vga vmware

# With debugging output
qemu-system-x86_64 -cdrom build/os.iso -m 2G -vga vmware -serial stdio

# With KVM acceleration (Linux only, if available)
qemu-system-x86_64 -cdrom build/os.iso -m 2G -vga vmware -enable-kvm
```

### Expected Output

When the OS boots successfully, you should see:
```
PENGUIN OS 64-bit
VGA text mode (no framebuffer)
Partition found and selected
FAT32 file system initialized!
Modern desktop initialized!
```

### Real Hardware

To test on real hardware:

```bash
# Write to USB drive (Linux/macOS)
# WARNING: Replace /dev/sdX with YOUR USB device!
sudo dd if=build/os.iso of=/dev/sdX bs=4M status=progress
sudo sync

# Then boot from USB on a 64-bit x86 machine
```

---

## Architecture Overview

### Boot Process (64-bit Long Mode)

1. **GRUB2** loads kernel.bin at 1MB (32-bit mode)
2. **boot.asm**:
   - Enables A20 line
   - Sets up page tables (PML4 → PDPT → PD)
   - Sets up 64-bit GDT
   - Enables PAE and LM bits
   - Switches to 64-bit code
3. **kernel.asm** calls kernel_main() in 64-bit mode
4. **kernel.c** initializes the system

### Memory Layout

```
0x0000000000000000  ┌──────────────────────┐
                    │   User Space (unused) │
                    │                      │
0x0000800000000000  ├──────────────────────┤
                    │   Canonical Hole     │
                    │   (security)         │
0xFFFF800000000000  ├──────────────────────┤
                    │   Kernel Space       │
0xFFFFFFFF80000000  ├─ Kernel Start        │
                    │                      │
                    │   Code / Data        │
                    │   Heap / Stack       │
                    │                      │
0xFFFFFFFFFFFFFFFF  └──────────────────────┘
```

### Paging (64-bit)

- **4-level paging**: PML4 → PDPT → PD → PT
- **Large pages**: 2MB per page (512 × 2MB = 1GB per PD)
- **Identity mapping**: First 1GB of physical memory

### File System: FAT32

- **Boot sector**: Extended fields for FAT32 support
- **Root directory**: Stored as cluster chain (not fixed region)
- **FAT entries**: 32-bit (vs 16-bit in FAT16)
- **Cluster chain**: Can address up to 268M clusters
- **EOC marker**: 0x0FFFFFF8

---

## Project Structure

```
penguinos/
├── boot/                 # Bootloader code
│   ├── boot.asm         # 32→64-bit transition
│   └── grub/
│       └── grub.cfg     # GRUB configuration
├── kernel/              # Kernel core
│   ├── kernel.asm       # 64-bit entry
│   ├── kernel.c         # Main kernel code
│   ├── desktop.c        # Desktop system
│   ├── boot_animation.c # Boot animation
│   └── linker.ld        # Linker script (64-bit)
├── cpu/                 # CPU management
│   ├── gdt.*            # Global Descriptor Table
│   ├── idt.*            # Interrupt Descriptor Table
│   ├── isr.*            # Exception handlers
│   └── irq.*            # Interrupt handlers
├── drivers/             # Device drivers
│   ├── screen.c         # VGA/framebuffer
│   ├── keyboard.c       # Keyboard input
│   ├── ata.c            # ATA disk controller
│   └── port.h           # I/O port operations
├── fs/                  # File system
│   ├── fat16.c/.h       # FAT32 implementation (backward compatible)
│   ├── partition.c/.h   # Partition table
│   └── path.c/.h        # Path operations
├── graphics/            # Graphics rendering
│   ├── fb.c/.h          # Framebuffer
│   ├── font.c/.h        # Font rendering
│   ├── bmp.c/.h         # BMP image loading
│   └── icon_manager.c   # Icon management
├── memory/              # Memory management
│   ├── heap.c/.h        # Heap allocator
│   └── paging.c/.h      # Virtual memory
├── apps/                # Applications
│   ├── calculator.c     # Calculator app
│   ├── snake.c          # Snake game
│   ├── texteditor.c     # Text editor
│   └── explorer.c       # File explorer
├── lib/                 # Standard library
│   ├── string.c/.h      # String functions
│   ├── common.h         # Common definitions
│   ├── stddef.h         # Standard definitions
│   └── stdint.h         # Integer types
├── include/             # Header files
│   └── *.h              # All public headers
├── build/               # Build output
│   └── os.iso           # Bootable ISO image
├── Makefile             # Build configuration
├── build_64bit.sh       # Bash build script
├── build_64bit.bat      # Windows batch script
├── BUILD_64BIT.md       # Detailed build guide
├── MIGRATION_DETAILS.md # Technical migration info
└── QUICKSTART.md        # This file
```

---

## Troubleshooting

### Build Issues

**"x86_64-linux-gnu-gcc: command not found"**
- Install the cross-compiler: `sudo apt-get install gcc-x86-64-linux-gnu`

**"nasm: command not found"**
- Install NASM: `sudo apt-get install nasm`

**"grub-mkrescue: command not found"**
- Install GRUB utilities: `sudo apt-get install grub-pc`

### Compilation Errors

**"undefined reference to `_ZN...`"**
- This is usually a C++ name mangling issue (OS should be C-only)
- Check that all .c files use `extern "C" {}` guards if needed

**Linker error: "section `.text' can't be allocated in segment"**
- Check kernel/linker.ld for correct memory layout
- Verify all symbols are defined

### Runtime Issues

**Kernel doesn't boot**
- Check QEMU output for error messages
- Try with `-serial stdio` to see console output
- Verify page tables in boot.asm

**Page Fault on startup**
- Check page table setup in boot.asm (paging.c is not used)
- Verify identity mapping covers kernel address range

**FAT32 filesystem not found**
- Verify ISO has a valid FAT32 partition
- Check ATA driver initialization in kernel output

---

## Advanced Usage

### Debugging with GDB

```bash
# Terminal 1: Run QEMU with debugging server
qemu-system-x86_64 -cdrom build/os.iso -S -s -m 2G

# Terminal 2: Connect GDB
x86_64-linux-gnu-gdb

(gdb) target remote localhost:1234
(gdb) symbol-file iso/boot/kernel.bin
(gdb) break kernel_main
(gdb) continue
```

### Serial Console Debugging

```bash
qemu-system-x86_64 -cdrom build/os.iso -m 2G -serial file:output.log
cat output.log
```

### Enable More Debugging

Modify `kernel/kernel.c` to add debug output:
```c
void kernel_main(uint64_t magic, uint64_t addr) {
    screen_print("DEBUG: kernel_main called\n");
    screen_print("DEBUG: magic = 0x");
    screen_print_hex(magic);
    screen_print("\n");
    // ... rest of init
}
```

---

## Next Development Steps

1. **Implement TSS** for user-mode support
2. **Add SYSCALL/SYSRET** fast system calls
3. **Implement demand paging** for virtual memory
4. **Add multicore support** (SMP)
5. **Implement file operations** on FAT32
6. **Add network stack** (if desired)

---

## References

- **OSDev Wiki**: https://wiki.osdev.org/
- **Intel x86-64 Manual**: https://software.intel.com/content/www/us/en/develop/articles/intel-sdm.html
- **System V AMD64 ABI**: https://gitlab.com/x86-psABIs/x86-64-ABI
- **GRUB Manual**: https://www.gnu.org/software/grub/manual/
- **FAT32 Specification**: https://en.wikipedia.org/wiki/File_Allocation_Table

---

## Support

For issues or questions:
1. Check BUILD_64BIT.md for detailed build information
2. Review MIGRATION_DETAILS.md for architecture changes
3. Check OSDev Wiki (https://wiki.osdev.org/)
4. Review kernel source code and comments

Good luck building your 64-bit OS! 🚀
