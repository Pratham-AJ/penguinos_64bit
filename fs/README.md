# FAT16 File System for Penguin OS

This directory contains the FAT16 file system implementation for Penguin OS, including disk I/O and file access capabilities.

## Components

### `drivers/ata.h` and `drivers/ata.c`
ATA/IDE disk driver for reading sectors from disk using PIO (Programmed I/O) mode.

**Key Functions:**
- `ata_init()` - Initialize ATA controller
- `ata_read_sectors(lba, count, buffer)` - Read sectors from disk by LBA address
- `ata_write_sectors(lba, count, buffer)` - Placeholder for future write support

**Ports Used (Primary Controller):**
- 0x1F0-0x1F7: Data, error, sector count, LBA registers, drive/command

### `fs/fat16.h` and `fs/fat16.c`
FAT16 file system implementation with file and directory operations.

**Structure Types:**
- `fat16_boot_sector_t` - Boot sector structure (BIOS Parameter Block)
- `fat16_dir_entry_t` - Directory entry (file/folder metadata)
- `fat16_fs_t` - File system state
- `fat16_file_t` - Open file handle

**Key Functions:**
- `fat16_init(fs)` - Initialize FAT16 from disk, parse boot sector
- `fat16_find_file(fs, filename, entry)` - Locate file in root directory
- `fat16_open_file(fs, filename, file)` - Open file for reading
- `fat16_read_file(fs, file, buffer, size)` - Read file data
- `fat16_list_dir(fs, entries, max_entries)` - List root directory files

**File Name Format:** 8.3 format (e.g., "README.TXT", "KERNEL.BIN")

## Usage Example

```c
#include "ata.h"
#include "fat16.h"

ata_init();
fat16_fs_t fs;
if (fat16_init(&fs) == 0) {
   
    
    fat16_file_t file;
    if (fat16_open_file(&fs, "TEST.TXT", &file) == 0) { 
        uint8_t buffer[512];
        int bytes_read = fat16_read_file(&fs, &file, buffer, 512);
    }
    
    fat16_dir_entry_t entries[64];
    int count = fat16_list_dir(&fs, entries, 64);
}
```

## Limitations

- **Read-only**: Write operations not yet implemented
- **Root directory only**: Cannot access files in subdirectories
- **Non-LFN**: No long filename support (8.3 names only)
- **PIO mode**: Uses slower programmed I/O (DMA not implemented)
- **28-bit LBA**: Limited to 2GB disks (48-bit LBA not supported)

## Building

The Makefile has been updated to include:
- `drivers/ata.o` - ATA driver
- `fs/fat16.o` - FAT16 file system

Ensure the disk image has a valid FAT16 boot sector and FAT table for file enumeration to work correctly.

## Testing

To test with QEMU:
```bash
mkdosfs -F 16 -n PENGUINOS disk.img 1024

mcopy -i disk.img file.txt ::

qemu-system-i386 -kernel build/kernel.bin -hda disk.img
```

## Future Enhancements

- [ ] File writing support
- [ ] Subdirectory navigation
- [ ] Long filename (LFN) support
- [ ] DMA-based disk access
- [ ] FAT32 support
- [ ] Error correction and recovery
