#!/bin/bash
# ============================================================================
# PenguinOS 64-bit Build Script
# Builds a 64-bit bootable OS with FAT32 file system
# ============================================================================

set -e  # Exit on error

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Get script directory
SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
cd "$SCRIPT_DIR"

echo -e "${BLUE}========================================${NC}"
echo -e "${BLUE}  PenguinOS 64-bit Build System${NC}"
echo -e "${BLUE}========================================${NC}"
echo ""

# ============================================================================
# 1. Check Prerequisites
# ============================================================================
echo -e "${YELLOW}[1/6] Checking prerequisites...${NC}"

check_command() {
    if ! command -v "$1" &> /dev/null; then
        echo -e "${RED}✗ $1 not found${NC}"
        echo -e "${YELLOW}  Install with: sudo apt-get install $2${NC}"
        return 1
    else
        version=$("$1" --version 2>/dev/null | head -n1 || echo "installed")
        echo -e "${GREEN}✓ $1 ($version)${NC}"
        return 0
    fi
}

required_commands=(
    "x86_64-linux-gnu-gcc:gcc-x86-64-linux-gnu"
    "x86_64-linux-gnu-ld:binutils-x86-64-linux-gnu"
    "nasm:nasm"
    "grub-mkrescue:grub-pc"
    "xorriso:xorriso"
)

missing=0
for cmd_pkg in "${required_commands[@]}"; do
    cmd="${cmd_pkg%:*}"
    pkg="${cmd_pkg#*:}"
    if ! check_command "$cmd" "$pkg"; then
        missing=1
    fi
done

if [ $missing -eq 1 ]; then
    echo -e "${RED}✗ Missing required tools. Install them and try again.${NC}"
    exit 1
fi

echo ""

# ============================================================================
# 2. Clean Previous Build
# ============================================================================
echo -e "${YELLOW}[2/6] Cleaning previous build artifacts...${NC}"

if [ -d "build" ]; then
    rm -rf build
    echo -e "${GREEN}✓ Removed build directory${NC}"
fi

if [ -f "iso/boot/kernel.bin" ]; then
    rm -f iso/boot/kernel.bin
    echo -e "${GREEN}✓ Removed old kernel${NC}"
fi

echo ""

# ============================================================================
# 3. Compile C Files
# ============================================================================
echo -e "${YELLOW}[3/6] Compiling C source files...${NC}"

mkdir -p build

# Compiler flags
CFLAGS="-std=c99 -ffreestanding -fno-builtin -fno-pic -fno-pie -O2 -Wall -Wextra"
CFLAGS="$CFLAGS -I./include -I. -U_FORTIFY_SOURCE"
CFLAGS="$CFLAGS -mcmodel=large -mno-red-zone -mno-sse -mno-sse2 -mno-sse3"

c_files=$(find . -name "*.c" -type f | grep -E "(kernel|cpu|drivers|fs|graphics|apps|memory|lib)" | sort)
object_files=""

for cfile in $c_files; do
    objfile="${cfile%.c}.o"
    echo "  Compiling: $cfile → $objfile"
    x86_64-linux-gnu-gcc $CFLAGS -c "$cfile" -o "$objfile"
    object_files="$object_files $objfile"
done

echo -e "${GREEN}✓ C compilation complete${NC}"
echo ""

# ============================================================================
# 4. Assemble ASM Files
# ============================================================================
echo -e "${YELLOW}[4/6] Assembling ASM source files...${NC}"

asm_files=$(find . -name "*.asm" -type f | sort)

for asmfile in $asm_files; do
    objfile="${asmfile%.asm}.o"
    # Handle special naming for files with matching .c
    if [ -f "${asmfile%.asm}.c" ] && [ "$asmfile" != "./boot/boot.asm" ]; then
        objfile="${asmfile%.asm}_asm.o"
    fi
    echo "  Assembling: $asmfile → $objfile"
    nasm -f elf64 "$asmfile" -o "$objfile"
    object_files="$object_files $objfile"
done

echo -e "${GREEN}✓ ASM assembly complete${NC}"
echo ""

# ============================================================================
# 5. Link Kernel
# ============================================================================
echo -e "${YELLOW}[5/6] Linking kernel binary...${NC}"

mkdir -p iso/boot/grub

echo "  Linking: all objects → iso/boot/kernel.bin"
mkdir -p build
x86_64-linux-gnu-ld -T kernel/linker.ld -o build/kernel.elf $object_files

# Convert ELF to raw binary for GRUB2
cp build/kernel.elf iso/boot/kernel.bin

if [ -f "iso/boot/kernel.bin" ]; then
    kernel_size=$(stat -f%z "iso/boot/kernel.bin" 2>/dev/null || stat -c%s "iso/boot/kernel.bin" 2>/dev/null || echo "?")
    echo -e "${GREEN}✓ Kernel linked successfully (size: $kernel_size bytes)${NC}"
else
    echo -e "${RED}✗ Kernel linking failed${NC}"
    exit 1
fi

echo ""

# ============================================================================
# 6. Create Bootable ISO
# ============================================================================
echo -e "${YELLOW}[6/6] Creating bootable ISO image...${NC}"

# Copy GRUB config if needed
if [ ! -f "iso/boot/grub/grub.cfg" ]; then
    cp boot/grub/grub.cfg iso/boot/grub/grub.cfg
    echo -e "${GREEN}✓ Copied GRUB configuration${NC}"
fi

mkdir -p build

echo "  Creating ISO: build/os.iso"
grub-mkrescue -o build/os.iso iso/ 2>/dev/null

if [ -f "build/os.iso" ]; then
    iso_size=$(stat -f%z "build/os.iso" 2>/dev/null || stat -c%s "build/os.iso" 2>/dev/null || echo "?")
    echo -e "${GREEN}✓ ISO created successfully (size: $iso_size bytes)${NC}"
else
    echo -e "${RED}✗ ISO creation failed${NC}"
    exit 1
fi

echo ""

# ============================================================================
# Build Complete
# ============================================================================
echo -e "${BLUE}========================================${NC}"
echo -e "${GREEN}✓ Build Complete!${NC}"
echo -e "${BLUE}========================================${NC}"
echo ""
echo -e "${YELLOW}Bootable image created: ${GREEN}build/os.iso${NC}"
echo ""
echo -e "${YELLOW}To test in QEMU:${NC}"
echo -e "  ${BLUE}qemu-system-x86_64 -cdrom build/os.iso -m 2G -vga vmware${NC}"
echo ""
echo -e "${YELLOW}To create bootable USB (Linux):${NC}"
echo -e "  ${BLUE}sudo dd if=build/os.iso of=/dev/sdX bs=4M status=progress${NC}"
echo -e "  ${BLUE}(Replace /dev/sdX with your USB device)${NC}"
echo ""
