#include "SPI.h"

/* SmartFusion2 MSS SPI register bit masks (from mss_spi.c) */
#define SPI_CTRL_ENABLE_MASK        0x00000001u
#define SPI_TXRXDFCOUNT_MASK        0x00FFFF00u
#define SPI_TXRXDFCOUNT_SHIFT       8u
#define SPI_STATUS_TX_DONE_MASK     0x00000001u
#define SPI_STATUS_RX_EMPTY_MASK    0x00000040u
#define SPI_STATUS_TX_FULL_MASK     0x00000100u
#define SPI_CMD_FIFOS_RESET_MASK    0x0000000Cu

uint8_t spi_read_write_byte(mss_spi_instance_t *tSPIx, uint8_t chByte)
{
    uint8_t rx_byte = 0;
    MSS_SPI_transfer_block(tSPIx, &chByte, 1u, &rx_byte, 1u);
    return rx_byte;
}

void spi_write_byte(mss_spi_instance_t *tSPIx, uint8_t chByte)
{
    /* Fast single-byte write directly through hardware registers */
    SPI_TypeDef *hw = tSPIx->hw_reg;

    hw->COMMAND |= SPI_CMD_FIFOS_RESET_MASK;
    hw->CONTROL &= ~SPI_CTRL_ENABLE_MASK;
    hw->CONTROL  = (hw->CONTROL & ~SPI_TXRXDFCOUNT_MASK) | (1u << SPI_TXRXDFCOUNT_SHIFT);
    hw->TXRXDF_SIZE = 8u;
    hw->CONTROL |= SPI_CTRL_ENABLE_MASK;

    hw->TX_DATA = chByte;
    while ((hw->STATUS & SPI_STATUS_TX_DONE_MASK) == 0u) {
        ;
    }
    (void)hw->RX_DATA;
}

uint8_t spi_read_byte(mss_spi_instance_t *tSPIx)
{
    uint8_t status = 0;
    MSS_SPI_transfer_block(tSPIx, 0, 0, &status, 1u);
    return status;
}

void spi_write_buffer(mss_spi_instance_t *tSPIx, const uint8_t *pBuf, uint32_t len)
{
    SPI_TypeDef *hw = tSPIx->hw_reg;

    while (len > 0u) {
        /* MSS_SPI TXRXDFCOUNT field holds up to 65535 frames per block */
        uint32_t chunk = (len > 0xFFF0u) ? 0xFFF0u : len;
        len -= chunk;

        hw->COMMAND |= SPI_CMD_FIFOS_RESET_MASK;
        hw->CONTROL &= ~SPI_CTRL_ENABLE_MASK;
        hw->CONTROL  = (hw->CONTROL & ~SPI_TXRXDFCOUNT_MASK) | (chunk << SPI_TXRXDFCOUNT_SHIFT);
        hw->TXRXDF_SIZE = 8u;
        hw->CONTROL |= SPI_CTRL_ENABLE_MASK;

        for (uint32_t i = 0; i < chunk; ++i) {
            while ((hw->STATUS & SPI_STATUS_TX_FULL_MASK) != 0u) {
                /* Drain RX FIFO while waiting so RX_OVERFLOW never asserts */
                if ((hw->STATUS & SPI_STATUS_RX_EMPTY_MASK) == 0u) {
                    (void)hw->RX_DATA;
                }
            }
            hw->TX_DATA = pBuf[i];
        }

        while ((hw->STATUS & SPI_STATUS_TX_DONE_MASK) == 0u) {
            ;
        }
        hw->COMMAND |= SPI_CMD_FIFOS_RESET_MASK;
    }
}

void spi_write_color_repeat(mss_spi_instance_t *tSPIx, uint16_t color, uint32_t pixel_count)
{
    SPI_TypeDef *hw = tSPIx->hw_reg;
    const uint8_t hi = (uint8_t)(color >> 8);
    const uint8_t lo = (uint8_t)(color & 0xFFu);
    uint32_t total_bytes = pixel_count * 2u;

    while (total_bytes > 0u) {
        /* Keep chunk even so hi/lo RGB565 byte pairs never split across blocks */
        uint32_t chunk = (total_bytes > 0xFFFEu) ? 0xFFFEu : total_bytes;
        total_bytes -= chunk;

        hw->COMMAND |= SPI_CMD_FIFOS_RESET_MASK;
        hw->CONTROL &= ~SPI_CTRL_ENABLE_MASK;
        hw->CONTROL  = (hw->CONTROL & ~SPI_TXRXDFCOUNT_MASK) | (chunk << SPI_TXRXDFCOUNT_SHIFT);
        hw->TXRXDF_SIZE = 8u;
        hw->CONTROL |= SPI_CTRL_ENABLE_MASK;

        for (uint32_t i = 0; i < chunk; i += 2u) {
            while ((hw->STATUS & SPI_STATUS_TX_FULL_MASK) != 0u) {
                ;
            }
            hw->TX_DATA = hi;
            while ((hw->STATUS & SPI_STATUS_TX_FULL_MASK) != 0u) {
                ;
            }
            hw->TX_DATA = lo;
        }

        while ((hw->STATUS & SPI_STATUS_TX_DONE_MASK) == 0u) {
            ;
        }
        hw->COMMAND |= SPI_CMD_FIFOS_RESET_MASK;
    }
}