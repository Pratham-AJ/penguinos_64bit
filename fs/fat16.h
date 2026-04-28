#ifndef PENGUINOS_FS_FAT32_H
#define PENGUINOS_FS_FAT32_H

#include <stdint.h>

#pragma pack(push, 1)

/* FAT32 Boot Sector Structure */
typedef struct fat32_boot_sector {
    uint8_t  jmp[3];                    /* Jump instruction */
    uint8_t  oem_name[8];               /* OEM name */
    uint16_t bytes_per_sector;          /* Usually 512 */
    uint8_t  sectors_per_cluster;       /* Cluster size in sectors */
    uint16_t reserved_sectors;          /* Sectors before first FAT */
    uint8_t  num_fats;                  /* Number of FATs (usually 2) */
    uint16_t num_root_entries;          /* Root directory entries (0 for FAT32) */
    uint16_t total_sectors_small;       /* Total sectors (0 for FAT32) */
    uint8_t  media_type;                /* Media descriptor */
    uint16_t sectors_per_fat_small;     /* FAT size in sectors (0 for FAT32) */
    uint16_t sectors_per_track;         /* Sectors per track */
    uint16_t num_heads;                 /* Heads */
    uint32_t hidden_sectors;            /* Hidden sectors */
    uint32_t total_sectors_large;       /* Total sectors (FAT32) */
    
    /* FAT32 Extended Fields */
    uint32_t sectors_per_fat;           /* FAT size in sectors (FAT32) */
    uint16_t flags;                     /* Flags */
    uint16_t version;                   /* Version */
    uint32_t root_cluster;              /* Root directory cluster (usually 2) */
    uint16_t fsinfo_sector;             /* FSInfo sector number */
    uint16_t boot_backup_sector;        /* Backup boot sector number */
    uint8_t  reserved[12];              /* Reserved for future use */
    
    uint8_t  drive_number;              /* Drive number */
    uint8_t  reserved_nt;               /* Reserved in NT */
    uint8_t  boot_signature;            /* Extended boot signature (0x29) */
    uint32_t volume_id;                 /* Volume serial number */
    uint8_t  volume_label[11];          /* Volume label */
    uint8_t  fs_type[8];                /* File system type */
    uint8_t  boot_code[420];            /* Boot code */
    uint16_t boot_sector_signature;     /* Signature (0xAA55) */
} fat32_boot_sector_t;

/* FAT32 FSInfo Structure */
typedef struct fat32_fsinfo {
    uint32_t signature1;                /* 0x41615252 */
    uint8_t  reserved1[480];
    uint32_t signature2;                /* 0x61417272 */
    uint32_t last_free_cluster;         /* Last known free cluster */
    uint32_t next_free_cluster;         /* Next free cluster hint */
    uint8_t  reserved2[12];
    uint32_t signature3;                /* 0xAA550000 */
} fat32_fsinfo_t;

/* FAT32 Directory Entry - Same as FAT16 but different cluster numbering */
typedef struct fat32_dir_entry {
    uint8_t  filename[8];               /* Filename */
    uint8_t  extension[3];              /* Extension */
    uint8_t  attributes;                /* File attributes */
    uint8_t  case_mask;                 /* Case mask (for compatibility) */
    uint8_t  creation_time_ms;          /* Creation time (milliseconds) */
    uint16_t creation_time;             /* Creation time */
    uint16_t creation_date;             /* Creation date */
    uint16_t last_access_date;          /* Last access date */
    uint16_t high_cluster;              /* High word of cluster (FAT32) */
    uint16_t write_time;                /* Write time */
    uint16_t write_date;                /* Write date */
    uint16_t low_cluster;               /* Low word of cluster */
    uint32_t file_size;                 /* File size */
} fat32_dir_entry_t;

/* FAT32 File System Info */
typedef struct fat32_fs {
    uint32_t bytes_per_sector;
    uint32_t sectors_per_cluster;
    uint32_t reserved_sectors;
    uint32_t num_fats;
    uint32_t sectors_per_fat;
    uint32_t root_cluster;
    uint32_t total_sectors;
    uint32_t data_sectors;
    uint32_t partition_offset;
    uint32_t fs_offset;
} fat32_fs_t;

