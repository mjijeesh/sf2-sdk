#include "maxtouch.h"
#include "ac320007_config.h"

static uint8_t  s_addr      = AC320007_TOUCH_I2C_ADDR;
static uint16_t s_t5_addr   = 0U;
static uint8_t  s_t5_size   = 0U;

static uint16_t s_t100_addr    = 0U;
static uint8_t  s_t100_rid_min = 0U;
static uint8_t  s_t100_rid_max = 0U;

static uint16_t s_t9_addr      = 0U;
static uint8_t  s_t9_rid_min   = 0U;
static uint8_t  s_t9_rid_max   = 0U;

static uint16_t s_x_max = AC320007_LCD_WIDTH  - 1U;
static uint16_t s_y_max = AC320007_LCD_HEIGHT - 1U;

static int mxt_read_reg(uint16_t reg, uint8_t *buf, uint16_t len)
{
    uint8_t addr_le[2] = { (uint8_t)(reg & 0xFFU), (uint8_t)(reg >> 8) };
    return ac320007_hw_i2c_write_read(s_addr, addr_le, 2U, buf, len);
}

static uint16_t scale_coord(uint16_t raw, uint16_t max_raw, uint16_t target_size)
{
    if (max_raw == 0U || target_size == 0U) {
        return raw;
    }
    if (raw > max_raw) {
        raw = max_raw;
    }
    return (uint16_t)(((uint32_t)raw * (uint32_t)(target_size - 1U)) / (uint32_t)max_raw);
}

int maxtouch_init(uint8_t i2c_addr)
{
    uint8_t info[7];
    uint8_t next_rid = 1U;

    s_t5_addr = 0U;
    s_t100_rid_min = s_t100_rid_max = 0U;
    s_t9_rid_min   = s_t9_rid_max   = 0U;

    if (i2c_addr != 0U) {
        s_addr = i2c_addr;
    }

    if (mxt_read_reg(0x0000U, info, sizeof(info)) != 0) {
        /* Try alternate maXTouch I2C address 0x4B if 0x4A NACKed */
        s_addr = (s_addr == 0x4AU) ? 0x4BU : 0x4AU;
        if (mxt_read_reg(0x0000U, info, sizeof(info)) != 0) {
            return -1;
        }
    }

    uint8_t  num_objs   = info[6];
    uint16_t table_addr = 0x0007U;

    for (uint8_t i = 0U; i < num_objs; i++) {
        uint8_t raw[6];
        if (mxt_read_reg(table_addr, raw, sizeof(raw)) != 0) {
            return -2;
        }

        uint8_t  obj_type  = raw[0];
        uint16_t start     = (uint16_t)raw[1] | ((uint16_t)raw[2] << 8);
        uint8_t  size      = (uint8_t)(raw[3] + 1U);
        uint8_t  instances = (uint8_t)(raw[4] + 1U);
        uint8_t  rids      = (uint8_t)(instances * raw[5]);

        if (obj_type == 5U) {
            s_t5_addr = start;
            s_t5_size = size;
        } else if (obj_type == 100U && rids > 0U) {
            s_t100_addr    = start;
            s_t100_rid_min = next_rid;
            s_t100_rid_max = (uint8_t)(next_rid + rids - 1U);
        } else if (obj_type == 9U && rids > 0U) {
            s_t9_addr    = start;
            s_t9_rid_min = next_rid;
            s_t9_rid_max = (uint8_t)(next_rid + rids - 1U);
        }

        next_rid   = (uint8_t)(next_rid + rids);
        table_addr = (uint16_t)(table_addr + 6U);
    }

    if (s_t5_addr == 0U) {
        return -3;
    }

    /* Query configured XRANGE / YRANGE from T100 (offsets 13 & 24) or T9 (offsets 18 & 20) */
    if (s_t100_addr != 0U) {
        uint8_t xr[2], yr[2];
        if (mxt_read_reg((uint16_t)(s_t100_addr + 13U), xr, 2U) == 0 &&
            mxt_read_reg((uint16_t)(s_t100_addr + 24U), yr, 2U) == 0) {
            uint16_t xm = (uint16_t)xr[0] | ((uint16_t)xr[1] << 8);
            uint16_t ym = (uint16_t)yr[0] | ((uint16_t)yr[1] << 8);
            s_x_max = (xm > 0U) ? xm : 1023U;
            s_y_max = (ym > 0U) ? ym : 1023U;
        }
    } else if (s_t9_addr != 0U) {
        uint8_t rng[4];
        if (mxt_read_reg((uint16_t)(s_t9_addr + 18U), rng, 4U) == 0) {
            uint16_t xm = (uint16_t)rng[0] | ((uint16_t)rng[1] << 8);
            uint16_t ym = (uint16_t)rng[2] | ((uint16_t)rng[3] << 8);
            s_x_max = (xm > 0U) ? xm : 1023U;
            s_y_max = (ym > 0U) ? ym : 1023U;
        }
    }

    /* Drain any power-on / reset status messages from T5 so CHG/ releases */
    uint8_t dummy[16];
    uint8_t rlen = (s_t5_size >= 7U && s_t5_size <= sizeof(dummy)) ? s_t5_size : 8U;
    for (uint8_t k = 0U; k < 16U && ac320007_hw_touch_irq_asserted(); ++k) {
        if (mxt_read_reg(s_t5_addr, dummy, rlen) != 0 || dummy[0] == 0xFFU) {
            break;
        }
    }

    return 0;
}

