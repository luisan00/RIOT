/*
 * SPDX-FileCopyrightText: 2026 Luis A. Ruiz
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     sys_auto_init
 * @{
 * @file
 * @brief       initializes an OTM8009A DSI display panel
 *
 * The panel shows the frames of the video source of the DSI host, which
 * registers its own display device.
 *
 * @author      Luis A. Ruiz <luisan00@hotmail.com>
 * @}
 */

#include "log.h"

#include "otm8009a.h"
#include "otm8009a_params.h"

static otm8009a_t _dev;

void auto_init_otm8009a(void)
{
    LOG_DEBUG("[auto_init_screen] initializing OTM8009A panel\n");
    int res = otm8009a_init(&_dev, &otm8009a_params[0]);

    if (res < 0) {
        LOG_ERROR("[auto_init_screen] error initializing OTM8009A panel (%d)\n",
                  res);
    }
}
