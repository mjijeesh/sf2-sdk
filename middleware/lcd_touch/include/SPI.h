#ifndef _USE_SPI_H_
#define _USE_SPI_H_

#include <stdint.h>
#include "mss_spi.h"

extern uint8_t spi_read_write_byte(mss_spi_instance_t *tSPIx, uint8_t chByte);
extern uint8_t spi_read_byte(mss_spi_instance_t *tSPIx);
extern void    spi_write_byte(mss_spi_instance_t *tSPIx, uint8_t chByte);

/* High-speed bulk streaming helpers for LCD GRAM */
extern void spi_write_buffer(mss_spi_instance_t *tSPIx, const uint8_t *pBuf, uint32_t len);
extern void spi_write_color_repeat(mss_spi_instance_t *tSPIx, uint16_t color, uint32_t pixel_count);

#endif /* _USE_SPI_H_ */