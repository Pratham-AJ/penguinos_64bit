#include <stdint.h>
#include <stddef.h>
#include "../include/fat16.h"
#include "ata.h"
#include "string.h"

/* FAT32 specific macros */
#define FAT32_EOC_VALUE     0x0FFFFFF8
#define FAT32_MASK          0x0FFFFFFF

static uint8_t sector_buffer[512];
static uint32_t fat16_partition_offset = 0;

static int fat16_read_sector(uint32_t lba, void *buffer)
{
    return ata_read_sectors(lba + fat16_partition_offset, 1, buffer);
}

static int fat16_write_sector(uint32_t lba, void *buffer)
{
    return ata_write_sectors(lba + fat16_partition_offset, 1, buffer);
}

static char fat16_to_upper(char c)
{
    if (c >= 'a' && c <= 'z') {
        return (char)(c - ('a' - 'A'));
    }
    return c;
}

static int fat16_build_short_name(const char *filename, uint8_t out_name[8], uint8_t out_ext[3])
{
    if (!filename || filename[0] == '\0') return -1;

    memset(out_name, ' ', 8);
    memset(out_ext, ' ', 3);

    int part = 0;
    int pos = 0;

    for (int i = 0; filename[i]; i++) {
        char c = filename[i];

        if (c == '.') {
            if (part == 1) return -1;
            part = 1;
            pos = 0;
            continue;
        }

        if ((uint8_t)c <= 0x20) return -1;
        c = fat16_to_upper(c);

        if (part == 0) {
            if (pos >= 8) return -1;
            out_name[pos++] = (uint8_t)c;
        } else {
            if (pos >= 3) return -1;
            out_ext[pos++] = (uint8_t)c;
        }
    }

    if (out_name[0] == ' ') return -1;
    return 0;
}

static int fat16_name_matches(const fat16_dir_entry_t *entry,
                              const uint8_t name[8], const uint8_t ext[3])
{
    return (memcmp(entry->filename, name, 8) == 0 &&
            memcmp(entry->extension, ext, 3) == 0);
}

static int fat16_find_root_entry(fat16_fs_t *fs,
                                 const uint8_t name[8], const uint8_t ext[3],
                                 fat16_dir_entry_t *entry,
                                 uint32_t *entry_lba,
                                 uint32_t *entry_index)
{
    uint32_t root_dir_sectors = (fs->root_entries * 32 + fs->bytes_per_sector - 1) / fs->bytes_per_sector;

    for (uint32_t i = 0; i < root_dir_sectors; i++) {
        uint32_t lba = fs->root_dir_start_lba + i;

        if (fat16_read_sector(lba, sector_buffer) <= 0) {
            return -1;
        }

        fat16_dir_entry_t *entries = (fat16_dir_entry_t *)sector_buffer;
        uint32_t entries_per_sector = fs->bytes_per_sector / sizeof(fat16_dir_entry_t);

        for (uint32_t j = 0; j < entries_per_sector; j++) {
            uint8_t first = entries[j].filename[0];

            if (first == 0x00) {
                return -1;
            }

            if (first == 0xE5) {
                continue;
            }

            if (entries[j].attributes & (FAT16_ATTR_VOLUME_ID | FAT16_ATTR_DEVICE)) {
                continue;
            }

            if (fat16_name_matches(&entries[j], name, ext)) {
                if (entry) memcpy(entry, &entries[j], sizeof(fat16_dir_entry_t));
                if (entry_lba) *entry_lba = lba;
                if (entry_index) *entry_index = j;
                return 0;
            }
        }
    }

    return -1;
}

static int fat16_find_free_root_entry(fat16_fs_t *fs, uint32_t *entry_lba, uint32_t *entry_index)
{
    uint32_t root_dir_sectors = (fs->root_entries * 32 + fs->bytes_per_sector - 1) / fs->bytes_per_sector;

    for (uint32_t i = 0; i < root_dir_sectors; i++) {
        uint32_t lba = fs->root_dir_start_lba + i;

        if (fat16_read_sector(lba, sector_buffer) <= 0) {
            return -1;
        }

        fat16_dir_entry_t *entries = (fat16_dir_entry_t *)sector_buffer;
        uint32_t entries_per_sector = fs->bytes_per_sector / sizeof(fat16_dir_entry_t);

        for (uint32_t j = 0; j < entries_per_sector; j++) {
            uint8_t first = entries[j].filename[0];

            if (first == 0x00 || first == 0xE5) {
                *entry_lba = lba;
                *entry_index = j;
                return 0;
            }
        }
    }

    return -1;
}


