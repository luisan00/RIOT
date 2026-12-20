/*
 * SPDX-FileCopyrightText: 2026 Luis A. Ruiz
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     drivers_otm8009a
 * @{
 *
 * @file
 * @brief       Driver for OTM8009A-based DSI display panels
 *
 * The initialization sequence follows ST's BSD-3-Clause stm32-otm8009a
 * component driver. The gamma tables are command 2 registers, so they go
 * out before the command 2 mode is left, as Linux's panel-orisetech-otm8009a
 * driver does; ST's driver writes them afterwards. The tearing effect
 * output is left off, as it is not used in video mode.
 *
 * @author      Luis A. Ruiz <luisan00@hotmail.com>
 *
 * @}
 */

#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <stdint.h>

#include "container.h"
#include "otm8009a.h"
#include "otm8009a_internal.h"
#include "periph/dsi.h"
#include "periph/gpio.h"
#include "ztimer.h"

#define ENABLE_DEBUG        0
#include "debug.h"

/* resolution in the native portrait orientation */
#define OTM8009A_WIDTH              (480U)
#define OTM8009A_HEIGHT             (800U)

/*
 * native timings of the panel of ST's MB1166 display board, the
 * OTM8009A_480X800_* values of ST's component driver. They apply to both
 * orientations, as in ST's BSP of the STM32F469I-DISCO.
 * See https://github.com/STMicroelectronics/stm32-otm8009a (otm8009a.h)
 */
#define OTM8009A_HSYNC              (2U)
#define OTM8009A_HBP                (34U)
#define OTM8009A_HFP                (34U)
#define OTM8009A_VSYNC              (1U)
#define OTM8009A_VBP                (15U)
#define OTM8009A_VFP                (16U)

/* reset pulse, as in ST's BSP and in Linux */
#define OTM8009A_RESET_PULSE_MS     (20U)

/* after the reset, before the first command: ST waits 10 ms (BSP), Linux
 * 100 ms */
#define OTM8009A_RESET_WAIT_MS      (100U)

/* after each of the first two source driver settings (ST and Linux) */
#define OTM8009A_SD_DELAY_MS        (10U)

/* after SLPOUT, before the next command (ST and Linux) */
#define OTM8009A_SLPOUT_DELAY_MS    (120U)

/* one register of the manufacturer command set */
typedef struct {
    uint16_t reg;               /* register address */
    const uint8_t *params;      /* register parameters */
    uint8_t len;                /* number of parameters */
    uint8_t delay_ms;           /* wait after the write */
} _mcs_entry_t;

/* builds an entry from the register and its parameters, counted at compile
 * time, with a wait after the write */
#define MCS_DELAY(r, d, ...) \
        { .reg = (r), .params = (const uint8_t[]){ __VA_ARGS__ }, \
          .len = sizeof((const uint8_t[]){ __VA_ARGS__ }), .delay_ms = (d) }

/* the same without the wait */
#define MCS(r, ...)     MCS_DELAY(r, 0, __VA_ARGS__)

/* one DCS command */
typedef struct {
    const uint8_t *data; /* DCS command, then its parameters */
    uint8_t len;         /* number of parameters */
} _seq_entry_t;

/* builds an entry from the command and its parameters, counted at compile
 * time */
#define SEQ(...) \
        { .data = (const uint8_t[]){ __VA_ARGS__ }, \
          .len = sizeof((const uint8_t[]){ __VA_ARGS__ }) - 1 }

/* power, panel and gamma settings in the command 2 mode, as done by ST's
 * component driver for this panel */
