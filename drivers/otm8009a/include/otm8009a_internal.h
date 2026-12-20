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
 * @brief       Commands, registers and register values of the OTM8009A
 *
 * Register names follow Linux's panel-orisetech-otm8009a driver, except
 * LEDPWM_FREQ, which Linux does not set.
 *
 * @author      Luis A. Ruiz <luisan00@hotmail.com>
 */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @name DCS standard commands
 * @{
 */
#define OTM8009A_CMD_NOP        (0x00)  /**< No operation, see ADRSFT */
#define OTM8009A_CMD_SLPOUT     (0x11)  /**< Sleep out */
#define OTM8009A_CMD_DISPON     (0x29)  /**< Display on */
#define OTM8009A_CMD_CASET      (0x2a)  /**< Column address set */
#define OTM8009A_CMD_PASET      (0x2b)  /**< Page address set */
#define OTM8009A_CMD_RAMWR      (0x2c)  /**< Memory write */
#define OTM8009A_CMD_MADCTL     (0x36)  /**< Memory data access control */
#define OTM8009A_CMD_COLMOD     (0x3a)  /**< Interface pixel format */
#define OTM8009A_CMD_WRDISBV    (0x51)  /**< Write display brightness */
#define OTM8009A_CMD_WRCTRLD    (0x53)  /**< Write control display */
#define OTM8009A_CMD_WRCABC     (0x55)  /**< Write CABC mode */
#define OTM8009A_CMD_WRCABCMB   (0x5e)  /**< Write CABC minimum brightness */
#define OTM8009A_CMD_RDID1      (0xda)  /**< Read ID1 */
/** @} */

/**
 * @name Manufacturer command set
 *
 * The registers have 16-bit addresses. The low byte goes first as the
 * parameter of the address shift function (ADRSFT, the NOP command with
 * one parameter), then the high byte as the command with the register
 * parameters. Only reachable in the command 2 mode (CMD2_ENA1 and
 * CMD2_ENA2).
 * @{
 */
#define OTM8009A_MCS_ADRSFT         (0x0000)    /**< Address shift function */
#define OTM8009A_MCS_PANSET         (0xb3a6)    /**< Panel type setting */
#define OTM8009A_MCS_SD_CTRL        (0xc0a2)    /**< Source driver timing */
#define OTM8009A_MCS_P_DRV_M        (0xc0b4)    /**< Panel driving mode */
#define OTM8009A_MCS_OSC_ADJ        (0xc181)    /**< Oscillator adjustment */
#define OTM8009A_MCS_RGB_VID_SET    (0xc1a1)    /**< RGB video mode setting */
#define OTM8009A_MCS_SD_PCH_CTRL    (0xc480)    /**< Source driver precharge */
#define OTM8009A_MCS_NO_DOC1        (0xc48a)    /**< Not documented */
#define OTM8009A_MCS_PWR_CTRL1      (0xc580)    /**< Power control 1 */
#define OTM8009A_MCS_PWR_CTRL2      (0xc590)    /**< Power control 2, normal mode */
#define OTM8009A_MCS_PWR_CTRL4      (0xc5b0)    /**< Power control 4, DC voltage */
#define OTM8009A_MCS_LEDPWM_FREQ    (0xc6b1)    /**< CABC LEDPWM frequency */
#define OTM8009A_MCS_PANCTRLSET1    (0xcb80)    /**< Panel control setting 1 */
#define OTM8009A_MCS_PANCTRLSET2    (0xcb90)    /**< Panel control setting 2 */
#define OTM8009A_MCS_PANCTRLSET3    (0xcba0)    /**< Panel control setting 3 */
#define OTM8009A_MCS_PANCTRLSET4    (0xcbb0)    /**< Panel control setting 4 */
#define OTM8009A_MCS_PANCTRLSET5    (0xcbc0)    /**< Panel control setting 5 */
#define OTM8009A_MCS_PANCTRLSET6    (0xcbd0)    /**< Panel control setting 6 */
#define OTM8009A_MCS_PANCTRLSET7    (0xcbe0)    /**< Panel control setting 7 */
#define OTM8009A_MCS_PANCTRLSET8    (0xcbf0)    /**< Panel control setting 8 */
#define OTM8009A_MCS_PANU2D1        (0xcc80)    /**< Panel U2D setting 1 */
#define OTM8009A_MCS_PANU2D2        (0xcc90)    /**< Panel U2D setting 2 */
#define OTM8009A_MCS_PANU2D3        (0xcca0)    /**< Panel U2D setting 3 */
#define OTM8009A_MCS_PAND2U1        (0xccb0)    /**< Panel D2U setting 1 */
#define OTM8009A_MCS_PAND2U2        (0xccc0)    /**< Panel D2U setting 2 */
#define OTM8009A_MCS_PAND2U3        (0xccd0)    /**< Panel D2U setting 3 */
#define OTM8009A_MCS_GOAVST         (0xce80)    /**< GOA VST setting */
#define OTM8009A_MCS_GOACLKA1       (0xcea0)    /**< GOA CLKA1 setting */
#define OTM8009A_MCS_GOACLKA3       (0xceb0)    /**< GOA CLKA3 setting */
#define OTM8009A_MCS_GOAECLK        (0xcfc0)    /**< GOA ECLK setting */
#define OTM8009A_MCS_NO_DOC2        (0xcfd0)    /**< Not documented */
#define OTM8009A_MCS_GVDDSET        (0xd800)    /**< GVDD/NGVDD voltage */
#define OTM8009A_MCS_VCOMDC         (0xd900)    /**< VCOM voltage */
#define OTM8009A_MCS_GMCT2_2P       (0xe100)    /**< Gamma correction 2.2+ */
#define OTM8009A_MCS_GMCT2_2N       (0xe200)    /**< Gamma correction 2.2- */
#define OTM8009A_MCS_NO_DOC3        (0xf5b6)    /**< Not documented */
#define OTM8009A_MCS_CMD2_ENA1      (0xff00)    /**< Command 2 access */
#define OTM8009A_MCS_CMD2_ENA2      (0xff80)    /**< Orise command 2 access */
/** @} */

/**
 * @name Register values
 * @{
 */
#define OTM8009A_COLMOD_RGB888      (0x77)  /**< 24 bits per pixel */
#define OTM8009A_ID1                (0x40)  /**< ID1 of the OTM8009A */
#define OTM8009A_MADCTL_MX          (0x40)  /**< Column address order */
#define OTM8009A_MADCTL_MV          (0x20)  /**< Row/column exchange */
#define OTM8009A_WRCTRLD_BCTRL      (0x20)  /**< Brightness control block on */
#define OTM8009A_WRCTRLD_DD         (0x08)  /**< Display dimming on */
#define OTM8009A_WRCTRLD_BL         (0x04)  /**< Backlight on */
#define OTM8009A_WRCABC_STILL_MODE  (0x02)  /**< CABC mode for still pictures */
/** @} */

#ifdef __cplusplus
}
#endif

/** @} */