static uint32_t fat16_read_fat_entry(fat16_fs_t *fs, uint32_t cluster)
{
    /* For FAT32, each entry is 4 bytes instead of 2 */
    uint32_t fat_offset = cluster * 4;      
    uint32_t sector_num = fat_offset / fs->bytes_per_sector;
    uint32_t offset_in_sector = fat_offset % fs->bytes_per_sector;

    uint32_t fat_lba = fs->fat_start_lba + sector_num;

    if (fat16_read_sector(fat_lba, sector_buffer) <= 0) {
        return 0;
    }

    uint32_t *fat_entries = (uint32_t *)sector_buffer;
    return fat_entries[offset_in_sector / 4] & FAT32_MASK;
}

static int fat16_write_fat_entry(fat16_fs_t *fs, uint32_t cluster, uint32_t value)
{
    /* For FAT32, each entry is 4 bytes instead of 2 */
    uint32_t fat_offset = cluster * 4;
    uint32_t sector_num = fat_offset / fs->bytes_per_sector;
    uint32_t offset_in_sector = fat_offset % fs->bytes_per_sector;

    for (uint32_t fat_idx = 0; fat_idx < fs->num_fats; fat_idx++) {
        uint32_t fat_lba = fs->fat_start_lba + fat_idx * fs->sectors_per_fat + sector_num;

        if (fat16_read_sector(fat_lba, sector_buffer) <= 0) {
            return -1;
        }

        uint32_t *fat_entries = (uint32_t *)sector_buffer;
        fat_entries[offset_in_sector / 4] = (fat_entries[offset_in_sector / 4] & 0xF0000000) | (value & FAT32_MASK);

        if (fat16_write_sector(fat_lba, sector_buffer) <= 0) {
            return -1;
        }
    }

    return 0;
}

static uint32_t fat16_cluster_to_lba(fat16_fs_t *fs, uint16_t cluster)
{
    return fs->data_start_lba + (uint32_t)(cluster - 2) * fs->sectors_per_cluster;
}

static void fat16_free_cluster_chain(fat16_fs_t *fs, uint32_t first_cluster)
{
    uint32_t cluster = first_cluster;
    uint32_t guard = fs->total_clusters + 2;

    while (cluster >= 2 && cluster < FAT32_EOC_VALUE && guard--) {
        uint32_t next = fat16_read_fat_entry(fs, cluster);
        fat16_write_fat_entry(fs, cluster, FAT32_FREE);

        if (next < 2 || next >= FAT32_EOC_VALUE || next == FAT32_BAD || next == FAT32_RESERVED) {
            break;
        }
        cluster = next;
    }
}

static uint32_t fat16_count_free_clusters(fat16_fs_t *fs)
{
    uint32_t free_count = 0;
    uint32_t max_cluster = fs->total_clusters + 2;

    for (uint32_t cluster = 2; cluster < max_cluster; cluster++) {
        if (fat16_read_fat_entry(fs, cluster) == FAT16_FREE) {
            free_count++;
        }
    }

    return free_count;
}

static int fat16_allocate_cluster_chain(fat16_fs_t *fs, uint32_t count, uint32_t *first_cluster_out)
{
    *first_cluster_out = 0;
    if (count == 0) return 0;

    if (fat16_count_free_clusters(fs) < count) {
        return -1;
    }

    uint32_t first = 0;
    uint32_t prev = 0;
    uint32_t allocated = 0;
    uint32_t max_cluster = fs->total_clusters + 2;

    for (uint32_t cluster = 2; cluster < max_cluster && allocated < count; cluster++) {
        if (fat16_read_fat_entry(fs, cluster) != FAT32_FREE) {
            continue;
        }

        if (fat16_write_fat_entry(fs, cluster, FAT32_EOC_VALUE) != 0) {
            if (first >= 2) fat16_free_cluster_chain(fs, first);
            return -1;
        }

        if (first == 0) {
            first = cluster;
        }

        if (prev >= 2) {
            if (fat16_write_fat_entry(fs, prev, cluster) != 0) {
                fat16_free_cluster_chain(fs, first);
                return -1;
            }
        }

        prev = cluster;
        allocated++;
    }

    if (allocated != count) {
        if (first >= 2) fat16_free_cluster_chain(fs, first);
        return -1;
    }

    *first_cluster_out = first;
    return 0;
}