static const _mcs_entry_t _setup_seq[] = {
    /* command 2, then Orise command 2 */
    MCS(OTM8009A_MCS_CMD2_ENA1, 0x80, 0x09, 0x01),
    MCS(OTM8009A_MCS_CMD2_ENA2, 0x80, 0x09),
    /* source output level in the porches and the non-display area: GND */
    MCS_DELAY(OTM8009A_MCS_SD_PCH_CTRL, OTM8009A_SD_DELAY_MS, 0x30),
    MCS_DELAY(OTM8009A_MCS_NO_DOC1, OTM8009A_SD_DELAY_MS, 0x40),
    MCS(OTM8009A_MCS_PWR_CTRL4 + 1, 0xa9),  /* GVDD test mode */
    MCS(OTM8009A_MCS_PWR_CTRL2 + 1, 0x34),  /* pump 4 VGH: 13 V, pump 5: -9 V */
    MCS(OTM8009A_MCS_P_DRV_M, 0x50),        /* column inversion */
    MCS(OTM8009A_MCS_VCOMDC, 0x4e),         /* VCOM: -1.2625 V */
    MCS(OTM8009A_MCS_OSC_ADJ, 0x66),        /* idle and normal mode: 65 Hz */
    MCS(OTM8009A_MCS_RGB_VID_SET, 0x08),    /* internal video mode, see below */
    MCS(OTM8009A_MCS_PWR_CTRL2 + 2, 0x01),  /* pump 4 and 5: x6 */
    MCS(OTM8009A_MCS_PWR_CTRL2 + 5, 0x34),  /* pump 4 clock: 1/2 line */
    MCS(OTM8009A_MCS_GVDDSET, 0x79, 0x79),  /* GVDD/NGVDD */
    MCS(OTM8009A_MCS_PWR_CTRL2 + 4, 0x33),  /* the default, written again */
    MCS(OTM8009A_MCS_SD_CTRL + 1, 0x1b),    /* panel display timing 3 */
    MCS(OTM8009A_MCS_PWR_CTRL1 + 2, 0x83),
    MCS(OTM8009A_MCS_SD_PCH_CTRL + 1, 0x83),
    MCS(OTM8009A_MCS_RGB_VID_SET, 0x0e),
    MCS(OTM8009A_MCS_PANSET, 0x00, 0x01),
    /* gate on array timings */
    MCS(OTM8009A_MCS_GOAVST, 0x85, 0x01, 0x00, 0x84, 0x01, 0x00),
    MCS(OTM8009A_MCS_GOACLKA1, 0x18, 0x04, 0x03, 0x39, 0x00, 0x00, 0x00,
        0x18, 0x03, 0x03, 0x3a, 0x00, 0x00, 0x00),
    MCS(OTM8009A_MCS_GOACLKA3, 0x18, 0x02, 0x03, 0x3b, 0x00, 0x00, 0x00,
        0x18, 0x01, 0x03, 0x3c, 0x00, 0x00, 0x00),
    MCS(OTM8009A_MCS_GOAECLK, 0x01, 0x01, 0x20, 0x20, 0x00, 0x00, 0x01, 0x02,
        0x00, 0x00),
    MCS(OTM8009A_MCS_NO_DOC2, 0x00),
    /* panel control */
    MCS(OTM8009A_MCS_PANCTRLSET1, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00),
    MCS(OTM8009A_MCS_PANCTRLSET2, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00),
    MCS(OTM8009A_MCS_PANCTRLSET3, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00),
    MCS(OTM8009A_MCS_PANCTRLSET4, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00),
    MCS(OTM8009A_MCS_PANCTRLSET5, 0x00, 0x04, 0x04, 0x04, 0x04, 0x04, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00),
    MCS(OTM8009A_MCS_PANCTRLSET6, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04,
        0x04, 0x04, 0x04, 0x04, 0x00, 0x00, 0x00, 0x00),
    MCS(OTM8009A_MCS_PANCTRLSET7, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00),
    MCS(OTM8009A_MCS_PANCTRLSET8, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
        0xff, 0xff, 0xff),
    /* panel scan, up to down and down to up */
    MCS(OTM8009A_MCS_PANU2D1, 0x00, 0x26, 0x09, 0x0b, 0x01, 0x25, 0x00, 0x00,
        0x00, 0x00),
    MCS(OTM8009A_MCS_PANU2D2, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x26, 0x0a, 0x0c, 0x02),
    MCS(OTM8009A_MCS_PANU2D3, 0x25, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00),
    MCS(OTM8009A_MCS_PAND2U1, 0x00, 0x25, 0x0c, 0x0a, 0x02, 0x26, 0x00, 0x00,
        0x00, 0x00),
    MCS(OTM8009A_MCS_PAND2U2, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x25, 0x0b, 0x09, 0x01),
    MCS(OTM8009A_MCS_PAND2U3, 0x26, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00),
    MCS(OTM8009A_MCS_PWR_CTRL1 + 1, 0x66),  /* pump 1 min and max DM */
    MCS(OTM8009A_MCS_NO_DOC3, 0x06),
    MCS(OTM8009A_MCS_LEDPWM_FREQ, 0x05),    /* CABC LEDPWM: 22.7 kHz */
    /* gamma 2.2, positive and negative */
    MCS(OTM8009A_MCS_GMCT2_2P, 0x00, 0x09, 0x0f, 0x0e, 0x07, 0x10, 0x0b, 0x0a,
        0x04, 0x07, 0x0b, 0x08, 0x0f, 0x10, 0x0a, 0x01),
    MCS(OTM8009A_MCS_GMCT2_2N, 0x00, 0x09, 0x0f, 0x0e, 0x07, 0x10, 0x0b, 0x0a,
        0x04, 0x07, 0x0b, 0x08, 0x0f, 0x10, 0x0a, 0x01),
    /* back to the standard command set */
    MCS(OTM8009A_MCS_CMD2_ENA1, 0xff, 0xff, 0xff),
};

