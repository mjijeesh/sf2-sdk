#include "ili9488.h"
#include "ac320007_config.h"

#define ILI9488_SWRESET  0x01U
#define ILI9488_SLPOUT   0x11U
#define ILI9488_DISPON   0x29U
#define ILI9488_CASET    0x2AU
#define ILI9488_PASET    0x2BU
#define ILI9488_RAMWR    0x2CU
#define ILI9488_MADCTL   0x36U
#define ILI9488_PIXFMT   0x3AU

static void send_cmd(uint8_t cmd)
{
    ac320007_hw_cs_assert(1U);
    ac320007_hw_dc_set_data(0U);
    (void)ac320007_hw_spi_write(&cmd, 1U);
    ac320007_hw_cs_assert(0U);
}

static void send_data(const uint8_t *data, uint32_t len)
{
    if (len == 0U) {
        return;
    }
    ac320007_hw_cs_assert(1U);
    ac320007_hw_dc_set_data(1U);
    (void)ac320007_hw_spi_write(data, len);
    ac320007_hw_cs_assert(0U);
}

void ili9488_set_rotation(ili9488_rotation_t rot)
{
    uint8_t madctl = 0x48U; /* MX + BGR (Portrait 320x480) */
    switch (rot) {
        case ILI9488_ROT_0:   madctl = 0x48U; break;
        case ILI9488_ROT_90:  madctl = 0x28U; break;
        case ILI9488_ROT_180: madctl = 0x88U; break;
        case ILI9488_ROT_270: madctl = 0xE8U; break;
        default:              madctl = 0x48U; break;
    }
    send_cmd(ILI9488_MADCTL);
    send_data(&madctl, 1U);
}

int ili9488_init(ili9488_rotation_t rot)
{
    ac320007_hw_cs_assert(0U);
    ac320007_hw_bl_set(0U);

    ac320007_hw_rst_assert(1U);
    ac320007_hw_delay_ms(20U);
    ac320007_hw_rst_assert(0U);
    ac320007_hw_delay_ms(120U);

    send_cmd(ILI9488_SWRESET);
    ac320007_hw_delay_ms(120U);

    /* Power / VCOM / Interface Control for ILI9488 4-wire SPI */
    {
        static const uint8_t pwr1[] = { 0x17U, 0x15U };
        static const uint8_t pwr2[] = { 0x41U };
        static const uint8_t vcom[] = { 0x00U, 0x12U, 0x80U };
        static const uint8_t ifmd[] = { 0x00U };
        static const uint8_t frmc[] = { 0xA0U };
        static const uint8_t invc[] = { 0x02U };
        static const uint8_t dfun[] = { 0x02U, 0x02U, 0x3BU };

        send_cmd(0xC0U); send_data(pwr1, sizeof(pwr1));
        send_cmd(0xC1U); send_data(pwr2, sizeof(pwr2));
        send_cmd(0xC5U); send_data(vcom, sizeof(vcom));
        send_cmd(0xB0U); send_data(ifmd, sizeof(ifmd));
        send_cmd(0xB1U); send_data(frmc, sizeof(frmc));
        send_cmd(0xB4U); send_data(invc, sizeof(invc));
        send_cmd(0xB6U); send_data(dfun, sizeof(dfun));
    }

    /* CRITICAL: 4-wire SPI on ILI9488 requires 18-bit RGB666 (0x66), 3 bytes/pixel */
    {
        uint8_t pixfmt = 0x66U;
        send_cmd(ILI9488_PIXFMT);
        send_data(&pixfmt, 1U);
    }

    ili9488_set_rotation(rot);

    send_cmd(ILI9488_SLPOUT);
    ac320007_hw_delay_ms(120U);

    send_cmd(ILI9488_DISPON);
    ac320007_hw_delay_ms(25U);
    ac320007_hw_bl_set(1U);
    return 0;
}

void ili9488_set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    uint8_t buf[4];

    buf[0] = (uint8_t)(x0 >> 8);
    buf[1] = (uint8_t)(x0 & 0xFFU);
    buf[2] = (uint8_t)(x1 >> 8);
    buf[3] = (uint8_t)(x1 & 0xFFU);
    send_cmd(ILI9488_CASET);
    send_data(buf, 4U);

    buf[0] = (uint8_t)(y0 >> 8);
    buf[1] = (uint8_t)(y0 & 0xFFU);
    buf[2] = (uint8_t)(y1 >> 8);
    buf[3] = (uint8_t)(y1 & 0xFFU);
    send_cmd(ILI9488_PASET);
    send_data(buf, 4U);

    send_cmd(ILI9488_RAMWR);
}

/* Convert native little-endian LVGL RGB565 pixels -> 3-byte RGB666 bursts */
void ili9488_write_pixels_rgb565(const uint16_t *pixels, uint32_t count)
{
    uint8_t chunk[384]; /* 128 pixels * 3 bytes */
    uint32_t idx = 0U;

    ac320007_hw_cs_assert(1U);
    ac320007_hw_dc_set_data(1U);

    while (idx < count) {
        uint32_t n = count - idx;
        if (n > 128U) {
            n = 128U;
        }
        for (uint32_t i = 0U; i < n; i++) {
            uint16_t px = pixels[idx + i];
            chunk[3U * i]      = (uint8_t)((px >> 8) & 0xF8U); /* R6 in [7:2] */
            chunk[3U * i + 1U] = (uint8_t)((px >> 3) & 0xFCU); /* G6 in [7:2] */
            chunk[3U * i + 2U] = (uint8_t)((px << 3) & 0xF8U); /* B6 in [7:2] */
        }
        (void)ac320007_hw_spi_write(chunk, n * 3U);
        idx += n;
    }

    ac320007_hw_cs_assert(0U);
}

void ili9488_fill_rgb565(uint16_t color, uint32_t count)
{
    uint8_t chunk[384];
    uint8_t r = (uint8_t)((color >> 8) & 0xF8U);
    uint8_t g = (uint8_t)((color >> 3) & 0xFCU);
    uint8_t b = (uint8_t)((color << 3) & 0xF8U);

    for (uint32_t i = 0U; i < 128U; i++) {
        chunk[3U * i]      = r;
        chunk[3U * i + 1U] = g;
        chunk[3U * i + 2U] = b;
    }

    ac320007_hw_cs_assert(1U);
    ac320007_hw_dc_set_data(1U);
    while (count > 0U) {
        uint32_t n = (count > 128U) ? 128U : count;
        (void)ac320007_hw_spi_write(chunk, n * 3U);
        count -= n;
    }
    ac320007_hw_cs_assert(0U);
}

void ili9488_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    if (w == 0U || h == 0U) {
        return;
    }
    ili9488_set_window(x, y, (uint16_t)(x + w - 1U), (uint16_t)(y + h - 1U));
    ili9488_fill_rgb565(color, (uint32_t)w * (uint32_t)h);
}

void ili9488_backlight(uint8_t on)
{
    ac320007_hw_bl_set(on ? 1U : 0U);
}