static int fat16_write_cluster_chain(fat16_fs_t *fs,
                                     uint32_t first_cluster,
                                     const uint8_t *data,
                                     uint32_t size)
{
    if (size == 0) return 0;
    if (!data || first_cluster < 2) return -1;

    uint32_t cluster = first_cluster;
    uint32_t remaining = size;
    uint32_t data_offset = 0;
    uint32_t guard = fs->total_clusters + 2;

    while (remaining > 0 && cluster >= 2 && cluster < FAT32_EOC_VALUE && guard--) {
        uint32_t lba = fat16_cluster_to_lba(fs, cluster);

        for (uint32_t sec = 0; sec < fs->sectors_per_cluster; sec++) {
            uint32_t chunk = remaining;
            if (chunk > fs->bytes_per_sector) chunk = fs->bytes_per_sector;

            memset(sector_buffer, 0, fs->bytes_per_sector);
            if (chunk > 0) {
                memcpy(sector_buffer, data + data_offset, chunk);
                data_offset += chunk;
                remaining -= chunk;
            }

            if (fat16_write_sector(lba + sec, sector_buffer) <= 0) {
                return -1;
            }
        }

        if (remaining == 0) break;

        cluster = fat16_read_fat_entry(fs, cluster);
    }

    return (remaining == 0) ? 0 : -1;
}

static int fat16_write_root_entry(fat16_fs_t *fs,
                                  uint32_t entry_lba,
                                  uint32_t entry_index,
                                  const fat16_dir_entry_t *entry)
{
    (void)fs;
    if (fat16_read_sector(entry_lba, sector_buffer) <= 0) {
        return -1;
    }

    fat16_dir_entry_t *entries = (fat16_dir_entry_t *)sector_buffer;
    entries[entry_index] = *entry;

    if (fat16_write_sector(entry_lba, sector_buffer) <= 0) {
        return -1;
    }

    return 0;
}

static int fat16_upsert_file_internal(fat16_fs_t *fs,
                                      const char *filename,
                                      const void *data,
                                      uint32_t size,
                                      int fail_if_exists)
{
    uint8_t short_name[8], short_ext[3];
    if (fat16_build_short_name(filename, short_name, short_ext) != 0) {
        return -1;
    }
    if (size > 0 && !data) {
        return -1;
    }

    fat16_dir_entry_t existing;
    uint32_t entry_lba = 0;
    uint32_t entry_index = 0;

    int found = fat16_find_root_entry(fs,
                                      short_name,
                                      short_ext,
                                      &existing,
                                      &entry_lba,
                                      &entry_index);

    if (found == 0) {
        if (fail_if_exists) return -1;
        if (existing.attributes & FAT16_ATTR_DIRECTORY) return -1;
        if (existing.low_cluster >= 2) {
            fat16_free_cluster_chain(fs, existing.low_cluster);
        }
    } else {
        if (fat16_find_free_root_entry(fs, &entry_lba, &entry_index) != 0) {
            return -1;
        }
    }

    uint32_t cluster_size = fs->sectors_per_cluster * fs->bytes_per_sector;
    uint32_t required_clusters = 0;
    if (size > 0) {
        required_clusters = (size + cluster_size - 1) / cluster_size;
    }

    uint16_t first_cluster = 0;
    if (fat16_allocate_cluster_chain(fs, required_clusters, &first_cluster) != 0) {
        return -1;
    }

    if (required_clusters > 0) {
        if (fat16_write_cluster_chain(fs,
                                      first_cluster,
                                      (const uint8_t *)data,
                                      size) != 0) {
            fat16_free_cluster_chain(fs, first_cluster);
            return -1;
        }
    }

    fat16_dir_entry_t entry;
    memset(&entry, 0, sizeof(entry));
    memcpy(entry.filename, short_name, 8);
    memcpy(entry.extension, short_ext, 3);
    entry.attributes = FAT16_ATTR_ARCHIVE;
    entry.low_cluster = first_cluster;
    entry.file_size = size;

    if (fat16_write_root_entry(fs, entry_lba, entry_index, &entry) != 0) {
        if (first_cluster >= 2) {
            fat16_free_cluster_chain(fs, first_cluster);
        }
        return -1;
    }

    return 0;
}