/* 800x480: rows and columns exchanged */
static const _seq_entry_t _landscape_seq[] = {
    SEQ(OTM8009A_CMD_MADCTL, OTM8009A_MADCTL_MX | OTM8009A_MADCTL_MV),
    SEQ(OTM8009A_CMD_CASET, 0x00, 0x00, 0x03, 0x1f),
    SEQ(OTM8009A_CMD_PASET, 0x00, 0x00, 0x01, 0xdf),
};

/* 480x800: the native orientation of the panel */
static const _seq_entry_t _portrait_seq[] = {
    SEQ(OTM8009A_CMD_MADCTL, 0x00),
    SEQ(OTM8009A_CMD_CASET, 0x00, 0x00, 0x01, 0xdf),
    SEQ(OTM8009A_CMD_PASET, 0x00, 0x00, 0x03, 0x1f),
};

/* brightness settings, then the display itself */
static const _seq_entry_t _on_seq[] = {
    SEQ(OTM8009A_CMD_WRCTRLD,
        OTM8009A_WRCTRLD_BCTRL | OTM8009A_WRCTRLD_DD | OTM8009A_WRCTRLD_BL),
    SEQ(OTM8009A_CMD_WRCABC, OTM8009A_WRCABC_STILL_MODE),
    SEQ(OTM8009A_CMD_WRCABCMB, 0xff), /* CABC never dims below full brightness */
    SEQ(OTM8009A_CMD_DISPON),
    SEQ(OTM8009A_CMD_NOP),
    /* start taking the frames from the video stream */
    SEQ(OTM8009A_CMD_RAMWR),
};

static int _write(const otm8009a_t *dev, uint8_t cmd, const uint8_t *params,
                  size_t len)
{
    return dsi_dcs_write(dev->params->dsi, dev->params->channel, cmd, params,
                         len);
}

static int _write_seq(const otm8009a_t *dev, const _seq_entry_t *seq,
                      size_t len)
{
    for (size_t i = 0; i < len; i++) {
        int res = _write(dev, seq[i].data[0], &seq[i].data[1], seq[i].len);
        if (res < 0) {
            return res;
        }
    }
    return 0;
}

/* the low byte of the register address through the address shift function,
 * then the high byte as the command */
static int _write_mcs_seq(const otm8009a_t *dev, const _mcs_entry_t *seq,
                          size_t len)
{
    for (size_t i = 0; i < len; i++) {
        const uint8_t shift = seq[i].reg & 0xff;
        int res = _write(dev, OTM8009A_CMD_NOP, &shift, 1);

        if (res < 0) {
            return res;
        }
        res = _write(dev, seq[i].reg >> 8, seq[i].params, seq[i].len);
        if (res < 0) {
            return res;
        }
        if (seq[i].delay_ms) {
            ztimer_sleep(ZTIMER_MSEC, seq[i].delay_ms);
        }
    }
    return 0;
}

static void _reset(const otm8009a_t *dev)
{
    if (!gpio_is_valid(dev->params->rst_pin)) {
        return;
    }
    gpio_init(dev->params->rst_pin, GPIO_OUT);
    gpio_clear(dev->params->rst_pin);
    ztimer_sleep(ZTIMER_MSEC, OTM8009A_RESET_PULSE_MS);
    gpio_set(dev->params->rst_pin);
    ztimer_sleep(ZTIMER_MSEC, OTM8009A_RESET_WAIT_MS);
}

