#include "bsp.h"
#include "board_config.h"
#include "m2sxxx.h"
#include "system_m2sxxx.h"
#include "ac320007_config.h"
#include "mss_timer.h"

static uint8_t s_sw_idle_level[2] = { 1u, 1u };

void bsp_init(void)
{
    SYSREG->WDOG_CR = 0x00000000u;
    SystemCoreClockUpdate();

    MSS_GPIO_init();

    /* On-board LEDs */
    MSS_GPIO_config(BOARD_LED0_GPIO, MSS_GPIO_OUTPUT_MODE);
    MSS_GPIO_config(BOARD_LED1_GPIO, MSS_GPIO_OUTPUT_MODE);
    MSS_GPIO_set_output(BOARD_LED0_GPIO, 0u);
    MSS_GPIO_set_output(BOARD_LED1_GPIO, 0u);

    /* On-board user pushbuttons: SW2 (GPIO8) and SW3 (GPIO9) */
    MSS_GPIO_config(BOARD_SW2_GPIO, MSS_GPIO_INPUT_MODE);
    MSS_GPIO_config(BOARD_SW3_GPIO, MSS_GPIO_INPUT_MODE);

    uint32_t in = MSS_GPIO_get_inputs();
    s_sw_idle_level[0] = (uint8_t)((in >> BOARD_SW2_GPIO) & 1u);
    s_sw_idle_level[1] = (uint8_t)((in >> BOARD_SW3_GPIO) & 1u);

    MSS_UART_init(
        BOARD_DEBUG_UART,
        BOARD_DEBUG_UART_BAUD,
        MSS_UART_DATA_8_BITS | MSS_UART_NO_PARITY | MSS_UART_ONE_STOP_BIT
    );
}

void bsp_led_toggle(uint8_t led_idx)
{
    mss_gpio_id_t pin;
    if (led_idx == 0u) {
        pin = BOARD_LED0_GPIO;
    } else if (led_idx == 1u) {
        pin = BOARD_LED1_GPIO;
    } else {
        return;
    }

    uint32_t current = (MSS_GPIO_get_outputs() >> pin) & 1u;
    MSS_GPIO_set_output(pin, (uint8_t)(!current));
}

void bsp_led_set(uint8_t led_idx, uint8_t state)
{
    if (led_idx == 0u) {
        MSS_GPIO_set_output(BOARD_LED0_GPIO, state ? 1u : 0u);
    } else if (led_idx == 1u) {
        MSS_GPIO_set_output(BOARD_LED1_GPIO, state ? 1u : 0u);
    }
}

uint8_t bsp_button_read_raw(uint8_t btn_id)
{
    uint32_t in = MSS_GPIO_get_inputs();
    if (btn_id == BOARD_SW2_ID) {
        return (uint8_t)((in >> BOARD_SW2_GPIO) & 1u);
    }
    if (btn_id == BOARD_SW3_ID) {
        return (uint8_t)((in >> BOARD_SW3_GPIO) & 1u);
    }
    return 0u;
}

bool bsp_button_is_pressed(uint8_t btn_id)
{
    if (btn_id <= BOARD_SW3_ID) {
        return (bsp_button_read_raw(btn_id) != s_sw_idle_level[btn_id]);
    }
    return false;
}

mss_uart_instance_t* bsp_get_debug_uart(void)
{
    return BOARD_DEBUG_UART;
}

mss_spi_instance_t* bsp_get_user_spi(void)
{
    return BOARD_USER_SPI;
}

mss_spi_slave_t bsp_get_flash_ss(void)
{
    return BOARD_FLASH_SPI_SLAVE;
}

mss_spi_instance_t* bsp_get_flash_spi(void)
{
    return BOARD_FLASH_SPI;
}

/* SmartFusion2 MSS SPI register masks for high-throughput FIFO streaming */
#define SF2_SPI_CTRL_ENABLE_MASK     0x00000001u
#define SF2_SPI_TXRXDFCOUNT_MASK     0x00FFFF00u
#define SF2_SPI_TXRXDFCOUNT_SHIFT    8u
#define SF2_SPI_STATUS_TX_DONE_MASK  0x00000001u
#define SF2_SPI_STATUS_RX_EMPTY_MASK 0x00000040u
#define SF2_SPI_STATUS_TX_FULL_MASK  0x00000100u
#define SF2_SPI_CMD_FIFOS_RESET_MASK 0x0000000Cu

/* SmartFusion2 MSS I2C0 (APB0 @ 0x40002000) CTRL bit masks */
#define SF2_I2C_CTRL_CR0             (1u << 0)
#define SF2_I2C_CTRL_CR1             (1u << 1)
#define SF2_I2C_CTRL_AA              (1u << 2)
#define SF2_I2C_CTRL_SI              (1u << 3)
#define SF2_I2C_CTRL_STO             (1u << 4)
#define SF2_I2C_CTRL_STA             (1u << 5)
#define SF2_I2C_CTRL_ENS1            (1u << 6)
#define SF2_I2C_CTRL_CR2             (1u << 7)