int fat16_init(fat16_fs_t *fs)
{
    if (fat16_read_sector(0, sector_buffer) <= 0) {
        return -1;
    }

    /* Read boot sector as FAT32 */
    fat32_boot_sector_t *boot = (fat32_boot_sector_t *)sector_buffer;

    if (boot->boot_sector_signature != 0xAA55) {
        return -1;
    }

    fs->bytes_per_sector = boot->bytes_per_sector;
    fs->sectors_per_cluster = boot->sectors_per_cluster;
    fs->sectors_per_fat = boot->sectors_per_fat;
    fs->num_fats = boot->num_fats;
    fs->root_cluster = boot->root_cluster;
    fs->reserved_sectors = boot->reserved_sectors;
    fs->total_sectors = boot->total_sectors_large;

    if (fs->bytes_per_sector != sizeof(sector_buffer) || fs->sectors_per_cluster == 0) {
        return -1;
    }

    fs->fat_start_lba = fs->reserved_sectors;
    fs->data_start_lba = fs->fat_start_lba + (fs->num_fats * fs->sectors_per_fat);
    fs->total_clusters = (fs->total_sectors - (fs->data_start_lba - fs->fat_start_lba)) / fs->sectors_per_cluster;

    fs->partition_offset = 0;
    fat16_partition_offset = 0;
    fs->current_dir_cluster = fs->root_cluster;  /* FAT32: root is a cluster */

    return 0;
}

void fat16_set_partition_offset(fat16_fs_t *fs, uint32_t offset)
{
    fs->partition_offset = offset;
    fat16_partition_offset = offset;
}


int fat16_find_file(fat16_fs_t *fs, const char *filename, fat16_dir_entry_t *entry)
{
    uint8_t short_name[8], short_ext[3];
    if (fat16_build_short_name(filename, short_name, short_ext) != 0) {
        return -1;
    }

    return fat16_find_root_entry(fs, short_name, short_ext, entry, 0, 0);
}


int fat16_open_file(fat16_fs_t *fs, const char *filename, fat16_file_t *file)
{
    fat16_dir_entry_t entry;

    if (fat16_find_file(fs, filename, &entry) != 0) {
        return -1;
    }

    file->file_size = entry.file_size;
    file->current_cluster = entry.low_cluster;
    file->current_position = 0;
    file->bytes_per_sector = fs->bytes_per_sector;
    file->sectors_per_cluster = fs->sectors_per_cluster;

    return 0;
}


int fat16_read_file(fat16_fs_t *fs, fat16_file_t *file, void *buffer, uint32_t size)
{
    uint8_t *buf = (uint8_t *)buffer;
    uint32_t bytes_read = 0;
    uint32_t cluster_size = file->sectors_per_cluster * file->bytes_per_sector;

    while (size > 0 && file->current_position < file->file_size) {
        /* Check if cluster is valid (FAT32 uses 0x0FFFFFF8 as EOC) */
        if (file->current_cluster < 2 || file->current_cluster >= FAT32_EOC_VALUE) {
            break;
        }

        uint32_t cluster_offset = file->current_cluster - 2;
        uint32_t lba = fs->data_start_lba + (cluster_offset * file->sectors_per_cluster);

        uint32_t bytes_to_read = size < cluster_size ? size : cluster_size;
        uint32_t bytes_left_in_file = file->file_size - file->current_position;
        if (bytes_to_read > bytes_left_in_file) {
            bytes_to_read = bytes_left_in_file;
        }

        uint32_t cluster_bytes_read = 0;

        for (uint32_t i = 0; i < file->sectors_per_cluster; i++) {
            if (cluster_bytes_read >= bytes_to_read) {
                break;
            }

            if (fat16_read_sector(lba + i, sector_buffer) <= 0) {
                return bytes_read;
            }

            uint32_t left_in_cluster = bytes_to_read - cluster_bytes_read;
            uint32_t bytes_from_sector = left_in_cluster < file->bytes_per_sector ?
                                        left_in_cluster : file->bytes_per_sector;

            memcpy(&buf[bytes_read], sector_buffer, bytes_from_sector);
            bytes_read += bytes_from_sector;
            cluster_bytes_read += bytes_from_sector;
            file->current_position += bytes_from_sector;
        }

        if (cluster_bytes_read == 0) {
            break;
        }

        file->current_cluster = fat16_read_fat_entry(fs, file->current_cluster);
        size -= cluster_bytes_read;
    }

    return bytes_read;
}

