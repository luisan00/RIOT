/*
 * SPDX-FileCopyrightText: 2026 Luis A. Ruiz
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @defgroup    drivers_nt35510 NT35510 DSI display panel controller
 * @ingroup     drivers_display
 *
 * @brief       Driver for display panels based on the Novatek NT35510,
 *              connected through a DSI host
 *
 * The driver resets the panel, checks its ID, attaches it to the DSI host
 * (@ref drivers_periph_dsi) in video burst mode, sends the initialization
 * sequence and switches the panel on. The frames themselves come from the
 * video source of the DSI host, e.g. the STM32 LTDC, so the drawing
 * interface is the one of that video source.
 *
 * Supported:
 * - the 480x800 panel of ST's MB1166-A09 display board (STM32F769I-DISCO)
 * - 24-bit color and the brightness setting
 * - landscape orientation, verified on hardware; portrait is implemented
 *   but not tested yet
 *
 * Not supported yet:
 * - the DSI command mode
 * - the tearing effect output
 * - the sleep mode
 *
 * @note The initialization sequence holds the power settings of that panel,
 *       so other NT35510-based panels may need different values. Older
 *       MB1166 revisions carry an OTM8009A controller instead
 *       (@ref drivers_otm8009a), which nt35510_init() rejects with -ENODEV
 *       after reading the panel ID.
 *
 * @{
 *
 * @file
 * @brief       Device driver interface for the NT35510 panel controller
 *
 * @author      Luis A. Ruiz <luisan00@hotmail.com>
 */

#include <stdbool.h>
#include <stdint.h>

#include "periph/dsi.h"
#include "periph/gpio.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   Device initialization parameters
 */
typedef struct {
    dsi_t dsi;              /**< DSI host of the panel */
    uint8_t channel;        /**< virtual channel of the panel */
    uint8_t lanes;          /**< number of data lanes the panel uses */
    gpio_t rst_pin;         /**< reset pin (active low), GPIO_UNDEF when the
                                 panel reset is not connected */
    uint8_t brightness;     /**< initial brightness, 0 (lowest) to 255
                                 (highest) */
    bool landscape;         /**< landscape instead of the native portrait
                                 orientation, it has to match the resolution
                                 of the video source */
} nt35510_params_t;

/**
 * @brief   Device descriptor
 */
typedef struct {
    const nt35510_params_t *params;     /**< device initialization parameters */
} nt35510_t;

/**
 * @brief   Initialize the display: the DSI host and the panel itself
 *
 * The panel ID is read before the panel is attached to the DSI host, which
 * then starts the video. The call blocks for about 0.55 s, mostly the waits
 * the panel needs. After a failure in the initialization sequence the panel
 * is detached from the DSI host. Calling it again starts over.
 *
 * @param[out] dev      device descriptor
 * @param[in]  params   device initialization parameters
 *
 * @retval  0           on success
 * @retval  -ENODEV     the panel ID2 (RDID2) is not 0x80, the value ST's BSP
 *                      expects from the NT35510 of the MB1166-A09; the
 *                      datasheet makes ID2 a module version byte (80h-FFh)
 * @retval  -ENOTSUP    the DSI host does not support the video mode of the
 *                      panel
 * @retval  -ETIMEDOUT  the DSI host did not get ready or a DSI transfer
 *                      timed out
 * @retval  -EIO        the panel's answer was incomplete or corrupted
 */
int nt35510_init(nt35510_t *dev, const nt35510_params_t *params);

/**
 * @brief   Set the panel brightness
 *
 * @param[in] dev       device descriptor
 * @param[in] level     brightness, 0 (lowest) to 255 (highest)
 *
 * @retval  0           on success
 * @retval  -ETIMEDOUT  the DSI transfer timed out
 */
int nt35510_set_brightness(const nt35510_t *dev, uint8_t level);

#ifdef __cplusplus
}
#endif

/** @} */
