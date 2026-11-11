/*
 * SPDX-FileCopyrightText: 2026 Luis A. Ruiz
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     drivers_nt35510
 * @{
 *
 * @file
 * @brief       Driver for NT35510-based DSI display panels
 *
 * The initialization sequence follows ST's BSD-3-Clause stm32-nt35510
 * component driver. The tearing effect output is left off, as it is not
 * used in video mode.
 *
 * @note The values of the sequence match the ones Linux uses for the same
 *       panel (panel-novatek-nt35510, "frida,frd400b25025"). The comments
 *       follow Linux's decoding of the values, which corrects some of the
 *       voltages given in ST's driver.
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
#include "nt35510.h"
#include "nt35510_internal.h"
#include "periph/dsi.h"
#include "periph/gpio.h"
#include "ztimer.h"

#define ENABLE_DEBUG        0
#include "debug.h"

/* resolution in the native portrait orientation */
#define NT35510_WIDTH               (480U)
#define NT35510_HEIGHT              (800U)

/*
 * native timings of the panel of ST's MB1166 display board, the
 * NT35510_480X800_* values of ST's component driver. They apply to both
 * orientations: ST's NT35510_800X480_* values swap them and do not work.
 * See https://github.com/STMicroelectronics/stm32-nt35510 (nt35510.h)
 */
#define NT35510_HSYNC               (2U)
#define NT35510_HBP                 (34U)
#define NT35510_HFP                 (34U)
#define NT35510_VSYNC               (120U)
#define NT35510_VBP                 (150U)
#define NT35510_VFP                 (150U)

/* reset pulse, as in ST's BSP */
#define NT35510_RESET_PULSE_MS      (20U)

/* after the reset, before the first command: the datasheet asks for 5 ms
 * (5.10), ST waits 10 ms (BSP) and then 120 ms (component) */
#define NT35510_RESET_WAIT_MS       (200U)

/* before MADCTL, which is not taken otherwise (ST's component) */
#define NT35510_MADCTL_DELAY_MS     (200U)

/* after SLPOUT: the datasheet asks for 5 ms before the next command, ST
 * waits 120 ms */
#define NT35510_SLPOUT_DELAY_MS     (120U)

/* one entry of a command sequence */
typedef struct {
    const uint8_t *data; /* DCS command, then its parameters */
    uint8_t len;         /* number of parameters */
} _seq_entry_t;

/* builds an entry from the command and its parameters, counted at compile
 * time */
#define SEQ(...) \
        { .data = (const uint8_t[]){ __VA_ARGS__ }, \
          .len = sizeof((const uint8_t[]){ __VA_ARGS__ }) - 1 }

/* power supply setup on page 1 of the manufacturer command set, then
 * display control on page 0, as done by ST's component driver for this
 * panel */
