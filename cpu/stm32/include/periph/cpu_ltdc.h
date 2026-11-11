/*
 * SPDX-FileCopyrightText: 2021 Inria
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup         cpu_stm32
 * @{
 *
 * @file
 * @brief           LTDC CPU specific definitions for the STM32 family
 *
 * @author          Alexandre Abadie <alexandre.abadie@inria.fr>
 */

#include <stdbool.h>
#include <stdint.h>

#include "periph/cpu_gpio.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   LTDC GPIO configuration
 *
 * Set a pin to GPIO_UNDEF when it is not routed; a board whose LTDC output
 * feeds an internal display interface, such as the DSI host, has no LTDC
 * pins at all.
 */
typedef struct {
    gpio_t pin;                     /**< GPIO pin */
    gpio_af_t af;                   /**< Alternate function */
} ltdc_gpio_t;

#ifdef DOXYGEN
/**
 * @brief   Framebuffer address override
 *
 * A board can define this macro to place the framebuffer at a fixed address,
 * for example in FMC SDRAM when the display resolution does not fit in the
 * internal RAM. The board has to keep this region out of any heap it
 * configures in the same memory.
 *
 * @note The framebuffer holds LCD_SCREEN_WIDTH x LCD_SCREEN_HEIGHT pixels in
 *       RGB565, so 2 bytes per pixel. The LTDC initialization clears it, as
 *       such memory is not zeroed at startup
 */
#  define LTDC_FRAMEBUFFER_ADDR
#endif

/**
 * @brief   LTDC Peripheral configuration
 *
 * When the LTDC feeds the DSI host, the timings are unused: the DSI host
 * takes them from the device it drives, see ltdc_init_timing().
 */
typedef struct {
    uint8_t bus;                    /**< APB bus */
    uint32_t rcc_mask;              /**< bit in clock enable register */
    ltdc_gpio_t clk_pin;            /**< CLK pin */
    ltdc_gpio_t de_pin;             /**< Data enable pin */
    ltdc_gpio_t hsync_pin;          /**< Horizontal synchronization pin */
    ltdc_gpio_t vsync_pin;          /**< Vertical synchronization pin */
    ltdc_gpio_t r_pin[8];           /**< Red color pins */
    ltdc_gpio_t g_pin[8];           /**< Green color pins */
    ltdc_gpio_t b_pin[8];           /**< Blue color pins */
    uint8_t hsync;                  /**< Horizontal synchronization */
    uint8_t vsync;                  /**< Vertical synchronization */
    uint8_t hbp;                    /**< Horizontal back porch */
    uint8_t hfp;                    /**< Horizontal front porch */
    uint8_t vbp;                    /**< Vertical back porch */
    uint8_t vfp;                    /**< Vertical front porch */
} ltdc_conf_t;

/**
 * @brief   LTDC timings, for ltdc_init_timing()
 */
typedef struct {
    uint16_t hsync;                 /**< Horizontal synchronization */
    uint16_t vsync;                 /**< Vertical synchronization */
    uint16_t hbp;                   /**< Horizontal back porch */
    uint16_t hfp;                   /**< Horizontal front porch */
    uint16_t vbp;                   /**< Vertical back porch */
    uint16_t vfp;                   /**< Vertical front porch */
    bool hsync_pol_high;            /**< HSYNC is active high */
    bool vsync_pol_high;            /**< VSYNC is active high */
} ltdc_timing_t;

/**
 * @brief   Initialize the LTDC (LCD-TFT Display Controller) peripheral
 *
 * Uses the timings of the board's @ref ltdc_conf_t, with all signals active
 * low.
 */
void ltdc_init(void);

/**
 * @brief   Initialize the LTDC with the given timings
 *
 * For a display interface that takes the timings from the device it
 * drives, such as the DSI host. The active area stays LCD_SCREEN_WIDTH x
 * LCD_SCREEN_HEIGHT, the size of the framebuffer.
 *
 * @param[in]  timing   timings and sync polarities
 */
void ltdc_init_timing(const ltdc_timing_t *timing);

/**
 * @brief   Clear the LTDC display
 */
void ltdc_clear(void);

/**
 * @brief   Map a buffer of RGB565 (16bit depth) colors to the display
 *
 * @param[in]  x1       horizontal start position
 * @param[in]  x2       horizontal end position (included)
 * @param[in]  y1       vertical start position
 * @param[in]  y2       vertical end position (included)
 * @param[in]  color    the color buffer
 */
void ltdc_map(uint16_t x1, uint16_t x2, uint16_t y1, uint16_t y2, const uint16_t *color);

/**
 * @brief   Fill a region of the display with the same color
 *
 * @param[in]  x1       horizontal start position
 * @param[in]  x2       horizontal end position (included)
 * @param[in]  y1       vertical start position
 * @param[in]  y2       vertical end position (included)
 * @param[in]  color    the color value in RGB565 format (16bit depth)
 */
void ltdc_fill(uint16_t x1, uint16_t x2, uint16_t y1, uint16_t y2, const uint16_t color);

#ifdef __cplusplus
}
#endif

/** @} */