/*
 * List files in root directory
 */
int fat16_list_dir(fat16_fs_t *fs, fat16_dir_entry_t *entries, uint32_t max_entries)
{
    uint32_t entry_count = 0;
    uint32_t root_dir_sectors = (fs->root_entries * 32 + fs->bytes_per_sector - 1) / fs->bytes_per_sector;

    for (uint32_t i = 0; i < root_dir_sectors && entry_count < max_entries; i++) {
        uint32_t lba = fs->root_dir_start_lba + i;

        if (fat16_read_sector(lba, sector_buffer) <= 0) {
            continue;
        }

        fat16_dir_entry_t *dir_entries = (fat16_dir_entry_t *)sector_buffer;
        uint32_t entries_per_sector = fs->bytes_per_sector / sizeof(fat16_dir_entry_t);

        for (uint32_t j = 0; j < entries_per_sector && entry_count < max_entries; j++) {
            uint8_t first_byte = dir_entries[j].filename[0];

            /* End of directory */
            if (first_byte == 0x00) {
                return entry_count;
            }

            /* Skip deleted entries and volume ID */
            if (first_byte == 0xE5 || (dir_entries[j].attributes & FAT16_ATTR_VOLUME_ID)) {
                continue;
            }

            memcpy(&entries[entry_count], &dir_entries[j], sizeof(fat16_dir_entry_t));
            entry_count++;
        }
    }

    return entry_count;
}

int fat16_create_file(fat16_fs_t *fs, const char *filename, const void *data, uint32_t size)
{
    return fat16_upsert_file_internal(fs, filename, data, size, 1);
}

int fat16_write_file(fat16_fs_t *fs, const char *filename, const void *data, uint32_t size)
{
    return fat16_upsert_file_internal(fs, filename, data, size, 0);
}

/* ── Directory Support ────────────────────────────────────────── */

int fat16_list_dir_at_cluster(fat16_fs_t *fs, uint32_t cluster, fat16_dir_entry_t *entries, uint32_t max_entries)
{
    uint32_t entry_count = 0;
    uint32_t dir_start_lba;

    /* Determine starting sector for directory */
    if (cluster == 0) {
        /* Root directory */
        dir_start_lba = fs->root_dir_start_lba;
    } else {
        /* Data cluster */
        dir_start_lba = fs->data_start_lba + (cluster - 2) * fs->sectors_per_cluster;
    }

    uint32_t dir_sectors;
    if (cluster == 0) {
        /* Root directory has fixed size */
        dir_sectors = (fs->root_entries * 32 + fs->bytes_per_sector - 1) / fs->bytes_per_sector;
    } else {
        /* Subdirectory uses cluster size */
        dir_sectors = fs->sectors_per_cluster;
    }

    for (uint32_t i = 0; i < dir_sectors && entry_count < max_entries; i++) {
        uint32_t lba = dir_start_lba + i;

        if (fat16_read_sector(lba, sector_buffer) <= 0) {
            break;
        }

        fat16_dir_entry_t *dir_entries = (fat16_dir_entry_t *)sector_buffer;
        uint32_t entries_per_sector = fs->bytes_per_sector / sizeof(fat16_dir_entry_t);

        for (uint32_t j = 0; j < entries_per_sector && entry_count < max_entries; j++) {
            uint8_t first = dir_entries[j].filename[0];

            if (first == 0x00) {
                return entry_count;  /* End of directory */
            }

            if (first == 0xE5 || (dir_entries[j].attributes & (FAT16_ATTR_VOLUME_ID | FAT16_ATTR_DEVICE))) {
                continue;  /* Skip deleted/volume entries */
            }

            memcpy(&entries[entry_count], &dir_entries[j], sizeof(fat16_dir_entry_t));
            entry_count++;
        }
    }

    return entry_count;
}

int fat16_change_dir_by_entry(fat16_fs_t *fs, const fat16_dir_entry_t *entry)
{
    if (!entry || !(entry->attributes & FAT16_ATTR_DIRECTORY)) {
        return -1;
    }

    fs->current_dir_cluster = entry->low_cluster;
    return 0;
}

