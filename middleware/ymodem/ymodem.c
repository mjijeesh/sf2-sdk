#include "ymodem.h"
#include "m2sxxx.h"
#include "system_m2sxxx.h"
#include <stdlib.h>
#include <string.h>


/* YMODEM Control Characters */
#define YM_SOH      0x01u   /* 128-byte data packet */
#define YM_STX      0x02u   /* 1024-byte data packet */
#define YM_EOT      0x04u   /* End of Transmission */
#define YM_ACK      0x06u   /* Acknowledge */
#define YM_NAK      0x15u   /* Negative Acknowledge */
#define YM_CAN      0x18u   /* Cancel Transfer */
#define YM_CRC16    0x43u   /* 'C' - Request CRC-16 mode */

#define YM_PKT_128  128u
#define YM_PKT_1K   1024u
#define YM_MAX_ERR  10u

/* Approximate 1-second loop timeout based on SystemCoreClock */
static bool uart_rx_byte_timeout(mss_uart_instance_t *uart, uint8_t *out, uint32_t timeout_ms)
{
    uint32_t loops_per_ms = (SystemCoreClock / 10000u);
    if (loops_per_ms == 0u) {
        loops_per_ms = 1000u;
    }
    uint32_t remaining = timeout_ms * loops_per_ms;

    while (remaining > 0u) {
        if (MSS_UART_get_rx(uart, out, 1u) > 0u) {
            return true;
        }
        remaining--;
    }
    return false;
}

static void uart_tx_byte(mss_uart_instance_t *uart, uint8_t b)
{
    MSS_UART_polled_tx(uart, &b, 1u);
}

static void uart_flush_rx(mss_uart_instance_t *uart)
{
    uint8_t dump[32];
    while (MSS_UART_get_rx(uart, dump, sizeof(dump)) > 0u) {
        /* Drain pending bytes */
    }
}

static void ymodem_abort(mss_uart_instance_t *uart)
{
    uart_tx_byte(uart, YM_CAN);
    uart_tx_byte(uart, YM_CAN);
    uart_tx_byte(uart, YM_CAN);
}

static uint16_t crc16_ccitt(const uint8_t *data, size_t len)
{
    uint16_t crc = 0u;
    for (size_t i = 0u; i < len; i++) {
        crc ^= ((uint16_t)data[i] << 8);
        for (uint8_t bit = 0u; bit < 8u; bit++) {
            if ((crc & 0x8000u) != 0u) {
                crc = (uint16_t)((crc << 1) ^ 0x1021u);
            } else {
                crc = (uint16_t)(crc << 1);
            }
        }
    }
    return crc;
}

/* Receive one packet: returns packet data length (128 or 1024), 0 on EOT, or -1 on error */
static int receive_packet(
    mss_uart_instance_t *uart,
    uint8_t             *buf,
    uint8_t             *seq_out,
    uint32_t             timeout_ms
)
{
    uint8_t hdr = 0u;
    if (!uart_rx_byte_timeout(uart, &hdr, timeout_ms)) {
        return -1; /* Timeout */
    }

    if (hdr == YM_EOT) {
        return 0;
    }
    if (hdr == YM_CAN) {
        uint8_t second_can = 0u;
        if (uart_rx_byte_timeout(uart, &second_can, 200u) && second_can == YM_CAN) {
            return -2; /* Remote cancelled */
        }
        return -1;
    }

    size_t pkt_len = 0u;
    if (hdr == YM_SOH) {
        pkt_len = YM_PKT_128;
    } else if (hdr == YM_STX) {
        pkt_len = YM_PKT_1K;
    } else {
        return -1;
    }

    uint8_t seq = 0u, seq_inv = 0u;
    if (!uart_rx_byte_timeout(uart, &seq, 500u) ||
        !uart_rx_byte_timeout(uart, &seq_inv, 500u)) {
        return -1;
    }

    if ((uint8_t)(seq ^ seq_inv) != 0xFFu) {
        return -1;
    }

    for (size_t i = 0u; i < pkt_len; i++) {
        if (!uart_rx_byte_timeout(uart, &buf[i], 500u)) {
            return -1;
        }
    }

    uint8_t crc_hi = 0u, crc_lo = 0u;
    if (!uart_rx_byte_timeout(uart, &crc_hi, 500u) ||
        !uart_rx_byte_timeout(uart, &crc_lo, 500u)) {
        return -1;
    }

    uint16_t rx_crc   = ((uint16_t)crc_hi << 8) | (uint16_t)crc_lo;
    uint16_t calc_crc = crc16_ccitt(buf, pkt_len);
    if (rx_crc != calc_crc) {
        return -3; /* CRC mismatch */
    }

    *seq_out = seq;
    return (int)pkt_len;
}

