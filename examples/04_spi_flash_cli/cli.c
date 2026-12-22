#include "cli.h"
#include "bsp.h"
#include "spi_flash.h"

#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CLI_LINE_MAX 128u
#define CLI_DUMP_MAX 256u

extern volatile uint8_t  g_last_mfr;
extern volatile uint8_t  g_last_type;
extern volatile uint8_t  g_last_cap;
extern volatile uint8_t  g_last_status;
extern volatile bool     g_last_verify_ok;

static mss_uart_instance_t *s_uart = NULL;
static char   s_line[CLI_LINE_MAX];
static size_t s_len = 0u;

static void uart_puts(const char *s)
{
    MSS_UART_polled_tx(s_uart, (const uint8_t *)s, (uint32_t)strlen(s));
}

static void uart_printf(const char *fmt, ...)
{
    char buf[192];
    va_list args;
    va_start(args, fmt);
    int n = vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    if (n > 0) {
        size_t len = (n < (int)sizeof(buf)) ? (size_t)n : (sizeof(buf) - 1u);
        MSS_UART_polled_tx(s_uart, (const uint8_t *)buf, (uint32_t)len);
    }
}

static void dump_hex_ascii(uint32_t addr, const uint8_t *buf, size_t len)
{
    for (size_t i = 0u; i < len; i += 16u) {
        uart_printf("0x%06lX: ", (unsigned long)(addr + i));
        for (size_t j = 0u; j < 16u; j++) {
            if ((i + j) < len) {
                uart_printf("%02X ", buf[i + j]);
            } else {
                uart_puts("   ");
            }
        }
        uart_puts(" |");
        for (size_t j = 0u; j < 16u && (i + j) < len; j++) {
            uint8_t c = buf[i + j];
            uart_printf("%c", (c >= 0x20u && c <= 0x7Eu) ? (char)c : '.');
        }
        uart_puts("|\r\n");
    }
}

void cli_init(void)
{
    s_uart = bsp_get_debug_uart();
    uart_puts("\r\nM2S Generic SPI Flash CLI ready (type 'help')\r\n");
}

