#include "bsp.h"

int main(void) {
    bsp_init();
    mss_spi_instance_t *spi = bsp_get_user_spi();

    MSS_SPI_init(spi);
    MSS_SPI_configure_master_mode(
        spi,
        MSS_SPI_SLAVE_0,
        MSS_SPI_MODE0,
        8u,
        8
    );

    uint8_t tx_data[4] = {0x9F, 0x00, 0x00, 0x00};
    uint8_t rx_data[4] = {0};

    MSS_SPI_set_slave_select(spi, MSS_SPI_SLAVE_0);
    MSS_SPI_transfer_block(spi, tx_data, sizeof(tx_data), rx_data, sizeof(rx_data));
    MSS_SPI_clear_slave_select(spi, MSS_SPI_SLAVE_0);

    while (1) {
        bsp_led_set(0, rx_data[1] != 0x00);
    }
    return 0;
}
