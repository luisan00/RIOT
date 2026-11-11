/*
 * SPDX-FileCopyrightText: 2026 Luis A. Ruiz
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     sys_auto_init
 * @{
 * @file
 * @brief       initializes an NT35510 DSI display panel
 *
 * The panel shows the frames of the video source of the DSI host, which
 * registers its own display device.
 *
 * @author      Luis A. Ruiz <luisan00@hotmail.com>
 * @}
 */

#include "log.h"

#include "nt35510.h"
#include "nt35510_params.h"

static nt35510_t _dev;

void auto_init_nt35510(void)
{
    LOG_DEBUG("[auto_init_screen] initializing NT35510 panel\n");
    int res = nt35510_init(&_dev, &nt35510_params[0]);

    if (res < 0) {
        LOG_ERROR("[auto_init_screen] error initializing NT35510 panel (%d)\n",
                  res);
    }
}
