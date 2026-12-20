/*
 * SPDX-FileCopyrightText: 2026 Luis A. Ruiz
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     tests
 * @{
 *
 * @file
 * @brief       Manual test application for the DSI host peripheral driver
 *
 * @author      Luis A. Ruiz <luisan00@hotmail.com>
 *
 * @}
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "board.h"
#include "periph/dsi.h"
#include "periph/gpio.h"
#include "shell.h"
#include "ztimer.h"

/* reset pulse of the display panel and the wait before its first command,
 * the values of the nt35510 driver */
#define RESET_PULSE_MS      (20U)
#define RESET_WAIT_MS       (200U)

/* longest read and most parameters of a write */
#define BUF_SIZE            (16U)

/* virtual channel IDs are 2 bits wide */
#define CHANNEL_MAX         (3U)

/* arguments before the parameters of a write */
#define WRITE_ARGS          (4U)

static int _parse(const char *arg, unsigned long max, unsigned long *val)
{
    char *end;
    unsigned long res = strtoul(arg, &end, 0);

    if ((*arg == '\0') || (*end != '\0') || (res > max)) {
        printf("error: invalid value %s\n", arg);
        return -1;
    }
    *val = res;
    return 0;
}

static int _parse_host_channel(char **argv, dsi_t *host, uint8_t *channel)
{
    unsigned long val;

    if (_parse(argv[1], DSI_NUMOF - 1, &val) < 0) {
        return -1;
    }
    *host = DSI_DEV(val);
    if (_parse(argv[2], CHANNEL_MAX, &val) < 0) {
        return -1;
    }
    *channel = val;
    return 0;
}

static int cmd_init(int argc, char **argv)
{
    unsigned long val;

    if (argc != 2) {
        printf("usage: %s <host>\n", argv[0]);
        return 1;
    }
    if (_parse(argv[1], DSI_NUMOF - 1, &val) < 0) {
        return 1;
    }

    dsi_t host = DSI_DEV(val);

    dsi_acquire(host);
    int res = dsi_init(host);
    dsi_release(host);

    printf("dsi_init: %d\n", res);
    return (res < 0) ? 1 : 0;
}

SHELL_COMMAND(init, "Initialize a DSI host: init <host>", cmd_init);

static int cmd_read(int argc, char **argv)
{
    dsi_t host;
    uint8_t channel;
    unsigned long cmd;
    unsigned long len;
    uint8_t buf[BUF_SIZE];

    if (argc != 5) {
        printf("usage: %s <host> <channel> <cmd> <len, 1-%u>\n", argv[0],
               BUF_SIZE);
        return 1;
    }
    if ((_parse_host_channel(argv, &host, &channel) < 0) ||
        (_parse(argv[3], UINT8_MAX, &cmd) < 0) ||
        (_parse(argv[4], BUF_SIZE, &len) < 0)) {
        return 1;
    }
    if (len == 0) {
        puts("error: read at least one byte");
        return 1;
    }

    dsi_acquire(host);
    int res = dsi_dcs_read(host, channel, cmd, buf, len);
    dsi_release(host);

    if (res < 0) {
        printf("dsi_dcs_read: %d\n", res);
        return 1;
    }
    printf("dsi_dcs_read:");
    for (unsigned i = 0; i < len; i++) {
        printf(" 0x%02x", buf[i]);
    }
    puts("");
    return 0;
}

SHELL_COMMAND(read, "DCS read: read <host> <channel> <cmd> <len>", cmd_read);

static int cmd_write(int argc, char **argv)
{
    dsi_t host;
    uint8_t channel;
    unsigned long cmd;
    uint8_t params[BUF_SIZE];

    if ((argc < (int)WRITE_ARGS) || (argc > (int)(WRITE_ARGS + BUF_SIZE))) {
        printf("usage: %s <host> <channel> <cmd> [up to %u params]\n",
               argv[0], BUF_SIZE);
        return 1;
    }
    if ((_parse_host_channel(argv, &host, &channel) < 0) ||
        (_parse(argv[3], UINT8_MAX, &cmd) < 0)) {
        return 1;
    }

    size_t len = argc - WRITE_ARGS;
    for (size_t i = 0; i < len; i++) {
        unsigned long val;

        if (_parse(argv[WRITE_ARGS + i], UINT8_MAX, &val) < 0) {
            return 1;
        }
        params[i] = val;
    }

    dsi_acquire(host);
    int res = dsi_dcs_write(host, channel, cmd, params, len);
    dsi_release(host);

    printf("dsi_dcs_write: %d\n", res);
    return (res < 0) ? 1 : 0;
}

SHELL_COMMAND(write, "DCS write: write <host> <channel> <cmd> [params]",
              cmd_write);

int main(void)
{
    puts("Manual test for the DSI host peripheral driver\n"
         "Initialize a host, then send DCS reads and writes, see 'help'");

#ifdef LCD_RST_PIN
    /* the display panel of the board answers only after a reset pulse */
    gpio_init(LCD_RST_PIN, GPIO_OUT);
    gpio_clear(LCD_RST_PIN);
    ztimer_sleep(ZTIMER_MSEC, RESET_PULSE_MS);
    gpio_set(LCD_RST_PIN);
    ztimer_sleep(ZTIMER_MSEC, RESET_WAIT_MS);
#endif

    char line_buf[SHELL_DEFAULT_BUFSIZE];
    shell_run(NULL, line_buf, SHELL_DEFAULT_BUFSIZE);

    return 0;
}
