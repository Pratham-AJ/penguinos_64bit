#include <stdint.h>
#include "partition.h"
#include "mbr.h"

partition_manager_t g_partition_mgr;

int partition_init(void)
{
    g_partition_mgr.active_partition = -1;
    g_partition_mgr.partition_offset = 0;
    g_partition_mgr.partition_size = 0;

    /* Read MBR from disk */
    if (mbr_read(&g_partition_mgr.mbr) != 0) {
        return -1;
    }

    /* Validate MBR signature */
    if (mbr_validate(&g_partition_mgr.mbr) != 0) {
        return -1;
    }

    return 0;
}

int partition_select(int index)
{
    mbr_partition_entry_t *entry = mbr_get_partition(&g_partition_mgr.mbr, index);
    if (!entry || entry->partition_type == 0) {
        return -1;
    }

    g_partition_mgr.active_partition = index;
    g_partition_mgr.partition_offset = entry->lba_start;
    g_partition_mgr.partition_size = entry->sector_count;

    return index;
}

int partition_auto_select(void)
{
    int idx = mbr_find_fat16_partition(&g_partition_mgr.mbr);
    if (idx < 0) {
        return -1;
    }
    return partition_select(idx);
}

uint32_t partition_get_offset(void)
{
    return g_partition_mgr.partition_offset;
}

int partition_get_count(void)
{
    int count = 0;
    for (int i = 0; i < MBR_PARTITION_COUNT; i++) {
        if (g_partition_mgr.mbr.partition_table.partitions[i].partition_type != 0) {
            count++;
        }
    }
    return count;
}

mbr_partition_entry_t *partition_get_entry(int index)
{
    return mbr_get_partition(&g_partition_mgr.mbr, index);
}
