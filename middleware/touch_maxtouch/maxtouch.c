#include "maxtouch.h"
#include "ac320007_config.h"

/* maXTouch T100 CFG1 (offset 1) bit definitions */
#define MXT_T100_CFG_SWITCHXY   (1U << 5)
#define MXT_T100_CFG_INVERTY    (1U << 6)
#define MXT_T100_CFG_INVERTX    (1U << 7)

static uint8_t  s_addr         = AC320007_TOUCH_I2C_ADDR;
static uint16_t s_t5_addr      = 0U;
static uint8_t  s_t5_size      = 0U;

static uint16_t s_t100_addr    = 0U;
static uint8_t  s_t100_rid_min = 0U;
static uint8_t  s_t100_rid_max = 0U;
static uint8_t  s_t100_cfg1    = 0U;

static uint16_t s_t9_addr      = 0U;
static uint8_t  s_t9_rid_min   = 0U;
static uint8_t  s_t9_rid_max   = 0U;

/* Raw output maxima reported on the wire in T5 messages */
static uint16_t s_x_max        = 479U;
static uint16_t s_y_max        = 319U;
static uint16_t s_last_raw_x   = 0U;
static uint16_t s_last_raw_y   = 0U;

/* Transform mask mapping maXTouch sensor output -> 320x480 portrait LCD */
static uint8_t  s_orient       = AC320007_TOUCH_DEFAULT_ORIENT;
static uint8_t  s_orient_fixed = 0U;
static uint8_t  s_poll_div     = 0U;

static int mxt_read_reg(uint16_t reg, uint8_t *buf, uint16_t len)
{
    uint8_t addr_le[2] = { (uint8_t)(reg & 0xFFU), (uint8_t)(reg >> 8) };
    return ac320007_hw_i2c_write_read(s_addr, addr_le, 2U, buf, len);
}

static uint16_t scale_coord(uint16_t raw, uint16_t max_raw, uint16_t target_size)
{
    if (max_raw == 0U || target_size <= 1U) {
        return (raw < target_size) ? raw : (uint16_t)(target_size - 1U);
    }
    if (raw > max_raw) {
        raw = max_raw;
    }
    return (uint16_t)(((uint32_t)raw * (uint32_t)(target_size - 1U)) / (uint32_t)max_raw);
}

static void map_raw_to_display(uint16_t raw_x, uint16_t raw_y, uint16_t *out_x, uint16_t *out_y)
{
    uint16_t px;
    uint16_t py;

    s_last_raw_x = raw_x;
    s_last_raw_y = raw_y;

    /* Dynamic safety check: if an unswapped coordinate exceeds 319, sensor X is clearly the 480-px axis */
    if (!s_orient_fixed && (raw_x > 330U) && (s_x_max < 400U)) {
        s_x_max = 479U;
        s_y_max = 319U;
        s_orient |= MAXTOUCH_ORIENT_SWAP_XY;
    }

    if ((s_orient & MAXTOUCH_ORIENT_SWAP_XY) != 0U) {
        px = scale_coord(raw_y, s_y_max, AC320007_LCD_WIDTH);
        py = scale_coord(raw_x, s_x_max, AC320007_LCD_HEIGHT);
    } else {
        px = scale_coord(raw_x, s_x_max, AC320007_LCD_WIDTH);
        py = scale_coord(raw_y, s_y_max, AC320007_LCD_HEIGHT);
    }

    if ((s_orient & MAXTOUCH_ORIENT_INVERT_X) != 0U) {
        px = (uint16_t)((AC320007_LCD_WIDTH - 1U) - px);
    }
    if ((s_orient & MAXTOUCH_ORIENT_INVERT_Y) != 0U) {
        py = (uint16_t)((AC320007_LCD_HEIGHT - 1U) - py);
    }

    *out_x = px;
    *out_y = py;
}

void maxtouch_set_orientation(uint8_t flags)
{
    s_orient       = (uint8_t)(flags & 0x07U);
    s_orient_fixed = 1U;
}

uint8_t maxtouch_get_orientation(void)
{
    return s_orient;
}

void maxtouch_get_diag(maxtouch_diag_t *diag)
{
    if (diag == 0) {
        return;
    }
    diag->raw_x        = s_last_raw_x;
    diag->raw_y        = s_last_raw_y;
    diag->x_max        = s_x_max;
    diag->y_max        = s_y_max;
    diag->t100_cfg1    = s_t100_cfg1;
    diag->orient_flags = s_orient;
}