int fat16_change_dir(fat16_fs_t *fs, const char *dirname)
{
    if (!dirname || dirname[0] == '\0') {
        return -1;
    }

    /* Handle special case: ".." to go back to root */
    if (dirname[0] == '.' && dirname[1] == '.' && dirname[2] == '\0') {
        fs->current_dir_cluster = 0;
        return 0;
    }

    fat16_dir_entry_t entries[64];
    int count = fat16_list_dir_at_cluster(fs, fs->current_dir_cluster, entries, 64);

    /* Find directory entry matching dirname */
    uint8_t short_name[8], short_ext[3];
    if (fat16_build_short_name(dirname, short_name, short_ext) != 0) {
        return -1;
    }

    for (int i = 0; i < count; i++) {
        if (fat16_name_matches(&entries[i], short_name, short_ext)) {
            if (entries[i].attributes & FAT16_ATTR_DIRECTORY) {
                fs->current_dir_cluster = entries[i].low_cluster;
                return 0;
            }
        }
    }

    return -1;  /* Directory not found */
}

int fat16_find_file_path(fat16_fs_t *fs, const char *path, fat16_dir_entry_t *entry)
{
    #include "path.h"

    char components[10][13];
    int comp_count = path_parse(path, components, 10);

    if (comp_count < 0) {
        return -1;
    }

    /* Save current directory to restore later */
    uint32_t orig_cluster = fs->current_dir_cluster;

    /* If path starts with /, begin at root */
    if (path[0] == '/') {
        fs->current_dir_cluster = 0;
    }

    /* Navigate through directories */
    for (int i = 0; i < comp_count - 1; i++) {
        if (fat16_change_dir(fs, components[i]) != 0) {
            fs->current_dir_cluster = orig_cluster;
            return -1;
        }
    }

    /* Find final file/directory component */
    int result = -1;
    if (comp_count > 0) {
        fat16_dir_entry_t entries[64];
        int count = fat16_list_dir_at_cluster(fs, fs->current_dir_cluster, entries, 64);

        uint8_t short_name[8], short_ext[3];
        if (fat16_build_short_name(components[comp_count - 1], short_name, short_ext) == 0) {
            for (int i = 0; i < count; i++) {
                if (fat16_name_matches(&entries[i], short_name, short_ext)) {
                    if (entry) memcpy(entry, &entries[i], sizeof(fat16_dir_entry_t));
                    result = 0;
                    break;
                }
            }
        }
    } else {
        /* Empty path - return root directory entry (fake entry) */
        if (entry) {
            memset(entry, 0, sizeof(fat16_dir_entry_t));
            entry->attributes = FAT16_ATTR_DIRECTORY;
            entry->low_cluster = 0;
        }
        result = 0;
    }

    fs->current_dir_cluster = orig_cluster;
    return result;
}

int fat16_open_file_path(fat16_fs_t *fs, const char *path, fat16_file_t *file)
{
    fat16_dir_entry_t entry;
    if (fat16_find_file_path(fs, path, &entry) != 0) {
        return -1;
    }

    if (entry.attributes & FAT16_ATTR_DIRECTORY) {
        return -1;  /* Cannot open directory as file */
    }

    file->file_size = entry.file_size;
    file->current_cluster = entry.low_cluster;
    file->current_position = 0;
    file->bytes_per_sector = fs->bytes_per_sector;
    file->sectors_per_cluster = fs->sectors_per_cluster;

    return 0;
}

int fat16_delete_file(fat16_fs_t *fs, const char *filename)
{
    uint8_t short_name[8], short_ext[3];
    if (fat16_build_short_name(filename, short_name, short_ext) != 0) {
        return -1;
    }

    fat16_dir_entry_t entry;
    uint32_t entry_lba = 0;
    uint32_t entry_index = 0;

    if (fat16_find_root_entry(fs,
                              short_name,
                              short_ext,
                              &entry,
                              &entry_lba,
                              &entry_index) != 0) {
        return -1;
    }

    if (entry.attributes & FAT16_ATTR_DIRECTORY) {
        return -1;
    }

    if (entry.low_cluster >= 2) {
        fat16_free_cluster_chain(fs, entry.low_cluster);
    }

    if (fat16_read_sector(entry_lba, sector_buffer) <= 0) {
        return -1;
    }

    fat16_dir_entry_t *entries = (fat16_dir_entry_t *)sector_buffer;
    entries[entry_index].filename[0] = 0xE5;
    entries[entry_index].low_cluster = 0;
    entries[entry_index].file_size = 0;

    if (fat16_write_sector(entry_lba, sector_buffer) <= 0) {
        return -1;
    }

    return 0;
}
