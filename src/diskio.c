#include "ff.h"
#include "diskio.h"
#include "sd_card.h"

static DSTATUS status = STA_NOINIT;

// Initialize SD card
DSTATUS disk_initialize(BYTE pdrv)
{
    if (pdrv != 0)
        return STA_NOINIT;

    status = sd_init() ? 0 : STA_NOINIT;

    return status;
}

// Return card status
DSTATUS disk_status(BYTE pdrv)
{
    if (pdrv != 0)
        return STA_NOINIT;

    return status;
}

// Read sectors
DRESULT disk_read(BYTE pdrv, BYTE *buff,
                  LBA_t sector, UINT count)
{
    if (pdrv != 0 || count == 0)
        return RES_PARERR;

    if (status & STA_NOINIT)
        return RES_NOTRDY;

    for (UINT i = 0; i < count; i++)
    {
        if (!sd_read_block(sector + i, buff + i * 512))
            return RES_ERROR;
    }

    return RES_OK;
}

// Write sectors
DRESULT disk_write(BYTE pdrv, const BYTE *buff,
                   LBA_t sector, UINT count)
{
    if (pdrv != 0 || count == 0)
        return RES_PARERR;

    if (status & STA_NOINIT)
        return RES_NOTRDY;

    for (UINT i = 0; i < count; i++)
    {
        if (!sd_write_block(sector + i, buff + i * 512))
            return RES_ERROR;
    }

    return RES_OK;
}

// Miscellaneous disk operations
DRESULT disk_ioctl(BYTE pdrv, BYTE cmd, void *buff)
{
    if (pdrv != 0)
        return RES_PARERR;

    if (status & STA_NOINIT)
        return RES_NOTRDY;

    switch (cmd)
    {
        case CTRL_SYNC:
            return RES_OK;

        case GET_SECTOR_SIZE:
            *(WORD *)buff = 512;
            return RES_OK;

        default:
            return RES_PARERR;
    }
}