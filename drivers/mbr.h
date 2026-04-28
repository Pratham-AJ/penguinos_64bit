#ifndef MBR_H
#define MBR_H

#include <stdint.h>

#define MBR_PARTITION_COUNT 4
#define MBR_BOOTLOADER_OFFSET 0
#define MBR_PARTITIONS_OFFSET 446
#define MBR_SIGNATURE_OFFSET 510
#define MBR_SIGNATURE 0xAA55

typedef struct {
    uint8_t  boot_indicator;    /* 0x80=bootable, 0x00=not bootable */
    uint8_t  chs_start[3];      /* CHS address of first sector */
    uint8_t  partition_type;    /* 0x06=FAT16, 0x0B=FAT32, etc */
    uint8_t  chs_end[3];        /* CHS address of last sector */
    uint32_t lba_start;         /* LBA of first sector (little-endian) */
    uint32_t sector_count;      /* Number of sectors (little-endian) */
} __attribute__((packed)) mbr_partition_entry_t;

typedef struct {
    mbr_partition_entry_t partitions[MBR_PARTITION_COUNT];
} mbr_partition_table_t;

typedef struct {
    uint8_t bootloader[446];
    mbr_partition_table_t partition_table;
    uint16_t signature;
} __attribute__((packed)) mbr_t;

/*
 * Read MBR from sector 0 of disk
 * Returns 0 on success, -1 on failure
 */
int mbr_read(mbr_t *mbr);

/*
 * Validate MBR signature
 * Returns 0 if valid, -1 if invalid
 */
int mbr_validate(const mbr_t *mbr);

/*
 * Find first FAT16 partition (type 0x06 or 0x0E)
 * Returns partition index (0-3) on success, -1 if not found
 */
int mbr_find_fat16_partition(const mbr_t *mbr);

/*
 * Get partition entry by index
 * Returns partition pointer on success, NULL if index out of range
 */
mbr_partition_entry_t *mbr_get_partition(mbr_t *mbr, int index);

#endif