static int _check_id(const otm8009a_t *dev)
{
    uint8_t id;
    int res = dsi_dcs_read(dev->params->dsi, dev->params->channel,
                           OTM8009A_CMD_RDID1, &id, 1);

    if (res < 0) {
        return res;
    }
    if (id != OTM8009A_ID1) {
        DEBUG("[otm8009a] unexpected ID1 0x%02x\n", id);
        return -ENODEV;
    }
    return 0;
}

/* video burst mode with 24-bit color, the commands in low-power mode */
static int _attach(const otm8009a_t *dev)
{
    const otm8009a_params_t *p = dev->params;
    const dsi_device_t device = {
        .timings = {
            .hactive = p->landscape ? OTM8009A_HEIGHT : OTM8009A_WIDTH,
            .hfp = OTM8009A_HFP,
            .hbp = OTM8009A_HBP,
            .hsync = OTM8009A_HSYNC,
            .vactive = p->landscape ? OTM8009A_WIDTH : OTM8009A_HEIGHT,
            .vfp = OTM8009A_VFP,
            .vbp = OTM8009A_VBP,
            .vsync = OTM8009A_VSYNC,
        },
        .pixfmt = DSI_PIXFMT_RGB888,
        .mode_flags = DSI_MODE_VIDEO | DSI_MODE_VIDEO_BURST | DSI_MODE_LPM,
        .lanes = p->lanes,
    };

    return dsi_attach(p->dsi, p->channel, &device);
}

static int _set_brightness(const otm8009a_t *dev, uint8_t level)
{
    return _write(dev, OTM8009A_CMD_WRDISBV, &level, 1);
}

static int _setup(const otm8009a_t *dev)
{
    int res = _write_mcs_seq(dev, _setup_seq, ARRAY_SIZE(_setup_seq));

    if (res < 0) {
        return res;
    }

    res = _write(dev, OTM8009A_CMD_NOP, NULL, 0);
    if (res < 0) {
        return res;
    }
    res = _write(dev, OTM8009A_CMD_SLPOUT, NULL, 0);
    if (res < 0) {
        return res;
    }
    ztimer_sleep(ZTIMER_MSEC, OTM8009A_SLPOUT_DELAY_MS);

    /* the DSI host streams 24-bit color */
    res = _write(dev, OTM8009A_CMD_COLMOD,
                 (const uint8_t[]){ OTM8009A_COLMOD_RGB888 }, 1);
    if (res < 0) {
        return res;
    }

    if (dev->params->landscape) {
        res = _write_seq(dev, _landscape_seq, ARRAY_SIZE(_landscape_seq));
    }
    else {
        res = _write_seq(dev, _portrait_seq, ARRAY_SIZE(_portrait_seq));
    }
    if (res < 0) {
        return res;
    }

    res = _set_brightness(dev, dev->params->brightness);
    if (res < 0) {
        return res;
    }

    return _write_seq(dev, _on_seq, ARRAY_SIZE(_on_seq));
}

static int _init(const otm8009a_t *dev)
{
    const otm8009a_params_t *p = dev->params;

    /* the ID is read before the video: with the video on, a read waits for
     * a blanking period, and some hosts hold the video source back
     * meanwhile */
    int res = dsi_init(p->dsi);

    if (res < 0) {
        return res;
    }
    res = _check_id(dev);
    if (res < 0) {
        return res;
    }

    /* then the video starts and the setup goes out in its blanking
     * periods */
    res = _attach(dev);
    if (res < 0) {
        return res;
    }
    res = _setup(dev);
    if (res < 0) {
        dsi_detach(p->dsi, p->channel);
    }

    return res;
}

int otm8009a_init(otm8009a_t *dev, const otm8009a_params_t *params)
{
    assert(dev && params);

    dev->params = params;

    _reset(dev);

    dsi_acquire(params->dsi);
    int res = _init(dev);
    dsi_release(params->dsi);

    return res;
}

int otm8009a_set_brightness(const otm8009a_t *dev, uint8_t level)
{
    assert(dev);

    dsi_acquire(dev->params->dsi);
    int res = _set_brightness(dev, level);
    dsi_release(dev->params->dsi);

    return res;
}
