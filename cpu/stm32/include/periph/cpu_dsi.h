/*
 * SPDX-FileCopyrightText: 2026 Luis A. Ruiz
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup         cpu_stm32
 * @{
 *
 * @file
 * @brief           DSI host CPU specific definitions for the STM32 family
 *
 * The STM32 DSI host implements @ref drivers_periph_dsi with the LTDC as
 * video source. It supports video mode devices in burst mode with 24-bit
 * color (@ref DSI_PIXFMT_RGB888) and sends the packets in low-power mode
 * (@ref DSI_MODE_LPM). dsi_attach() sets the LTDC up with the timings of the
 * device, whose active area has to be LCD_SCREEN_WIDTH x LCD_SCREEN_HEIGHT,
 * the size of the LTDC framebuffer. With the video on, the packets go out in
 * the vertical blanking. dsi_detach() stops the video of the host, while the
 * LTDC keeps running.
 *
 * A write returns once the packet is queued, so a packet that never goes
 * out makes the next call time out. With the video on, a read is dispatched
 * on the last line of a frame and the LTDC is halted until it is done
 * (RM0410 20.9.4), so the call can busy-wait up to about two frames.
 *
 * @author          Luis A. Ruiz <luisan00@hotmail.com>
 */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   DSI host configuration
 *
 * The DSI PLL output (the high-speed bit clock) is derived from the HSE:
 * F_PHY = (HSE / pll_idf) * pll_ndiv / (1 << pll_odf), and the lane byte
 * clock is F_PHY / 8. RM0410 (20.12.5) bounds the PLL input HSE / pll_idf to
 * 8-50 MHz, the VCO (HSE / pll_idf) * 2 * pll_ndiv to 500 MHz-1 GHz and
 * F_PHY to 31.25-500 MHz; dsi_init() asserts them.
 */
typedef struct {
    uint32_t rcc_mask;         /**< bit in the APB2 clock enable register */
    uint8_t pll_ndiv;          /**< PLL loop division factor [10..125] */
    uint8_t pll_idf;           /**< PLL input division factor [1..7] */
    uint8_t pll_odf;           /**< PLL output division factor, log2 [0..3] */
    uint8_t lanes;             /**< number of data lanes [1..2] */
    uint16_t max_read_time_us; /**< longest DCS read of the panel in us */
    uint32_t pixel_clk_khz;    /**< LTDC pixel clock in kHz, to convert the
                                    horizontal timings to lane byte clocks */
} dsi_conf_t;

#ifdef __cplusplus
}
#endif

/** @} */