void cli_exec(const char *line)
{
    char copy[CLI_LINE_MAX];
    strncpy(copy, line, sizeof(copy) - 1u);
    copy[sizeof(copy) - 1u] = '\0';

    char *cmd = strtok(copy, " \t");
    if (!cmd) {
        return;
    }

    if (strcmp(cmd, "help") == 0) {
        uart_puts(
            "Commands:\r\n"
            "  help                        Show commands\r\n"
            "  id | info                   Show detected flash vendor, part & capacity\r\n"
            "  status                      Read status register (SR)\r\n"
            "  unlock                      Global block-protection unlock\r\n"
            "  read <hex_addr> [len]       Hex + ASCII dump (1..256 bytes, default 64)\r\n"
            "  write <hex_addr> <text>     Program ASCII string (incl. null terminator)\r\n"
            "  hexwrite <hex_addr> <b...>  Program raw hex bytes (e.g. hexwrite 0 DE AD BE EF)\r\n"
            "  erase <hex_addr>            Erase sector/block containing addr\r\n"
            "  chiperase                   Erase entire flash chip\r\n"
            "  test [hex_addr]             Erase, write 256B pattern & verify (default 0x0)\r\n"
        );
    } else if (strcmp(cmd, "id") == 0 || strcmp(cmd, "info") == 0) {
        spi_flash_info_t info;
        spi_flash_get_info(&info);
        uint8_t sr = spi_flash_read_status();

        g_last_mfr    = info.mfr_id;
        g_last_type   = info.mem_type;
        g_last_cap    = info.capacity_id;
        g_last_status = sr;

        uart_printf("vendor=%s part=%s jedec=0x%02X:0x%02X:0x%02X size=%luMB sr=0x%02X\r\n",
                    info.vendor_name,
                    info.part_name,
                    info.mfr_id,
                    info.mem_type,
                    info.capacity_id,
                    (unsigned long)(info.total_bytes / (1024u * 1024u)),
                    sr);
    } else if (strcmp(cmd, "status") == 0) {
        uint8_t sr = spi_flash_read_status();
        g_last_status = sr;
        uart_printf("sr=0x%02X\r\n", sr);
    } else if (strcmp(cmd, "unlock") == 0) {
        spi_flash_unlock_all();
        uint8_t sr = spi_flash_read_status();
        g_last_status = sr;
        uart_printf("unlocked (sr=0x%02X)\r\n", sr);
    } else if (strcmp(cmd, "read") == 0) {
        char *a_str = strtok(NULL, " \t");
        char *n_str = strtok(NULL, " \t");
        if (!a_str) {
            uart_puts("usage: read <hex_addr> [len]\r\n");
            return;
        }
        uint32_t addr = (uint32_t)strtoul(a_str, NULL, 16);
        size_t len    = n_str ? (size_t)strtoul(n_str, NULL, 0) : 64u;
        if (len == 0u || len > CLI_DUMP_MAX) {
            uart_puts("len must be 1..256\r\n");
            return;
        }
        uint8_t buf[CLI_DUMP_MAX];
        spi_flash_read(addr, buf, len);
        dump_hex_ascii(addr, buf, len);
    } else if (strcmp(cmd, "write") == 0) {
        char *a_str   = strtok(NULL, " \t");
        char *payload = strtok(NULL, ""); /* Rest of line including spaces */
        if (!a_str || !payload) {
            uart_puts("usage: write <hex_addr> <text>\r\n");
            return;
        }
        uint32_t addr = (uint32_t)strtoul(a_str, NULL, 16);
        size_t len    = strlen(payload) + 1u;
        spi_flash_write(addr, (const uint8_t *)payload, len);
        uart_printf("wrote %u bytes @ 0x%06lX\r\n", (unsigned)len, (unsigned long)addr);
    } else if (strcmp(cmd, "hexwrite") == 0) {
        char *a_str = strtok(NULL, " \t");
        if (!a_str) {
            uart_puts("usage: hexwrite <hex_addr> <byte0> [byte1 ...]\r\n");
            return;
        }
        uint32_t addr = (uint32_t)strtoul(a_str, NULL, 16);
        uint8_t data[64];
        size_t count = 0u;
        char *tok = NULL;
        while ((tok = strtok(NULL, " \t")) != NULL && count < sizeof(data)) {
            data[count++] = (uint8_t)strtoul(tok, NULL, 16);
        }
        if (count == 0u) {
            uart_puts("no data bytes provided\r\n");
            return;
        }
        spi_flash_write(addr, data, count);
        uart_printf("wrote %u hex bytes @ 0x%06lX\r\n", (unsigned)count, (unsigned long)addr);
    } else if (strcmp(cmd, "erase") == 0) {
        char *a_str = strtok(NULL, " \t");
        if (!a_str) {
            uart_puts("usage: erase <hex_addr>\r\n");
            return;
        }
        uint32_t addr = (uint32_t)strtoul(a_str, NULL, 16);
        spi_flash_sector_erase_4k(addr);
        uart_printf("erased @ 0x%06lX\r\n", (unsigned long)addr);
    } else if (strcmp(cmd, "chiperase") == 0) {
        uart_puts("erasing full chip...\r\n");
        spi_flash_chip_erase();
        uart_puts("chip erase done\r\n");
    } else if (strcmp(cmd, "test") == 0) {
        char *a_str = strtok(NULL, " \t");
        uint32_t addr = a_str ? (uint32_t)strtoul(a_str, NULL, 16) : 0x000000u;
        uint8_t tx[256], rx[256];

        spi_flash_sector_erase_4k(addr);
        for (size_t i = 0u; i < sizeof(tx); i++) {
            tx[i] = (uint8_t)((i * 3u) ^ 0xA5u);
        }
        spi_flash_write(addr, tx, sizeof(tx));
        spi_flash_read(addr, rx, sizeof(rx));

        bool ok = (memcmp(tx, rx, sizeof(tx)) == 0);
        g_last_verify_ok = ok;
        bsp_led_set(0, ok ? 1u : 0u);
        uart_printf("test @ 0x%06lX: %s\r\n", (unsigned long)addr, ok ? "PASS" : "FAIL");
    } else {
        uart_puts("unknown command (type 'help')\r\n");
    }
}

void cli_poll(void)
{
    uint8_t rx[32];
    size_t n = MSS_UART_get_rx(s_uart, rx, sizeof(rx));
    for (size_t i = 0u; i < n; i++) {
        char ch = (char)rx[i];
        if (ch == '\r' || ch == '\n') {
            uart_puts("\r\n");
            s_line[s_len] = '\0';
            cli_exec(s_line);
            s_len = 0u;
            uart_puts("flash> ");
        } else if ((ch == '\b' || ch == 0x7F) && s_len > 0u) {
            s_len--;
            uart_puts("\b \b");
        } else if (ch >= 0x20 && ch <= 0x7E && (s_len + 1u) < sizeof(s_line)) {
            s_line[s_len++] = ch;
            MSS_UART_polled_tx(s_uart, (const uint8_t *)&ch, 1u);
        }
    }
}
