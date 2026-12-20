/*
 * SPDX-FileCopyrightText: 2021 luisan00
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup     boards_stm32f469i-disco
 * @{
 *
 * @file
 * @brief       Board specific definitions for the STM32F469I-DISCO board
 *
 * @author      Luis A. Ruiz <luisan00@hotmail.com>
 */
#include "cpu.h"
#include "periph_conf.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @name Macros for controlling the on-board LEDs
 * @{
 */
#define LED0_PIN_NUM        6               /**< pin number of LED 0*/
#define LED0_PORT           GPIO_PORT_G     /**< GPIO port of LED 0 */
#define LED0_PORT_NUM       PORT_G          /**< GPIO port number of LED 0 */
#define LED0_IS_INVERTED    1               /**< LED 0 is active-low */

#define LED1_PIN_NUM        4               /**< pin number of LED 1*/
#define LED1_PORT           GPIO_PORT_D     /**< GPIO port of LED 1 */
#define LED1_PORT_NUM       PORT_D          /**< GPIO port number of LED 0 */
#define LED1_IS_INVERTED    1               /**< LED 1 is active-low */

#define LED2_PIN_NUM        5               /**< pin number of LED 2*/
#define LED2_PORT           GPIO_PORT_D     /**< GPIO port of LED 2 */
#define LED2_PORT_NUM       PORT_D          /**< GPIO port number of LED 0 */
#define LED2_IS_INVERTED    1               /**< LED 2 is active-low */

#define LED3_PIN_NUM        3               /**< pin number of LED 3*/
#define LED3_PORT           GPIO_PORT_K     /**< GPIO port of LED 3 */
#define LED3_PORT_NUM       PORT_K          /**< GPIO port number of LED 0 */
#define LED3_IS_INVERTED    1               /**< LED 3 is active-low */
/** @} */

/**
 * @name User button
 * @{
 */
#define BTN0_PIN GPIO_PIN(PORT_A, 0)
#define BTN0_MODE GPIO_IN
/** @} */

/**
 * @name DSI display panel
 *
 * The reset line is shared between the panel and the touch controller. The
 * LTDC framebuffer lives in the top MiB of the FMC SDRAM, which the board
 * keeps out of the SDRAM heap (see FMC_RAM_LEN in Makefile.include)
 * @{
 */
#define LCD_RST_PIN         GPIO_PIN(PORT_H, 7)  /**< Panel and touch reset (active low) */

#define LCD_SCREEN_WIDTH        (800)            /**< Display width */
#define LCD_SCREEN_HEIGHT       (480)            /**< Display height */
#define LTDC_FRAMEBUFFER_ADDR   (0xc0f00000)     /**< Framebuffer in SDRAM */

#define NT35510_PARAM_RST_PIN   LCD_RST_PIN      /**< NT35510 reset pin */
#define OTM8009A_PARAM_RST_PIN  LCD_RST_PIN      /**< OTM8009A reset pin */
/** @} */

/**
 * @brief   LVGL memory pool size
 *
 * LVGL's default 5 KiB pool is too small for the 800x480 display.
 */
#ifndef LV_MEM_SIZE
#  define LV_MEM_SIZE           (8U * 1024U)
#endif

#ifdef __cplusplus
}
#endif

#include "stm32_leds.h"

/** @} */