static const _seq_entry_t _setup_seq[] = {
    SEQ(NT35510_CMD_MAUCCTR, 0x55, 0xaa, 0x52, 0x08, NT35510_MAUCCTR_PAGE1),
    SEQ(NT35510_P1_SETAVDD, 0x03, 0x03, 0x03), /* AVDD: 6.2 V */
    SEQ(NT35510_P1_BT1CTR, 0x46, 0x46, 0x46),  /* AVDD: ratio */
    SEQ(NT35510_P1_SETAVEE, 0x03, 0x03, 0x03), /* AVEE: -6.2 V */
    SEQ(NT35510_P1_BT2CTR, 0x36, 0x36, 0x36),  /* AVEE: ratio */
    SEQ(NT35510_P1_SETVCL, 0x00, 0x00, 0x02),  /* VCL: -2.5 V, -2.5 V, -3.5 V */
    SEQ(NT35510_P1_BT3CTR, 0x26, 0x26, 0x26),  /* VCL: ratio */
    SEQ(NT35510_P1_VGHCTR, 0x01),              /* VGH: on */
    SEQ(NT35510_P1_SETVGH, 0x09, 0x09, 0x09),  /* VGH: 16 V */
    SEQ(NT35510_P1_BT4CTR, 0x36, 0x36, 0x36),  /* VGH: ratio */
    SEQ(NT35510_P1_SETVGL, 0x08, 0x08, 0x08),  /* VGL_REG: -10 V */
    SEQ(NT35510_P1_BT5CTR, 0x26, 0x26, 0x26),  /* VGLX: ratio */
    SEQ(NT35510_P1_SETVGP, 0x00, 0x80, 0x00),  /* VGMP/VGSP: 4.6 V / 0 V */
    SEQ(NT35510_P1_SETVGN, 0x00, 0x80, 0x00),  /* VGMN/VGSN: -4.6 V / 0 V */
    SEQ(NT35510_P1_SETVCMOFF, 0x00, 0x50),     /* VCOM: -1 V */
    SEQ(NT35510_CMD_MAUCCTR, 0x55, 0xaa, 0x52, 0x08, NT35510_MAUCCTR_PAGE0),
    /* TE line enabled as ST does; the TE output stays off, TEON is never
     * sent */
    SEQ(NT35510_P0_DOPCTR,
        NT35510_DOPCTR_0_RAMKP | NT35510_DOPCTR_0_DSITE |
        NT35510_DOPCTR_0_DSIG | NT35510_DOPCTR_0_DSIM |
        NT35510_DOPCTR_0_EOTP | NT35510_DOPCTR_0_N565,
        0x00),
    /* source hold time: 1.5 us */
    SEQ(NT35510_P0_SDHDTCTR, 0x03),
    /* resolution */
    SEQ(NT35510_P0_DPRSLCTR, NT35510_DPRSLCTR_480X800),
    /* gate EQ: 0 us */
    SEQ(NT35510_P0_GSEQCTR, 0x00, 0x00),
    /* source EQ: mode 2, 1 us per step */
    SEQ(NT35510_P0_SDEQCTR, 0x01, 0x02, 0x02, 0x02),
    /* inversion: 2-dot */
    SEQ(NT35510_P0_INVCTR, 0x00, 0x00, 0x00),
    /* gate overlap mode, R/L swap */
    SEQ(NT35510_P0_DPMCTR12, 0x03, 0x00, 0x00),
    /* off color in the vertical porch */
    SEQ(NT35510_P0_SDVPCTR, 0x01),
};

/* 800x480: rows and columns exchanged */
static const _seq_entry_t _landscape_seq[] = {
    SEQ(NT35510_CMD_MADCTL, NT35510_MADCTL_MX | NT35510_MADCTL_MV),
    SEQ(NT35510_CMD_CASET, 0x00, 0x00, 0x03, 0x1f),
    SEQ(NT35510_CMD_RASET, 0x00, 0x00, 0x01, 0xdf),
};

/* 480x800: the native orientation of the panel */
static const _seq_entry_t _portrait_seq[] = {
    SEQ(NT35510_CMD_MADCTL, 0x00),
    SEQ(NT35510_CMD_CASET, 0x00, 0x00, 0x01, 0xdf),
    SEQ(NT35510_CMD_RASET, 0x00, 0x00, 0x03, 0x1f),
};

/* brightness settings, then the display itself */
static const _seq_entry_t _on_seq[] = {
    SEQ(NT35510_CMD_WRCTRLD,
        NT35510_WRCTRLD_BCTRL | NT35510_WRCTRLD_DD | NT35510_WRCTRLD_BL),
    SEQ(NT35510_CMD_WRCABC, NT35510_WRCABC_STILL_MODE),
    SEQ(NT35510_CMD_WRCABCMB, 0xff), /* CABC never dims below full brightness */
    SEQ(NT35510_CMD_DISPON),
    /* start taking the frames from the video stream */
    SEQ(NT35510_CMD_RAMWR),
};

static int _write(const nt35510_t *dev, uint8_t cmd, const uint8_t *params,
                  size_t len)
{
    return dsi_dcs_write(dev->params->dsi, dev->params->channel, cmd, params,
                         len);
}

