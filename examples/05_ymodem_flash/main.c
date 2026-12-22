#include "bsp.h"
#include "spi_flash.h"
#include "ymodem.h"

#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RAM_BUF_SIZE    (32u * 1024u)
#define BLOCK_64K_SIZE  (64u * 1024u)

static mss_uart_instance_t *g_uart = NULL;
static uint8_t g_ram_buf[RAM_BUF_SIZE];

typedef struct {
    bool     to_flash;
    uint32_t base_addr;
    uint32_t next_erase_addr;
    bool     flash_ready;
} transfer_ctx_t;

static void uart_printf(const char *fmt, ...)
{
    char buf[192];
    va_list args;
    va_start(args, fmt);
    int n = vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    if (n > 0) {
        size_t len = (n < (int)sizeof(buf)) ? (size_t)n : (sizeof(buf) - 1u);
        MSS_UART_polled_tx(g_uart, (const uint8_t *)buf, (uint32_t)len);
    }
}

static void readline(char *line, size_t max_len)
{
    size_t idx = 0u;
    uint8_t ch = 0u;

    while (1) {
        if (MSS_UART_get_rx(g_uart, &ch, 1u) == 0u) {
            continue;
        }
        if (ch == '\r' || ch == '\n') {
            uart_printf("\r\n");
            line[idx] = '\0';
            return;
        } else if ((ch == '\b' || ch == 0x7Fu) && idx > 0u) {
            idx--;
            uart_printf("\b \b");
        } else if (ch >= 0x20u && ch <= 0x7Eu && (idx + 1u) < max_len) {
            line[idx++] = (char)ch;
            MSS_UART_polled_tx(g_uart, &ch, 1u);
        }
    }
}

static bool on_ymodem_header(const char *filename, uint32_t file_size, void *ctx_ptr)
{
    (void)filename;
    transfer_ctx_t *ctx = (transfer_ctx_t *)ctx_ptr;

    if (ctx->to_flash) {
        if (!ctx->flash_ready) {
            return false;
        }
        spi_flash_info_t info;
        spi_flash_get_info(&info);
        if (info.total_bytes > 0u && (ctx->base_addr + file_size) > info.total_bytes) {
            return false; /* Exceeds flash capacity */
        }
        ctx->next_erase_addr = ctx->base_addr & ~(BLOCK_64K_SIZE - 1u);
    } else {
        if (file_size > RAM_BUF_SIZE) {
            return false; /* Exceeds eSRAM buffer */
        }
    }
    return true;
}

static bool on_ymodem_data(uint32_t offset, const uint8_t *data, size_t len, void *ctx_ptr)
{
    transfer_ctx_t *ctx = (transfer_ctx_t *)ctx_ptr;

    if (ctx->to_flash) {
        uint32_t write_addr = ctx->base_addr + offset;
        uint32_t end_addr   = write_addr + (uint32_t)len;

        /* Erase 64KB blocks on-the-fly before writing into them */
        while (end_addr > ctx->next_erase_addr) {
            spi_flash_sector_erase_4k(ctx->next_erase_addr);
            ctx->next_erase_addr += BLOCK_64K_SIZE;
        }

        spi_flash_write(write_addr, data, len);
        bsp_led_toggle(0);
    } else {
        memcpy(&g_ram_buf[offset], data, len);
        bsp_led_toggle(0);
    }
    return true;
}

static void start_transfer(bool to_flash, uint32_t base_addr, bool flash_ready)
{
    transfer_ctx_t ctx = {
        .to_flash        = to_flash,
        .base_addr       = base_addr,
        .next_erase_addr = base_addr,
        .flash_ready     = flash_ready
    };
    ymodem_session_t session;

    uart_printf("Ready for YMODEM transfer to %s (0x%06lX)...\r\n",
                to_flash ? "SPI Flash" : "eSRAM",
                (unsigned long)base_addr);
    uart_printf("Start 'Send -> YMODEM' in your terminal (Ctrl+X twice to cancel).\r\n");

    ymodem_status_t st = ymodem_receive(g_uart, on_ymodem_header, on_ymodem_data, &ctx, &session);

    /* Small delay so host terminal closes its YMODEM progress dialog cleanly */
    for (volatile uint32_t d = 0u; d < 2000000u; d++) {
        __NOP();
    }

    if (st == YMODEM_OK) {
        bsp_led_set(0, 1u);
        uart_printf("\r\nSUCCESS: Received '%s' (%lu bytes)\r\n",
                    session.filename, (unsigned long)session.bytes_received);

        /* Dump first 32 bytes to verify */
        uint8_t preview[32] = { 0u };
        size_t show = session.bytes_received < 32u ? session.bytes_received : 32u;
        if (to_flash) {
            spi_flash_read(base_addr, preview, show);
        } else {
            memcpy(preview, g_ram_buf, show);
        }
        uart_printf("First %u bytes: ", (unsigned)show);
        for (size_t i = 0u; i < show; i++) {
            uart_printf("%02X ", preview[i]);
        }
        uart_printf("\r\n");
    } else {
        bsp_led_set(0, 0u);
        uart_printf("\r\nERROR: YMODEM failed (code=%d)\r\n", (int)st);
    }
}

int main(void)
{
    bsp_init();
    g_uart = bsp_get_debug_uart();

    bool flash_ok = spi_flash_init(bsp_get_flash_spi(), bsp_get_flash_ss());
    bsp_led_set(0, flash_ok ? 1u : 0u);

    uart_printf("\r\n========================================\r\n");
    uart_printf(" SmartFusion2 YMODEM File Loader\r\n");
    uart_printf("========================================\r\n");
    if (flash_ok) {
        spi_flash_info_t info;
        spi_flash_get_info(&info);
        uart_printf("Flash detected: %s %s (%lu MB)\r\n",
                    info.vendor_name, info.part_name,
                    (unsigned long)(info.total_bytes / (1024u * 1024u)));
    }
    uart_printf("Commands:\r\n");
    uart_printf("  rxflash [hex_addr]  - Receive file via YMODEM into SPI flash (default 0x0)\r\n");
    uart_printf("  rxram               - Receive file via YMODEM into 32KB eSRAM buffer\r\n");

    char line[64];
    while (1) {
        uart_printf("\r\nymodem> ");
        readline(line, sizeof(line));

        char *cmd = strtok(line, " \t");
        if (!cmd) continue;

        if (strcmp(cmd, "rxflash") == 0) {
            char *a_str = strtok(NULL, " \t");
            uint32_t addr = a_str ? (uint32_t)strtoul(a_str, NULL, 16) : 0x000000u;
            start_transfer(true, addr, flash_ok);
        } else if (strcmp(cmd, "rxram") == 0) {
            start_transfer(false, 0x000000u, flash_ok);
        } else {
            uart_printf("Unknown command. Use 'rxflash [hex_addr]' or 'rxram'.\r\n");
        }
    }

    return 0;
}
