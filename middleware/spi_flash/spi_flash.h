#ifndef SPI_FLASH_H
#define SPI_FLASH_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "mss_spi.h"

#define SPI_FLASH_PAGE_SIZE     256u
#define SPI_FLASH_SECTOR_SIZE   4096u

/* JEDEC Manufacturer IDs */
#define JEDEC_MFR_MICROCHIP     0xBFu   /* SST26 series */
#define JEDEC_MFR_MICRON        0x20u   /* N25Q / MT25Q series */
#define JEDEC_MFR_WINBOND       0xEFu   /* W25Q series */

typedef struct {
    uint8_t     mfr_id;
    uint8_t     mem_type;
    uint8_t     capacity_id;
    uint32_t    total_bytes;
    const char *vendor_name;
    const char *part_name;
} spi_flash_info_t;

bool    spi_flash_init(mss_spi_instance_t *spi, mss_spi_slave_t ss);
void    spi_flash_get_info(spi_flash_info_t *info);
uint8_t spi_flash_read_status(void);
void    spi_flash_unlock_all(void);
void    spi_flash_read(uint32_t addr, uint8_t *buf, size_t len);
void    spi_flash_sector_erase_4k(uint32_t addr);
void    spi_flash_chip_erase(void);
void    spi_flash_write(uint32_t addr, const uint8_t *data, size_t len);

#endif