/* CR2:CR1:CR0 = 1:0:0 -> PCLK0 / 960 (~104 kHz @ 100 MHz APB0, clean with MikroBUS pullups) */
#define SF2_I2C_BASE_CFG             (SF2_I2C_CTRL_ENS1 | SF2_I2C_CTRL_CR2)

static void i2c0_short_delay(uint32_t loops)
{
    for (volatile uint32_t d = 0u; d < loops; ++d) {
        __NOP();
    }
}

static int i2c0_wait_si(void)
{
    volatile uint32_t timeout = 300000u;
    while (((I2C0->CTRL & SF2_I2C_CTRL_SI) == 0u) && (timeout > 0u)) {
        timeout--;
    }
    return (timeout > 0u) ? 0 : -1;
}

static void i2c0_reset_bus(void)
{
    SYSREG->SOFT_RST_CR |= SYSREG_I2C0_SOFTRESET_MASK;
    i2c0_short_delay(400u);
    SYSREG->SOFT_RST_CR &= ~SYSREG_I2C0_SOFTRESET_MASK;
    i2c0_short_delay(400u);
    I2C0->CTRL = SF2_I2C_BASE_CFG;
}

static void i2c0_stop(void)
{
    /* Assert STO and clear STA + SI in a single write so CoreI2C emits a full STOP */
    I2C0->CTRL = (uint8_t)(SF2_I2C_BASE_CFG | SF2_I2C_CTRL_STO);
    volatile uint32_t timeout = 50000u;
    while (((I2C0->CTRL & SF2_I2C_CTRL_STO) != 0u) && (timeout > 0u)) {
        timeout--;
    }
    /* Satisfy maXTouch tBUF (>= 4.7 us bus-free time between STOP and next START) */
    i2c0_short_delay(800u);
}

void ac320007_hw_init(void)
{
    /* 1. Configure LCD RST (GPIO_5), LCD DC (GPIO_6), and Touch INT/CHG (GPIO_7) */
    MSS_GPIO_config(MSS_GPIO_5, MSS_GPIO_OUTPUT_MODE);
    MSS_GPIO_config(MSS_GPIO_6, MSS_GPIO_OUTPUT_MODE);
    MSS_GPIO_config(MSS_GPIO_7, MSS_GPIO_INPUT_MODE);

    MSS_GPIO_set_output(MSS_GPIO_5, 1u); /* Deassert reset (HIGH) */
    MSS_GPIO_set_output(MSS_GPIO_6, 0u); /* Command mode default  */

    /* 2. Initialize MSS_SPI1 for ILI9488 (4-wire SPI Mode 0, hardware SS0)
     *    PCLK1 = 100 MHz -> divider 6 => ~16.6 MHz */
    MSS_SPI_init(&g_mss_spi1);
    MSS_SPI_configure_master_mode(
        &g_mss_spi1,
        MSS_SPI_SLAVE_0,
        MSS_SPI_MODE0,
        6u,
        8u
    );

    /* 3. Release MSS_I2C0 from soft reset and enable master @ ~104 kHz */
    i2c0_reset_bus();
}

void ac320007_hw_cs_assert(uint8_t assert)
{
    if (assert) {
        MSS_SPI_set_slave_select(&g_mss_spi1, MSS_SPI_SLAVE_0);
    } else {
        MSS_SPI_clear_slave_select(&g_mss_spi1, MSS_SPI_SLAVE_0);
    }
}

void ac320007_hw_dc_set_data(uint8_t is_data)
{
    GPIO_BITBAND->GPIO_OUT[MSS_GPIO_6] = is_data ? 1u : 0u;
}

void ac320007_hw_rst_assert(uint8_t assert)
{
    GPIO_BITBAND->GPIO_OUT[MSS_GPIO_5] = assert ? 0u : 1u;
}

void ac320007_hw_bl_set(uint8_t on)
{
    /* Backlight is self-powered on AC320007 unless wired to an extra MikroBUS pin */
    (void)on;
}

uint8_t ac320007_hw_touch_irq_asserted(void)
{
    /* maXTouch CHG/ is active-low on GPIO_7 */
    return ((MSS_GPIO_get_inputs() & MSS_GPIO_7_MASK) == 0u) ? 1u : 0u;
}

void ac320007_hw_delay_ms(uint32_t ms)
{
    uint32_t pclk_hz = (g_FrequencyPCLK0 != 0u) ? g_FrequencyPCLK0 : SystemCoreClock;
    uint32_t ticks_per_ms = pclk_hz / 1000u;

    while (ms > 0u) {
        uint32_t step = (ms > 500u) ? 500u : ms;
        MSS_TIM1_init(MSS_TIMER_ONE_SHOT_MODE);
        MSS_TIM1_load_immediate(step * ticks_per_ms);
        MSS_TIM1_disable_irq();
        MSS_TIM1_start();
        while (MSS_TIM1_get_current_value() > 0u) {
            ;
        }
        MSS_TIM1_stop();
        ms -= step;
    }
}