static int _write_seq(const nt35510_t *dev, const _seq_entry_t *seq,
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

static void _reset(const nt35510_t *dev)
{
    if (!gpio_is_valid(dev->params->rst_pin)) {
        return;
    }
    gpio_init(dev->params->rst_pin, GPIO_OUT);
    gpio_clear(dev->params->rst_pin);
    ztimer_sleep(ZTIMER_MSEC, NT35510_RESET_PULSE_MS);
    gpio_set(dev->params->rst_pin);
    ztimer_sleep(ZTIMER_MSEC, NT35510_RESET_WAIT_MS);
}

static int _check_id(const nt35510_t *dev)
{
    uint8_t id;
    int res = dsi_dcs_read(dev->params->dsi, dev->params->channel,
                           NT35510_CMD_RDID2, &id, 1);

    if (res < 0) {
        return res;
    }
    if (id != NT35510_ID2) {
        DEBUG("[nt35510] unexpected ID2 0x%02x\n", id);
        return -ENODEV;
    }
    return 0;
}

/* video burst mode with 24-bit color, the commands in low-power mode */
static int _attach(const nt35510_t *dev)
{
    const nt35510_params_t *p = dev->params;
    const dsi_device_t device = {
        .timings = {
            .hactive = p->landscape ? NT35510_HEIGHT : NT35510_WIDTH,
            .hfp = NT35510_HFP,
            .hbp = NT35510_HBP,
            .hsync = NT35510_HSYNC,
            .vactive = p->landscape ? NT35510_WIDTH : NT35510_HEIGHT,
            .vfp = NT35510_VFP,
            .vbp = NT35510_VBP,
            .vsync = NT35510_VSYNC,
        },
        .pixfmt = DSI_PIXFMT_RGB888,
        .mode_flags = DSI_MODE_VIDEO | DSI_MODE_VIDEO_BURST | DSI_MODE_LPM,
        .lanes = p->lanes,
    };

    return dsi_attach(p->dsi, p->channel, &device);
}

static int _set_brightness(const nt35510_t *dev, uint8_t level)
{
    return _write(dev, NT35510_CMD_WRDISBV, &level, 1);
}

static int _setup(const nt35510_t *dev)
{
    int res = _write_seq(dev, _setup_seq, ARRAY_SIZE(_setup_seq));

    if (res < 0) {
        return res;
    }

    ztimer_sleep(ZTIMER_MSEC, NT35510_MADCTL_DELAY_MS);

    if (dev->params->landscape) {
        res = _write_seq(dev, _landscape_seq, ARRAY_SIZE(_landscape_seq));
    }
    else {
        res = _write_seq(dev, _portrait_seq, ARRAY_SIZE(_portrait_seq));
    }
    if (res < 0) {
        return res;
    }

    res = _write(dev, NT35510_CMD_SLPOUT, NULL, 0);
    if (res < 0) {
        return res;
    }
    ztimer_sleep(ZTIMER_MSEC, NT35510_SLPOUT_DELAY_MS);

    /* the DSI host streams 24-bit color; ST also sends COLMOD before
     * MADCTL, which this panel does not need */
    res = _write(dev, NT35510_CMD_COLMOD,
                 (const uint8_t[]){ NT35510_COLMOD_RGB888 }, 1);
    if (res < 0) {
        return res;
    }

    res = _set_brightness(dev, dev->params->brightness);
    if (res < 0) {
        return res;
    }

    return _write_seq(dev, _on_seq, ARRAY_SIZE(_on_seq));
}

static int _init(const nt35510_t *dev)
{
    const nt35510_params_t *p = dev->params;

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

int nt35510_init(nt35510_t *dev, const nt35510_params_t *params)
{
    assert(dev && params);

    dev->params = params;

    _reset(dev);

    dsi_acquire(params->dsi);
    int res = _init(dev);
    dsi_release(params->dsi);

    return res;
}

int nt35510_set_brightness(const nt35510_t *dev, uint8_t level)
{
    assert(dev);

    dsi_acquire(dev->params->dsi);
    int res = _set_brightness(dev, level);
    dsi_release(dev->params->dsi);

    return res;
}
