#include "spi_flash.h"
#include <string.h>

/* Standard JEDEC SPI NOR Opcodes */
#define CMD_WRSR            0x01u   /* Write Status Register (Micron / Winbond) */
#define CMD_PP              0x02u   /* Page Program (up to 256 bytes) */
#define CMD_READ            0x03u   /* Read Data Bytes */
#define CMD_RDSR            0x05u   /* Read Status Register */
#define CMD_WREN            0x06u   /* Write Enable */
#define CMD_SE_4K           0x20u   /* 4KB Sector Erase */
#define CMD_ULBPR           0x98u   /* Global Block-Protection Unlock (SST26) */
#define CMD_JEDEC_ID        0x9Fu   /* Read JEDEC ID */
#define CMD_CE              0xC7u   /* Chip Erase */
#define CMD_BE_64K          0xD8u   /* 64KB Block Erase */

#define STATUS_WIP_MASK     0x01u   /* Write-In-Progress / BUSY bit */

static mss_spi_instance_t *s_spi = NULL;
static mss_spi_slave_t     s_ss  = MSS_SPI_SLAVE_0;
static spi_flash_info_t    s_info;

static void write_enable(void)
{
    uint8_t cmd = CMD_WREN;
    MSS_SPI_set_slave_select(s_spi, s_ss);
    MSS_SPI_transfer_block(s_spi, &cmd, 1u, NULL, 0u);
    MSS_SPI_clear_slave_select(s_spi, s_ss);
}

static void wait_ready(void)
{
    while ((spi_flash_read_status() & STATUS_WIP_MASK) != 0u) {
        /* Poll BUSY / WIP bit */
    }
}

static void decode_jedec_device(spi_flash_info_t *info)
{
    info->vendor_name = "Unknown";
    info->part_name   = "Generic SPI NOR";
    info->total_bytes = 0u;

    if (info->mfr_id == JEDEC_MFR_MICROCHIP) {
        info->vendor_name = "Microchip (SST)";
        if (info->mem_type == 0x26u) {
            switch (info->capacity_id) {
                case 0x41u: info->part_name = "SST26VF016B"; info->total_bytes = 2u  * 1024u * 1024u; break;
                case 0x42u: info->part_name = "SST26VF032B"; info->total_bytes = 4u  * 1024u * 1024u; break;
                case 0x43u: info->part_name = "SST26VF064B"; info->total_bytes = 8u  * 1024u * 1024u; break;
                default:    info->part_name = "SST26VFxxx";  break;
            }
        }
    } else if (info->mfr_id == JEDEC_MFR_MICRON) {
        info->vendor_name = "Micron";
        if (info->capacity_id >= 0x11u && info->capacity_id <= 0x18u) {
            info->total_bytes = (1u << info->capacity_id);
        }
        switch (info->capacity_id) {
            case 0x16u: info->part_name = "N25Q032A";   break;
            case 0x17u: info->part_name = "N25Q064A";   break;
            case 0x18u: info->part_name = "N25Q128A";   break;
            default:    info->part_name = "N25Q/MT25Q"; break;
        }
    } else if (info->mfr_id == JEDEC_MFR_WINBOND) {
        info->vendor_name = "Winbond";
        if (info->capacity_id >= 0x11u && info->capacity_id <= 0x18u) {
            info->total_bytes = (1u << info->capacity_id);
        }
        switch (info->capacity_id) {
            case 0x15u: info->part_name = "W25Q16";  break;
            case 0x16u: info->part_name = "W25Q32";  break;
            case 0x17u: info->part_name = "W25Q64";  break;
            case 0x18u: info->part_name = "W25Q128"; break;
            default:    info->part_name = "W25Qxx";  break;
        }
    }
}

bool spi_flash_init(mss_spi_instance_t *spi, mss_spi_slave_t ss)
{
    s_spi = spi;
    s_ss  = ss;
    memset(&s_info, 0, sizeof(s_info));

    MSS_SPI_init(s_spi);
    MSS_SPI_configure_master_mode(
        s_spi,
        s_ss,
        MSS_SPI_MODE0,
        16u,    /* Conservative clock divider matching working Creative board config */
        8u
    );

    uint8_t cmd   = CMD_JEDEC_ID;
    uint8_t rx[3] = { 0u, 0u, 0u };

    MSS_SPI_set_slave_select(s_spi, s_ss);
    MSS_SPI_transfer_block(s_spi, &cmd, 1u, rx, 3u);
    MSS_SPI_clear_slave_select(s_spi, s_ss);

    s_info.mfr_id      = rx[0];
    s_info.mem_type    = rx[1];
    s_info.capacity_id = rx[2];

    if (s_info.mfr_id == 0x00u || s_info.mfr_id == 0xFFu) {
        return false;
    }

    decode_jedec_device(&s_info);
    spi_flash_unlock_all();
    return true;
}