int ac320007_hw_spi_write(const uint8_t *data, uint32_t len)
{
    if (data == NULL || len == 0u) {
        return 0;
    }

    SPI_TypeDef *hw = g_mss_spi1.hw_reg;

    while (len > 0u) {
        uint32_t chunk = (len > 0xFFF0u) ? 0xFFF0u : len;
        len -= chunk;

        hw->COMMAND |= SF2_SPI_CMD_FIFOS_RESET_MASK;
        hw->CONTROL &= ~SF2_SPI_CTRL_ENABLE_MASK;
        hw->CONTROL  = (hw->CONTROL & ~SF2_SPI_TXRXDFCOUNT_MASK) | (chunk << SF2_SPI_TXRXDFCOUNT_SHIFT);
        hw->TXRXDF_SIZE = 8u;
        hw->CONTROL |= SF2_SPI_CTRL_ENABLE_MASK;

        for (uint32_t i = 0u; i < chunk; ++i) {
            while ((hw->STATUS & SF2_SPI_STATUS_TX_FULL_MASK) != 0u) {
                if ((hw->STATUS & SF2_SPI_STATUS_RX_EMPTY_MASK) == 0u) {
                    (void)hw->RX_DATA;
                }
            }
            hw->TX_DATA = data[i];
        }

        while ((hw->STATUS & SF2_SPI_STATUS_TX_DONE_MASK) == 0u) {
            ;
        }
        hw->COMMAND |= SF2_SPI_CMD_FIFOS_RESET_MASK;
    }
    return 0;
}

int ac320007_hw_i2c_write_read(uint8_t addr,
                               const uint8_t *tx, uint32_t tx_len,
                               uint8_t *rx, uint32_t rx_len)
{
    /* Phase 1: Master TX (16-bit little-endian register pointer / payload) */
    if (tx != NULL && tx_len > 0u) {
        I2C0->CTRL = (uint8_t)(SF2_I2C_BASE_CFG | SF2_I2C_CTRL_STA);
        if (i2c0_wait_si() != 0) { i2c0_reset_bus(); return -1; }

        uint8_t st = I2C0->STATUS;
        if (st != 0x08u && st != 0x10u) { i2c0_stop(); return -2; }

        I2C0->DATA = (uint8_t)(addr << 1); /* SLA+W */
        I2C0->CTRL = SF2_I2C_BASE_CFG;     /* Clear STA and SI */
        if (i2c0_wait_si() != 0) { i2c0_reset_bus(); return -3; }
        if (I2C0->STATUS != 0x18u) { i2c0_stop(); return -4; }

        for (uint32_t i = 0u; i < tx_len; ++i) {
            I2C0->DATA = tx[i];
            I2C0->CTRL = SF2_I2C_BASE_CFG; /* Clear SI */
            if (i2c0_wait_si() != 0) { i2c0_reset_bus(); return -5; }
            if (I2C0->STATUS != 0x28u) { i2c0_stop(); return -6; }
        }

        /* Emit clean STOP after setting maXTouch address pointer */
        i2c0_stop();
    }

    /* Phase 2: Master RX (separate START + SLA+R transaction) */
    if (rx != NULL && rx_len > 0u) {
        I2C0->CTRL = (uint8_t)(SF2_I2C_BASE_CFG | SF2_I2C_CTRL_STA);
        if (i2c0_wait_si() != 0) { i2c0_reset_bus(); return -7; }

        uint8_t st = I2C0->STATUS;
        if (st != 0x08u && st != 0x10u) { i2c0_stop(); return -8; }

        I2C0->DATA = (uint8_t)((addr << 1) | 1u); /* SLA+R */
        I2C0->CTRL = SF2_I2C_BASE_CFG;            /* Clear STA and SI */
        if (i2c0_wait_si() != 0) { i2c0_reset_bus(); return -9; }
        if (I2C0->STATUS != 0x40u) { i2c0_stop(); return -10; }

        for (uint32_t i = 0u; i < rx_len; ++i) {
            if ((i + 1u) < rx_len) {
                I2C0->CTRL = (uint8_t)(SF2_I2C_BASE_CFG | SF2_I2C_CTRL_AA);
            } else {
                I2C0->CTRL = SF2_I2C_BASE_CFG; /* NACK final byte */
            }
            if (i2c0_wait_si() != 0) { i2c0_reset_bus(); return -11; }

            uint8_t rx_st = I2C0->STATUS;
            if (rx_st != 0x50u && rx_st != 0x58u) { i2c0_stop(); return -12; }
            rx[i] = I2C0->DATA;
        }
        i2c0_stop();
    }

    return 0;
}
