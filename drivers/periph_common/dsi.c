/*
 * SPDX-FileCopyrightText: 2026 Luis A. Ruiz
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     drivers_periph_dsi
 * @{
 *
 * @file
 * @brief       Common DSI host functions: exclusive access and DCS commands
 *
 * @author      Luis A. Ruiz <luisan00@hotmail.com>
 *
 * @}
 */

#include <assert.h>
#include <stddef.h>
#include <stdint.h>

#include "byteorder.h"
#include "mutex.h"
#include "periph/dsi.h"

/* locked before dsi_init(), so initialized statically */
static mutex_t _locks[DSI_NUMOF] = { [0 ... DSI_NUMOF - 1] = MUTEX_INIT };

void dsi_acquire(dsi_t host)
{
    assert(host < DSI_NUMOF);

    mutex_lock(&_locks[host]);
}

void dsi_release(dsi_t host)
{
    assert(host < DSI_NUMOF);

    mutex_unlock(&_locks[host]);
}

int dsi_dcs_write(dsi_t host, uint8_t channel, uint8_t cmd,
                  const void *params, size_t len)
{
    dsi_packet_t packet = {
        .cmd = cmd,
        .tx = params,
        .tx_len = len,
    };

    /* a short packet carries the command and at most one parameter */
    switch (len) {
    case 0:
        packet.type = DSI_DT_DCS_SHORT_WRITE;
        break;
    case 1:
        packet.type = DSI_DT_DCS_SHORT_WRITE_PARAM;
        break;
    default:
        packet.type = DSI_DT_DCS_LONG_WRITE;
        break;
    }

    return dsi_transfer(host, channel, &packet);
}

int dsi_dcs_read(dsi_t host, uint8_t channel, uint8_t cmd,
                 void *data, size_t len)
{
    /* the maximum return packet size is 16 bits wide */
    assert(data && (len >= 1) && (len <= UINT16_MAX));

    /* a device may answer a single byte until it is told a larger maximum
     * return packet size */
    if (len > 1) {
        const le_uint16_t size = byteorder_htols((uint16_t)len);
        const dsi_packet_t max_size = {
            .type = DSI_DT_SET_MAX_RETURN_PACKET_SIZE,
            .tx = &size,
            .tx_len = sizeof(size),
        };
        int res = dsi_transfer(host, channel, &max_size);

        if (res < 0) {
            return res;
        }
    }

    const dsi_packet_t packet = {
        .type = DSI_DT_DCS_READ,
        .cmd = cmd,
        .rx = data,
        .rx_len = len,
    };

    return dsi_transfer(host, channel, &packet);
}