int maxtouch_init(uint8_t i2c_addr)
{
    uint8_t info[7];
    uint8_t next_rid = 1U;

    s_t5_addr      = 0U;
    s_t5_size      = 0U;
    s_t100_addr    = 0U;
    s_t100_rid_min = s_t100_rid_max = 0U;
    s_t100_cfg1    = 0U;
    s_t9_addr      = 0U;
    s_t9_rid_min   = s_t9_rid_max   = 0U;

    if (i2c_addr != 0U) {
        s_addr = i2c_addr;
    }

    /* Allow maXTouch controller time to finish power-on self-calibration after LCD reset */
    ac320007_hw_delay_ms(40U);

    if (mxt_read_reg(0x0000U, info, sizeof(info)) != 0) {
        /* Try alternate maXTouch I2C address 0x4B if 0x4A NACKed */
        s_addr = (s_addr == 0x4AU) ? 0x4BU : 0x4AU;
        if (mxt_read_reg(0x0000U, info, sizeof(info)) != 0) {
            return -1;
        }
    }

    uint8_t  num_objs   = info[6];
    uint16_t table_addr = 0x0007U;

    if (num_objs == 0U || num_objs > 64U) {
        return -2;
    }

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

    /*
     * Query T100 CFG1 (offset 1), XRANGE (offset 13), and YRANGE (offset 24).
     * IMPORTANT per Microchip maXTouch T100 datasheet & Linux atmel_mxt_ts driver:
     *   - Bit 5 (0x20) of CFG1 is SWITCHXY (NOT bit 7!).
     *   - When SWITCHXY (bit 5) is set inside the maXTouch chip's NVM config (as on AC320007
     *     which ships pre-configured for 480x320 landscape), the chip ALREADY swaps X and Y
     *     before placing coordinates into T5! Therefore:
     *       reported raw_x spans 0 .. YRANGE (479)
     *       reported raw_y spans 0 .. XRANGE (319)
     */
    if (s_t100_addr != 0U) {
        uint8_t xr[2] = { 0U, 0U };
        uint8_t yr[2] = { 0U, 0U };

        (void)mxt_read_reg((uint16_t)(s_t100_addr + 1U), &s_t100_cfg1, 1U);
        if (mxt_read_reg((uint16_t)(s_t100_addr + 13U), xr, 2U) == 0 &&
            mxt_read_reg((uint16_t)(s_t100_addr + 24U), yr, 2U) == 0) {
            uint16_t range_x = (uint16_t)xr[0] | ((uint16_t)xr[1] << 8);
            uint16_t range_y = (uint16_t)yr[0] | ((uint16_t)yr[1] << 8);
            if (range_x == 0U) { range_x = 1023U; }
            if (range_y == 0U) { range_y = 1023U; }

            if ((s_t100_cfg1 & MXT_T100_CFG_SWITCHXY) != 0U) {
                /* Chip swaps internally: wire X has range_y, wire Y has range_x */
                s_x_max = range_y;
                s_y_max = range_x;
            } else {
                s_x_max = range_x;
                s_y_max = range_y;
            }

            if (!s_orient_fixed) {
                if (s_x_max > s_y_max) {
                    /* Sensor outputs 480x320 landscape -> rotate into 320x480 portrait */
                    s_orient = AC320007_TOUCH_DEFAULT_ORIENT | MAXTOUCH_ORIENT_SWAP_XY;
                } else {
                    /* Sensor already outputs 320x480 portrait */
                    s_orient = 0U;
                }
            }
        }
    } else if (s_t9_addr != 0U) {
        uint8_t t9_orient = 0U;
        uint8_t rng[4];
        (void)mxt_read_reg((uint16_t)(s_t9_addr + 9U), &t9_orient, 1U);
        if (mxt_read_reg((uint16_t)(s_t9_addr + 18U), rng, 4U) == 0) {
            uint16_t range_x = (uint16_t)rng[0] | ((uint16_t)rng[1] << 8);
            uint16_t range_y = (uint16_t)rng[2] | ((uint16_t)rng[3] << 8);
            if (range_x == 0U) { range_x = 1023U; }
            if (range_y == 0U) { range_y = 1023U; }

            if ((t9_orient & 0x01U) != 0U) {
                s_x_max = range_y;
                s_y_max = range_x;
            } else {
                s_x_max = range_x;
                s_y_max = range_y;
            }

            if (!s_orient_fixed && (s_x_max > s_y_max)) {
                s_orient = AC320007_TOUCH_DEFAULT_ORIENT | MAXTOUCH_ORIENT_SWAP_XY;
            }
        }
    }

    /* Drain all pending boot/reset messages from T5 until report ID == 0xFF */
    uint8_t dummy[16];
    uint8_t rlen = (s_t5_size >= 6U && s_t5_size <= sizeof(dummy)) ? (uint8_t)(s_t5_size - 1U) : 8U;
    if (rlen < 6U) {
        rlen = 6U;
    }
    for (uint8_t k = 0U; k < 32U; ++k) {
        if (mxt_read_reg(s_t5_addr, dummy, rlen) != 0) {
            break;
        }
        if (dummy[0] == 0xFFU || dummy[0] == 0x00U) {
            break;
        }
    }

    return 0;
}

