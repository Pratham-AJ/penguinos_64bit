#include <stdint.h>
#include "mbr.h"
#include "ata.h"

static uint8_t mbr_buffer[512];

int mbr_read(mbr_t *mbr)
{
    /* Read sector 0 (MBR) from disk */
    int result = ata_read_sectors(0, 1, mbr_buffer);
    if (result != 1) {
        return -1;
    }

    /* Copy buffer to mbr struct */
    mbr_t *src = (mbr_t *)mbr_buffer;
    mbr->bootloader[0] = src->bootloader[0];  /* Copy bootloader code */
    for (int i = 0; i < 446; i++) {
        mbr->bootloader[i] = mbr_buffer[i];
    }

    /* Copy partition table */
    for (int i = 0; i < MBR_PARTITION_COUNT; i++) {
        uint32_t offset = MBR_PARTITIONS_OFFSET + (i * 16);
        uint8_t *entry_ptr = &mbr_buffer[offset];

        mbr->partition_table.partitions[i].boot_indicator = entry_ptr[0];
        mbr->partition_table.partitions[i].chs_start[0] = entry_ptr[1];
        mbr->partition_table.partitions[i].chs_start[1] = entry_ptr[2];
        mbr->partition_table.partitions[i].chs_start[2] = entry_ptr[3];
        mbr->partition_table.partitions[i].partition_type = entry_ptr[4];
        mbr->partition_table.partitions[i].chs_end[0] = entry_ptr[5];
        mbr->partition_table.partitions[i].chs_end[1] = entry_ptr[6];
        mbr->partition_table.partitions[i].chs_end[2] = entry_ptr[7];

        /* LBA fields are little-endian */
        mbr->partition_table.partitions[i].lba_start =
            entry_ptr[8] |
            (entry_ptr[9] << 8) |
            (entry_ptr[10] << 16) |
            (entry_ptr[11] << 24);

        mbr->partition_table.partitions[i].sector_count =
            entry_ptr[12] |
            (entry_ptr[13] << 8) |
            (entry_ptr[14] << 16) |
            (entry_ptr[15] << 24);
    }

    /* Copy signature */
    mbr->signature = mbr_buffer[MBR_SIGNATURE_OFFSET] |
                    (mbr_buffer[MBR_SIGNATURE_OFFSET + 1] << 8);

    return 0;
}

int mbr_validate(const mbr_t *mbr)
{
    if (mbr->signature != MBR_SIGNATURE) {
        return -1;
    }
    return 0;
}

int mbr_find_fat16_partition(const mbr_t *mbr)
{
    for (int i = 0; i < MBR_PARTITION_COUNT; i++) {
        uint8_t type = mbr->partition_table.partitions[i].partition_type;
        /* FAT16 types: 0x06 (small), 0x0E (large, LBA) */
        if (type == 0x06 || type == 0x0E) {
            return i;
        }
    }
    return -1;
}

mbr_partition_entry_t *mbr_get_partition(mbr_t *mbr, int index)
{
    if (index < 0 || index >= MBR_PARTITION_COUNT) {
        return 0;
    }
    return &mbr->partition_table.partitions[index];
}