ymodem_status_t ymodem_receive(
    mss_uart_instance_t *uart,
    ymodem_header_cb_t   on_header,
    ymodem_data_cb_t     on_data,
    void                *ctx,
    ymodem_session_t    *out_session
)
{
    uint8_t pkt_buf[YM_PKT_1K];
    ymodem_session_t session;
    memset(&session, 0, sizeof(session));

    uint8_t expected_seq = 0u;
    uint8_t errors = 0u;
    bool got_header = false;
    bool eot_pending = false;

    uart_flush_rx(uart);

    while (1) {
        /* Poll host with 'C' until first packet arrives */
        if (!got_header && expected_seq == 0u) {
            uart_tx_byte(uart, YM_CRC16);
        }

        uint8_t seq = 0u;
        int res = receive_packet(uart, pkt_buf, &seq, 1500u);

        if (res == -2) {
            return YMODEM_ERR_CANCELLED;
        }

        if (res < 0) {
            errors++;
            if (errors > YM_MAX_ERR * 3u) {
                ymodem_abort(uart);
                return (res == -3) ? YMODEM_ERR_CRC : YMODEM_ERR_TIMEOUT;
            }
            if (got_header) {
                uart_tx_byte(uart, YM_NAK);
            }
            continue;
        }

        errors = 0u;

        /* Handle End-Of-Transmission (YMODEM sends EOT twice: NAK first, ACK second) */
        if (res == 0) {
            if (!eot_pending) {
                eot_pending = true;
                uart_tx_byte(uart, YM_NAK);
            } else {
                eot_pending = false;
                got_header = false;
                expected_seq = 0u;
                uart_tx_byte(uart, YM_ACK);
                /* Request batch termination block (empty header) */
                uart_tx_byte(uart, YM_CRC16);
            }
            continue;
        }

        /* Packet 0: File Header or Batch End */
        if (!got_header && seq == 0u) {
            if (pkt_buf[0] == 0x00u) {
                /* Empty filename signals end of YMODEM batch session */
                uart_tx_byte(uart, YM_ACK);
                if (out_session != NULL) {
                    *out_session = session;
                }
                return YMODEM_OK;
            }

            /* Parse null-terminated filename and ASCII decimal size */
            strncpy(session.filename, (const char *)pkt_buf, YMODEM_MAX_FILENAME - 1u);
            session.filename[YMODEM_MAX_FILENAME - 1u] = '\0';

            const char *size_str = (const char *)&pkt_buf[strlen((const char *)pkt_buf) + 1u];
            session.file_size = (uint32_t)strtoul(size_str, NULL, 10);
            session.bytes_received = 0u;

            if (on_header != NULL && !on_header(session.filename, session.file_size, ctx)) {
                ymodem_abort(uart);
                return YMODEM_ERR_CALLBACK;
            }

            got_header = true;
            expected_seq = 1u;
            uart_tx_byte(uart, YM_ACK);
            uart_tx_byte(uart, YM_CRC16);
            continue;
        }

        /* Data Packets (seq 1..255 wrapping) */
        if (got_header) {
            if (seq == expected_seq) {
                size_t valid_len = (size_t)res;
                if (session.file_size > 0u) {
                    uint32_t rem = session.file_size - session.bytes_received;
                    if (valid_len > rem) {
                        valid_len = (size_t)rem; /* Trim trailing 0x1A CPM padding */
                    }
                }

                if (valid_len > 0u && on_data != NULL) {
                    if (!on_data(session.bytes_received, pkt_buf, valid_len, ctx)) {
                        ymodem_abort(uart);
                        return YMODEM_ERR_CALLBACK;
                    }
                }

                session.bytes_received += (uint32_t)valid_len;
                expected_seq = (uint8_t)(expected_seq + 1u);
                uart_tx_byte(uart, YM_ACK);
            } else if (seq == (uint8_t)(expected_seq - 1u)) {
                /* Duplicate packet: re-ACK */
                uart_tx_byte(uart, YM_ACK);
            } else {
                ymodem_abort(uart);
                return YMODEM_ERR_SYNC;
            }
        }
    }
}
