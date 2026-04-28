#ifndef PARTITION_H
#define PARTITION_H

#include <stdint.h>
#include "mbr.h"

typedef struct {
    int active_partition;        /* Currently selected partition index (-1 = none) */
    uint32_t partition_offset;   /* LBA offset of active partition */
    uint32_t partition_size;     /* Size of active partition in sectors */
    mbr_t mbr;                   /* Master boot record data */
} partition_manager_t;

extern partition_manager_t g_partition_mgr;

/*
 * Initialize partition manager, read MBR
 * Returns 0 on success, -1 on failure
 */
int partition_init(void);

/*
 * Select a partition by index (0-3)
 * Returns 0 on success, -1 on failure
 */
int partition_select(int index);

/*
 * Auto-select first FAT16 partition found in MBR
 * Returns partition index on success, -1 if not found
 */
int partition_auto_select(void);

/*
 * Get active partition offset (for FAT16 cluster calculations)
 */
uint32_t partition_get_offset(void);

/*
 * Get partition count (from MBR)
 */
int partition_get_count(void);

/*
 * Get partition info by index
 */
mbr_partition_entry_t *partition_get_entry(int index);

#endif