#pragma pack(pop)

/* For backward compatibility, FAT32 is referred to as FAT16 in APIs */
typedef fat32_fs_t fat16_fs_t;
typedef fat32_dir_entry_t fat16_dir_entry_t;
typedef struct fat32_dir_entry fat16_dir_entry;  /* struct alias */

#define FAT32_EOC               0x0FFFFFF8
#define FAT32_BAD               0x0FFFFFF7
#define FAT32_RESERVED          0x0FFFFFF6
#define FAT32_FREE              0x00000000

#define FAT32_ATTR_READ_ONLY    0x01
#define FAT32_ATTR_HIDDEN       0x02
#define FAT32_ATTR_SYSTEM       0x04
#define FAT32_ATTR_VOLUME_ID    0x08
#define FAT32_ATTR_DIRECTORY    0x10
#define FAT32_ATTR_ARCHIVE      0x20
#define FAT32_ATTR_DEVICE       0x40
#define FAT32_ATTR_LFN          0x0F


/* FAT16 compatibility - these are actually FAT32 values */
#define FAT16_ATTR_READ_ONLY   0x01
#define FAT16_ATTR_HIDDEN      0x02
#define FAT16_ATTR_SYSTEM      0x04
#define FAT16_ATTR_VOLUME_ID   0x08
#define FAT16_ATTR_DIRECTORY   0x10
#define FAT16_ATTR_ARCHIVE     0x20
#define FAT16_ATTR_DEVICE      0x40

#define FAT16_EOC              FAT32_EOC               /* 0x0FFFFFF8 */
#define FAT16_BAD              FAT32_BAD               /* 0x0FFFFFF7 */
#define FAT16_RESERVED         FAT32_RESERVED          /* 0x0FFFFFF6 */
#define FAT16_FREE             FAT32_FREE              /* 0x00000000 */


typedef struct {
    uint32_t fat_start_lba;
    uint32_t data_start_lba;
    uint32_t bytes_per_sector;
    uint32_t sectors_per_cluster;
    uint32_t sectors_per_fat;
    uint32_t num_fats;
    uint32_t root_cluster;
    uint32_t reserved_sectors;
    uint32_t total_sectors;
    uint32_t total_clusters;
    uint32_t partition_offset;
    uint32_t current_dir_cluster;
    uint32_t fs_offset;
} fat16_fs_t;


typedef struct {
    uint32_t file_size;
    uint32_t current_cluster;
    uint32_t current_position;
    uint16_t bytes_per_sector;
    uint8_t  sectors_per_cluster;
} fat16_file_t;

int  fat16_init(fat16_fs_t *fs);
void fat16_set_partition_offset(fat16_fs_t *fs, uint32_t offset);
int  fat16_find_file(fat16_fs_t *fs, const char *filename, fat16_dir_entry_t *entry);
int  fat16_find_file_path(fat16_fs_t *fs, const char *path, fat16_dir_entry_t *entry);
int  fat16_open_file(fat16_fs_t *fs, const char *filename, fat16_file_t *file);
int  fat16_open_file_path(fat16_fs_t *fs, const char *path, fat16_file_t *file);
int  fat16_read_file(fat16_fs_t *fs, fat16_file_t *file, void *buffer, uint32_t size);
int  fat16_list_dir(fat16_fs_t *fs, fat16_dir_entry_t *entries, uint32_t max_entries);
int  fat16_list_dir_at_cluster(fat16_fs_t *fs, uint32_t cluster, fat16_dir_entry_t *entries, uint32_t max_entries);
int  fat16_change_dir(fat16_fs_t *fs, const char *dirname);
int  fat16_change_dir_by_entry(fat16_fs_t *fs, const fat16_dir_entry_t *entry);
int  fat16_create_file(fat16_fs_t *fs, const char *filename, const void *data, uint32_t size);
int  fat16_write_file(fat16_fs_t *fs, const char *filename, const void *data, uint32_t size);
int  fat16_delete_file(fat16_fs_t *fs, const char *filename);

#endif