int maxtouch_poll(maxtouch_point_t *point)
{
    uint8_t msg[16];
    uint8_t read_len = (s_t5_size >= 7U && s_t5_size <= sizeof(msg)) ? s_t5_size : 8U;
    int got_touch = 0;

    if (point == 0 || s_t5_addr == 0U) {
        return -1;
    }

    /* Only read I2C while maXTouch asserts CHG/ (GPIO_7 active low) */
    if (!ac320007_hw_touch_irq_asserted()) {
        return 0;
    }

    /* Drain up to 8 queued T5 reports so LVGL always gets the freshest finger state */
    for (uint8_t iter = 0U; iter < 8U && ac320007_hw_touch_irq_asserted(); ++iter) {
        if (mxt_read_reg(s_t5_addr, msg, read_len) != 0) {
            return (got_touch != 0) ? 1 : -2;
        }

        uint8_t rid = msg[0];
        if (rid == 0xFFU || rid == 0x00U) {
            break;
        }

        /* T100 Multiple Touch Touchscreen: first 2 report IDs are auxiliary, fingers start at min+2 */
        if (s_t100_rid_min != 0U &&
            rid >= (uint8_t)(s_t100_rid_min + 2U) &&
            rid <= s_t100_rid_max) {
            uint8_t  status = msg[1];
            uint16_t raw_x  = (uint16_t)msg[2] | ((uint16_t)msg[3] << 8);
            uint16_t raw_y  = (uint16_t)msg[4] | ((uint16_t)msg[5] << 8);
            uint8_t  finger = (uint8_t)(rid - (s_t100_rid_min + 2U));

            if (finger == 0U) {
                point->id      = 0U;
                point->x       = scale_coord(raw_x, s_x_max, AC320007_LCD_WIDTH);
                point->y       = scale_coord(raw_y, s_y_max, AC320007_LCD_HEIGHT);
                point->pressed = ((status & 0x80U) != 0U) ? 1U : 0U;
                got_touch      = 1;
            }
        } else if (s_t9_rid_min != 0U && rid >= s_t9_rid_min && rid <= s_t9_rid_max) {
            uint8_t  status = msg[1];
            uint16_t raw_x  = (uint16_t)((msg[2] << 4) | ((msg[4] >> 4) & 0x0FU));
            uint16_t raw_y  = (uint16_t)((msg[3] << 4) | (msg[4] & 0x0FU));
            if (s_y_max < 1024U) {
                raw_y >>= 2;
            }
            uint8_t finger = (uint8_t)(rid - s_t9_rid_min);
            if (finger == 0U) {
                point->id      = 0U;
                point->x       = scale_coord(raw_x, s_x_max, AC320007_LCD_WIDTH);
                point->y       = scale_coord(raw_y, s_y_max, AC320007_LCD_HEIGHT);
                point->pressed = ((status & 0x80U) != 0U) ? 1U : 0U;
                got_touch      = 1;
            }
        }
    }

    return got_touch;
}