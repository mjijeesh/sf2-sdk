/**
 * @file XPT2046.c
 * @brief Clean 3-byte full-duplex XPT2046 driver using SmartFusion2 MSS_SPI FIFO.
 */
#include "LIB_Config.h"
#include "XPT2046.h"

#define READ_TIMES              5u
#define LOST_NUM                1u
#define ERR_RANGE               50u

#define SPI_CTRL_ENABLE_MASK    0x00000001u
#define SPI_TXRXDFCOUNT_MASK    0x00FFFF00u
#define SPI_TXRXDFCOUNT_SHIFT   8u
#define SPI_STATUS_TX_DONE_MASK 0x00000001u
#define SPI_STATUS_RX_EMPTY_MASK 0x00000040u
#define SPI_CMD_FIFOS_RESET_MASK 0x0000000Cu

uint16_t xpt2046_read_ad_value(uint8_t chCmd)
{
    SPI_TypeDef *hw = TP_SPI_INSTANCE->hw_reg;
    uint8_t rx[3] = { 0u, 0u, 0u };

    /* 1. Switch MSS_SPI1 to slow XPT2046 clock (/64 = ~1.56 MHz) */
    uint32_t saved_ctrl = hw->CONTROL;
    uint32_t saved_clk  = hw->CLK_GEN;

    hw->CONTROL &= ~SPI_CTRL_ENABLE_MASK;
    hw->CLK_GEN  = (BOARD_TOUCH_SPI_CLK_DIV / 2u) - 1u; /* Slow SAR ADC clock */
    hw->TXRXDF_SIZE = 8u;
    hw->COMMAND |= SPI_CMD_FIFOS_RESET_MASK;
    hw->CONTROL  = (hw->CONTROL & ~SPI_TXRXDFCOUNT_MASK) | (3u << SPI_TXRXDFCOUNT_SHIFT);
    hw->CONTROL |= SPI_CTRL_ENABLE_MASK;

    /* 2. Assert TP_CS and perform atomic 3-byte full-duplex frame: {chCmd, 0x00, 0x00} */
    __XPT2046_CS_CLR();
    delay_us(2u);

    hw->TX_DATA = chCmd;
    hw->TX_DATA = 0x00u; /* Must be 0x00 so bit 7 (START) never retriggers XPT2046! */
    hw->TX_DATA = 0x00u;

    while ((hw->STATUS & SPI_STATUS_TX_DONE_MASK) == 0u) {
        ;
    }

    for (uint8_t i = 0u; i < 3u; i++) {
        while ((hw->STATUS & SPI_STATUS_RX_EMPTY_MASK) != 0u) {
            ;
        }
        rx[i] = (uint8_t)hw->RX_DATA;
    }

    __XPT2046_CS_SET();

    /* 3. Restore fast 25 MHz LCD SPI clock & control register */
    hw->CONTROL &= ~SPI_CTRL_ENABLE_MASK;
    hw->CLK_GEN  = saved_clk;
    hw->COMMAND |= SPI_CMD_FIFOS_RESET_MASK;
    hw->CONTROL  = saved_ctrl;

    /*
     * In a 24-clock full-duplex XPT2046 frame:
     *   rx[0] = high-Z during command byte
     *   rx[1] = BUSY (bit 7) + ADC[11:5] (bits 6..0)
     *   rx[2] = ADC[4:0] (bits 7..3) + 3 trailing zeros
     * Shifting >> 3 yields full 12-bit 0..4095; >> 4 yields 11-bit 0..2047.
     * Keep >> 4 to match Touch.c scale factors (0..2047).
     */
    return (uint16_t)(((((uint16_t)rx[1] << 8) | rx[2]) >> 4) & 0x07FFu);
}

static uint16_t xpt2046_read_average(uint8_t chCmd)
{
    uint16_t hwbuffer[READ_TIMES];
    uint32_t hwSum = 0u;

    for (uint8_t i = 0u; i < READ_TIMES; i++) {
        hwbuffer[i] = xpt2046_read_ad_value(chCmd);
    }

    for (uint8_t i = 0u; i < READ_TIMES - 1u; i++) {
        for (uint8_t j = (uint8_t)(i + 1u); j < READ_TIMES; j++) {
            if (hwbuffer[i] > hwbuffer[j]) {
                uint16_t tmp = hwbuffer[i];
                hwbuffer[i]  = hwbuffer[j];
                hwbuffer[j]  = tmp;
            }
        }
    }

    for (uint8_t i = LOST_NUM; i < READ_TIMES - LOST_NUM; i++) {
        hwSum += hwbuffer[i];
    }
    return (uint16_t)(hwSum / (READ_TIMES - 2u * LOST_NUM));
}

void xpt2046_init(void)
{
    uint16_t hwXpos = 0u, hwYpos = 0u;
    __XPT2046_CS_SET();
    xpt2046_read_xy(&hwXpos, &hwYpos);
}

void xpt2046_read_xy(uint16_t *phwXpos, uint16_t *phwYpos)
{
    *phwXpos = xpt2046_read_average(0xD0u);
    *phwYpos = xpt2046_read_average(0x90u);
}

bool xpt2046_twice_read_xy(uint16_t *phwXpos, uint16_t *phwYpos)
{
    uint16_t x1 = 0u, y1 = 0u, x2 = 0u, y2 = 0u;

    xpt2046_read_xy(&x1, &y1);
    xpt2046_read_xy(&x2, &y2);

    uint16_t dx = (x1 > x2) ? (x1 - x2) : (x2 - x1);
    uint16_t dy = (y1 > y2) ? (y1 - y2) : (y2 - y1);

    if (dx < ERR_RANGE && dy < ERR_RANGE) {
        *phwXpos = (uint16_t)((x1 + x2) >> 1);
        *phwYpos = (uint16_t)((y1 + y2) >> 1);
        return true;
    }

    return false;
}