#include <stdint.h>
#include "ata.h"
#include "port.h"

static int ata_drive_present = 0;

/* Returns 0 on ready, -1 on timeout or no drive */
static int ata_wait_ready(void)
{
    for (uint32_t i = 0; i < 1000000; i++) {
        uint8_t status = port_byte_in(ATA_PRIMARY_STATUS);
        if (status == 0xFF) return -1;   /* floating bus = no drive */
        if (!(status & ATA_STATUS_BSY)) return 0;
    }
    return -1;   /* timeout */
}

static int ata_wait_drq_or_error(void)
{
    uint8_t status;
    for (uint32_t i = 0; i < 1000000; i++) {
        status = port_byte_in(ATA_PRIMARY_STATUS);
        if (status & ATA_STATUS_ERR) return -1;
        if (status & ATA_STATUS_DRQ) return 0;
    }
    return -1;
}

void ata_init(void)
{
    ata_drive_present = (ata_wait_ready() == 0) ? 1 : 0;
}

int ata_read_sectors(uint32_t lba, uint16_t count, void *buffer)
{
    uint8_t status;

    if (!ata_drive_present) return -1;
    if (count == 0 || count > 256) return -1;

    if (ata_wait_ready() != 0) return -1;

    
    port_byte_out(ATA_PRIMARY_NSECTOR, count & 0xFF);

    
    port_byte_out(ATA_PRIMARY_LBAL, (lba & 0xFF));
    port_byte_out(ATA_PRIMARY_LBAM, ((lba >> 8) & 0xFF));
    port_byte_out(ATA_PRIMARY_LBAH, ((lba >> 16) & 0xFF));

   
    port_byte_out(ATA_PRIMARY_DRIVE, 0xE0 | ((lba >> 24) & 0x0F));

   
    port_byte_out(ATA_PRIMARY_CMD, ATA_CMD_READ_SECTORS);

    uint16_t *buf = (uint16_t *)buffer;
    uint32_t words = count * 256;  

    for (uint32_t i = 0; i < words; i++) {
        uint32_t timeout = 1000000;
        do {
            status = port_byte_in(ATA_PRIMARY_STATUS);
            if (status & ATA_STATUS_ERR) return -1;
            if (status == 0xFF) return -1;  /* no drive */
            if (--timeout == 0) return -1;  /* DRQ never came */
        } while (!(status & ATA_STATUS_DRQ));

        buf[i] = port_word_in(ATA_PRIMARY_DATA);
    }

    return count;
}

int ata_write_sectors(uint32_t lba, uint16_t count, void *buffer)
{
    if (!ata_drive_present) return -1;
    if (count == 0 || count > 256) return -1;

    if (ata_wait_ready() != 0) return -1;

    port_byte_out(ATA_PRIMARY_NSECTOR, count & 0xFF);
    port_byte_out(ATA_PRIMARY_LBAL, (lba & 0xFF));
    port_byte_out(ATA_PRIMARY_LBAM, ((lba >> 8) & 0xFF));
    port_byte_out(ATA_PRIMARY_LBAH, ((lba >> 16) & 0xFF));
    port_byte_out(ATA_PRIMARY_DRIVE, 0xE0 | ((lba >> 24) & 0x0F));
    port_byte_out(ATA_PRIMARY_CMD, ATA_CMD_WRITE_SECTORS);

    uint16_t *buf = (uint16_t *)buffer;

    for (uint16_t sector = 0; sector < count; sector++) {
        if (ata_wait_drq_or_error() != 0) {
            return -1;
        }

        for (uint32_t i = 0; i < 256; i++) {
            port_word_out(ATA_PRIMARY_DATA, *buf++);
        }
    }

    ata_wait_ready();
    port_byte_out(ATA_PRIMARY_CMD, ATA_CMD_CACHE_FLUSH);
    ata_wait_ready();

    if (port_byte_in(ATA_PRIMARY_STATUS) & ATA_STATUS_ERR) {
        return -1;
    }

    return count;
}
