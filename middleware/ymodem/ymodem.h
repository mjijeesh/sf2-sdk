#ifndef YMODEM_H
#define YMODEM_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "mss_uart.h"

#define YMODEM_MAX_FILENAME     64u

typedef enum {
    YMODEM_OK = 0,
    YMODEM_ERR_TIMEOUT,
    YMODEM_ERR_CANCELLED,
    YMODEM_ERR_SYNC,
    YMODEM_ERR_CRC,
    YMODEM_ERR_CALLBACK
} ymodem_status_t;

typedef struct {
    char     filename[YMODEM_MAX_FILENAME];
    uint32_t file_size;
    uint32_t bytes_received;
} ymodem_session_t;

/* Callback invoked when header packet arrives (return false to abort transfer) */
typedef bool (*ymodem_header_cb_t)(const char *filename, uint32_t file_size, void *ctx);

/* Callback invoked for each received data chunk (trimmed to exact file_size) */
typedef bool (*ymodem_data_cb_t)(uint32_t offset, const uint8_t *data, size_t len, void *ctx);

ymodem_status_t ymodem_receive(
    mss_uart_instance_t *uart,
    ymodem_header_cb_t   on_header,
    ymodem_data_cb_t     on_data,
    void                *ctx,
    ymodem_session_t    *out_session
);

#endif /* YMODEM_H */