int maxtouch_poll(maxtouch_point_t *point)
{
    uint8_t msg[16];
    uint8_t read_len = (s_t5_size >= 7U && s_t5_size <= sizeof(msg)) ? (uint8_t)(s_t5_size - 1U) : 8U;
    int got_touch = 0;

    if (point == 0) {
        return -1;
    }

    if (s_t5_addr == 0U) {
        if (maxtouch_init(s_addr) != 0) {
            return -1;
        }
    }

    s_poll_div++;
    if (!ac320007_hw_touch_irq_asserted() && ((s_poll_div & 0x03U) != 0U)) {
        return 0;
    }

    for (uint8_t iter = 0U; iter < 16U; ++iter) {
        if (mxt_read_reg(s_t5_addr, msg, read_len) != 0) {
            return (got_touch != 0) ? 1 : -2;
        }

        uint8_t rid = msg[0];
        if (rid == 0xFFU || rid == 0x00U) {
            break;
        }

        /* T100 Multiple Touch Touchscreen: first 2 report IDs are screen/aux, fingers start at min+2 */
        if (s_t100_rid_min != 0U &&
            rid >= (uint8_t)(s_t100_rid_min + 2U) &&
            rid <= s_t100_rid_max) {
            uint8_t  status = msg[1];
            uint8_t  evt    = (uint8_t)(status & 0x0FU);
            uint16_t raw_x  = (uint16_t)msg[2] | ((uint16_t)msg[3] << 8);
            uint16_t raw_y  = (uint16_t)msg[4] | ((uint16_t)msg[5] << 8);
            uint8_t  finger = (uint8_t)(rid - (s_t100_rid_min + 2U));

            if (finger == 0U) {
                uint8_t is_down = ((status & 0x80U) != 0U) && (evt != 5U) && (evt != 6U);
                point->id      = 0U;
                map_raw_to_display(raw_x, raw_y, &point->x, &point->y);
                point->pressed = is_down ? 1U : 0U;
                got_touch      = 1;
            }
        } else if (s_t9_rid_min != 0U && rid >= s_t9_rid_min && rid <= s_t9_rid_max) {
            uint8_t  status = msg[1];
            uint16_t raw_x  = (uint16_t)(((uint16_t)msg[2] << 4) | ((msg[4] >> 4) & 0x0FU));
            uint16_t raw_y  = (uint16_t)(((uint16_t)msg[3] << 4) | (msg[4] & 0x0FU));
            if (s_x_max < 1024U) {
                raw_x >>= 2;
            }
            if (s_y_max < 1024U) {
                raw_y >>= 2;
            }
            uint8_t finger = (uint8_t)(rid - s_t9_rid_min);
            if (finger == 0U) {
                uint8_t is_down = ((status & 0x80U) != 0U) && ((status & 0x20U) == 0U);
                point->id      = 0U;
                map_raw_to_display(raw_x, raw_y, &point->x, &point->y);
                point->pressed = is_down ? 1U : 0U;
                got_touch      = 1;
            }
        }

        if (!ac320007_hw_touch_irq_asserted()) {
            break;
        }
    }

    return got_touch;
}
