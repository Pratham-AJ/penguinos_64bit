# Compiler & tools (64-bit x86-64 cross-compiler)
CC      = x86_64-linux-gnu-gcc
LD      = x86_64-linux-gnu-ld
ASM     = nasm
GRUB    = grub-mkrescue

# Compiler flags for 64-bit kernel
# -mcmodel=large: large code model (64-bit far addressing)
# -fno-pic -fno-pie: disable position independent code/executable
# -mno-red-zone: disable red zone (not allowed in kernel)
# -D_FORTIFY_SOURCE=0 prevents __memset_chk/__memcpy_chk in freestanding builds
CFLAGS  = -std=c99 -ffreestanding -fno-builtin -fno-pic -fno-pie -O2 -Wall -Wextra \
          -I./include -I. -U_FORTIFY_SOURCE \
          -mcmodel=large -mno-red-zone -mno-sse -mno-sse2 -mno-sse3

# Output
ISO     = build/os.iso
KERNEL  = iso/boot/kernel.bin

# C source files (compiled to matching .o)
KERNEL_C_OBJ  = kernel/kernel.o kernel/desktop.o kernel/boot_animation.o
CPU_C_OBJ     = cpu/gdt.o cpu/idt.o cpu/irq.o cpu/isr.o
DRIVERS_OBJ   = drivers/ata.o drivers/keyboard.o drivers/screen.o drivers/mbr.o
FS_OBJ        = fs/fat16.o fs/partition.o fs/path.o
GRAPHICS_OBJ  = graphics/fb.o graphics/font.o graphics/bmp.o graphics/resource_manager.o graphics/icon_manager.o
APPS_OBJ      = apps/calculator.o apps/texteditor.o apps/snake.o apps/explorer.o
MEMORY_OBJ    = memory/heap.o memory/paging.o
RESOURCES_OBJ = resources/resource_manager.o
LIB_OBJ       = lib/string.o

# ASM files — files that share a basename with a .c file use _asm.o
# to avoid the same-name collision. boot.asm has no matching .c, so it stays boot.o.
BOOT_OBJ      = boot/boot.o
KERNEL_ASM_OBJ = kernel/kernel_asm.o
CPU_ASM_OBJ   = cpu/gdt_asm.o cpu/idt_asm.o cpu/irq_asm.o cpu/isr_asm.o

ALL_OBJ = $(BOOT_OBJ) $(KERNEL_C_OBJ) $(KERNEL_ASM_OBJ) \
          $(CPU_C_OBJ) $(CPU_ASM_OBJ) \
          $(DRIVERS_OBJ) $(FS_OBJ) $(GRAPHICS_OBJ) $(APPS_OBJ) $(MEMORY_OBJ) $(LIB_OBJ)

.PHONY: iso clean all

all: resources $(KERNEL)
	@echo "Build complete"

$(KERNEL): $(ALL_OBJ)
	mkdir -p build
	$(LD) -T kernel/linker.ld -o build/kernel.elf $(ALL_OBJ)
	cp build/kernel.elf iso/boot/kernel.bin

# C files → .o
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# boot/boot.asm → boot/boot.o  (no name conflict)
boot/boot.o: boot/boot.asm
	$(ASM) -f elf64 $< -o $@

# ASM files that share a basename with a .c file → _asm.o
kernel/kernel_asm.o: kernel/kernel.asm
	$(ASM) -f elf64 $< -o $@

cpu/gdt_asm.o: cpu/gdt.asm
	$(ASM) -f elf64 $< -o $@

cpu/idt_asm.o: cpu/idt.asm
	$(ASM) -f elf64 $< -o $@

cpu/irq_asm.o: cpu/irq.asm
	$(ASM) -f elf64 $< -o $@

cpu/isr_asm.o: cpu/isr.asm
	$(ASM) -f elf64 $< -o $@

resources:
	@mkdir -p resources
	@echo "Resources directory created"
	@echo "Run: python3 tools/asset_manager.py"  to download assets

iso: $(KERNEL)
	mkdir -p iso/boot/grub
	cp boot/grub/grub.cfg iso/boot/grub/grub.cfg
	rm -f iso/boot/grub/make
	mkdir -p build
	$(GRUB) -o $(ISO) iso/

clean:
	rm -f $(ALL_OBJ)
	rm -f $(KERNEL)
	rm -f $(ISO)
	rm -f iso/boot/grub/make
	rm -f kernel/kernel_asm.o cpu/gdt_asm.o cpu/idt_asm.o cpu/irq_asm.o cpu/isr_asm.o