void spi_flash_get_info(spi_flash_info_t *info)
{
    if (info != NULL) {
        *info = s_info;
    }
}

uint8_t spi_flash_read_status(void)
{
    uint8_t cmd    = CMD_RDSR;
    uint8_t status = 0u;

    MSS_SPI_set_slave_select(s_spi, s_ss);
    MSS_SPI_transfer_block(s_spi, &cmd, 1u, &status, 1u);
    MSS_SPI_clear_slave_select(s_spi, s_ss);

    return status;
}

void spi_flash_unlock_all(void)
{
    if (s_info.mfr_id == JEDEC_MFR_MICROCHIP) {
        uint8_t cmd = CMD_ULBPR;
        write_enable();
        MSS_SPI_set_slave_select(s_spi, s_ss);
        MSS_SPI_transfer_block(s_spi, &cmd, 1u, NULL, 0u);
        MSS_SPI_clear_slave_select(s_spi, s_ss);
        wait_ready();   /* Wait for SST26 lock register write to complete */
    } else {
        uint8_t cmd[2] = { CMD_WRSR, 0x00u };
        write_enable();
        MSS_SPI_set_slave_select(s_spi, s_ss);
        MSS_SPI_transfer_block(s_spi, cmd, 2u, NULL, 0u);
        MSS_SPI_clear_slave_select(s_spi, s_ss);
        wait_ready();
    }
}

void spi_flash_read(uint32_t addr, uint8_t *buf, size_t len)
{
    size_t done = 0u;

    while (done < len) {
        uint32_t cur = addr + (uint32_t)done;
        size_t chunk = (len - done > 32768u) ? 32768u : (len - done);
        uint8_t tx[4] = {
            CMD_READ,
            (uint8_t)((cur >> 16) & 0xFFu),
            (uint8_t)((cur >> 8)  & 0xFFu),
            (uint8_t)(cur & 0xFFu)
        };

        /* Single MSS_SPI_transfer_block call for command+addr TX and payload RX */
        MSS_SPI_set_slave_select(s_spi, s_ss);
        MSS_SPI_transfer_block(s_spi, tx, 4u, &buf[done], (uint16_t)chunk);
        MSS_SPI_clear_slave_select(s_spi, s_ss);

        done += chunk;
    }
}

void spi_flash_sector_erase_4k(uint32_t addr)
{
    /* Use 64KB block erase (0xD8) on SST26 bottom/top parameter regions or 4KB elsewhere */
    uint8_t opcode = (s_info.mfr_id == JEDEC_MFR_MICROCHIP && addr < 0x10000u) ? CMD_BE_64K : CMD_SE_4K;
    uint32_t aligned = (opcode == CMD_BE_64K) ? (addr & ~0xFFFFu) : (addr & ~0xFFFu);

    uint8_t tx[4] = {
        opcode,
        (uint8_t)((aligned >> 16) & 0xFFu),
        (uint8_t)((aligned >> 8)  & 0xFFu),
        (uint8_t)(aligned & 0xFFu)
    };

    write_enable();

    MSS_SPI_set_slave_select(s_spi, s_ss);
    MSS_SPI_transfer_block(s_spi, tx, 4u, NULL, 0u);
    MSS_SPI_clear_slave_select(s_spi, s_ss);

    wait_ready();
}

void spi_flash_chip_erase(void)
{
    uint8_t cmd = CMD_CE;

    write_enable();

    MSS_SPI_set_slave_select(s_spi, s_ss);
    MSS_SPI_transfer_block(s_spi, &cmd, 1u, NULL, 0u);
    MSS_SPI_clear_slave_select(s_spi, s_ss);

    wait_ready();
}

void spi_flash_write(uint32_t addr, const uint8_t *data, size_t len)
{
    size_t idx = 0u;
    uint32_t cur = addr;

    while (idx < len) {
        uint32_t rem = SPI_FLASH_PAGE_SIZE - (cur & (SPI_FLASH_PAGE_SIZE - 1u));
        size_t chunk = (len - idx < rem) ? (len - idx) : rem;
        uint8_t tx[4u + SPI_FLASH_PAGE_SIZE];

        write_enable();

        /* Pack opcode + 24-bit address + data into one single MSS_SPI_transfer_block call */
        tx[0] = CMD_PP;
        tx[1] = (uint8_t)((cur >> 16) & 0xFFu);
        tx[2] = (uint8_t)((cur >> 8)  & 0xFFu);
        tx[3] = (uint8_t)(cur & 0xFFu);
        memcpy(&tx[4], &data[idx], chunk);

        MSS_SPI_set_slave_select(s_spi, s_ss);
        MSS_SPI_transfer_block(s_spi, tx, (uint16_t)(4u + chunk), NULL, 0u);
        MSS_SPI_clear_slave_select(s_spi, s_ss);

        wait_ready();

        cur += (uint32_t)chunk;
        idx += chunk;
    }
}
