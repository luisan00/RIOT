/*
 * SPDX-FileCopyrightText: 2026 Luis A. Ruiz
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup     drivers_otm8009a
 * @{
 *
 * @file
 * @brief       Default configuration for the OTM8009A panel controller
 *
 * @author      Luis A. Ruiz <luisan00@hotmail.com>
 */

#include "board.h"
#include "otm8009a.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @name    Default configuration parameters
 * @{
 */
#ifndef OTM8009A_PARAM_DSI
/** DSI host */
#  define OTM8009A_PARAM_DSI          DSI_DEV(0)
#endif
#ifndef OTM8009A_PARAM_CHANNEL
/** Virtual channel */
#  define OTM8009A_PARAM_CHANNEL      (0)
#endif
#ifndef OTM8009A_PARAM_LANES
/** Number of data lanes, two on ST's MB1166 display board */
#  define OTM8009A_PARAM_LANES        (2)
#endif
#ifndef OTM8009A_PARAM_RST_PIN
/** Panel reset pin (active low) */
#  define OTM8009A_PARAM_RST_PIN      GPIO_UNDEF
#endif
#ifndef OTM8009A_PARAM_BRIGHTNESS
/** Initial brightness */
#  define OTM8009A_PARAM_BRIGHTNESS   (0x7f)
#endif
#ifndef OTM8009A_PARAM_LANDSCAPE
/** Landscape orientation, following the screen resolution of the board */
#  define OTM8009A_PARAM_LANDSCAPE    (LCD_SCREEN_WIDTH >= LCD_SCREEN_HEIGHT)
#endif
#ifndef OTM8009A_PARAMS
/** Default params */
#  define OTM8009A_PARAMS { .dsi = OTM8009A_PARAM_DSI,                \
                            .channel = OTM8009A_PARAM_CHANNEL,        \
                            .lanes = OTM8009A_PARAM_LANES,            \
                            .rst_pin = OTM8009A_PARAM_RST_PIN,        \
                            .brightness = OTM8009A_PARAM_BRIGHTNESS,  \
                            .landscape = OTM8009A_PARAM_LANDSCAPE }
#endif
/** @} */

/**
 * @brief   Configuration struct
 */
static const otm8009a_params_t otm8009a_params[] =
{
    OTM8009A_PARAMS,
};

#ifdef __cplusplus
}
#endif

/** @} */
