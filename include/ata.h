#ifndef ATA_H
#define ATA_H

#include <stdint.h>

#define ATA_PRIMARY_DATA        0x1F0
#define ATA_PRIMARY_ERROR       0x1F1
#define ATA_PRIMARY_NSECTOR     0x1F2
#define ATA_PRIMARY_LBAL        0x1F3
#define ATA_PRIMARY_LBAM        0x1F4
#define ATA_PRIMARY_LBAH        0x1F5
#define ATA_PRIMARY_DRIVE       0x1F6
#define ATA_PRIMARY_STATUS      0x1F7
#define ATA_PRIMARY_CMD         0x1F7

#define ATA_CMD_READ_SECTORS    0x20
#define ATA_CMD_WRITE_SECTORS   0x30
#define ATA_CMD_CACHE_FLUSH     0xE7
#define ATA_CMD_IDENTIFY        0xEC

#define ATA_STATUS_BSY          0x80    
#define ATA_STATUS_RDY          0x40    
#define ATA_STATUS_DF           0x20    
#define ATA_STATUS_DSC          0x10    
#define ATA_STATUS_DRQ          0x08    
#define ATA_STATUS_ERR          0x01    

void ata_init(void);
int  ata_read_sectors(uint32_t lba, uint16_t count, void *buffer);
int  ata_write_sectors(uint32_t lba, uint16_t count, void *buffer);

#endif
