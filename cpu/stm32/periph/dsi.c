/*
 * SPDX-FileCopyrightText: 2026 Luis A. Ruiz
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     cpu_stm32
 * @{
 *
 * @file
 * @brief       Low-level DSI host driver implementation
 *
 * The initialization sequences follow RM0410 and were cross-checked against
 * ST's STM32CubeF7 HAL.
 *
 * @author      Luis A. Ruiz <luisan00@hotmail.com>
 *
 * @}
 */

#include <assert.h>
#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "busy_wait.h"
#include "cpu.h"
#include "board.h"
#include "macros/math.h"
#include "macros/utils.h"
#include "periph/dsi.h"
#include "periph_conf.h"
#include "periph_cpu.h"
#include "timex.h"

#define ENABLE_DEBUG        0
#include "debug.h"

#ifndef LCD_SCREEN_WIDTH
#  error "periph_dsi: the board has to define LCD_SCREEN_WIDTH"
#endif

#ifndef LCD_SCREEN_HEIGHT
#  error "periph_dsi: the board has to define LCD_SCREEN_HEIGHT"
#endif

/* data lanes of the DSI host (RM0410 DSI_PCONFR NL) */
#define DSI_LANES_MAX               (2U)

/* virtual channel IDs are 2 bits wide (RM0410 DSI_GHCR VCID) */
#define DSI_VCID_MAX                (3U)

/* polling bound, over the two frames a read can wait with the video on,
 * and the polling step */
#define DSI_TIMEOUT_US              (100U * US_PER_MS)
#define DSI_POLL_US                 (1U)

/* ST's HAL waits 1 ms before it reads the PLL lock flag (at least 400 us,
 * says its comment) */
#define DSI_PLL_LOCK_DELAY_US       (1000U)

/* DSI PLL ranges of RM0410 20.12.5: the WRPCR fields, then frequencies in
 * kHz */
#define DSI_PLL_NDIV_MIN            (10U)
#define DSI_PLL_NDIV_MAX            (125U)
#define DSI_PLL_IDF_MIN             (1U)
#define DSI_PLL_IDF_MAX             (7U)
#define DSI_PLL_ODF_MAX             (3U)       /* log2 of the divider 8 */
#define DSI_PLL_IN_MIN_KHZ          (8000U)    /* CLKIN / IDF */
#define DSI_PLL_IN_MAX_KHZ          (50000U)
#define DSI_PLL_VCO_MIN_KHZ         (500000U)
#define DSI_PLL_VCO_MAX_KHZ         (1000000U)
#define DSI_PLL_OUT_MIN_KHZ         (31250U)    /* PHI, the HS bit clock */
#define DSI_PLL_OUT_MAX_KHZ         (500000U)

/* TX escape clock: RM0410 (DSI_CCR) asks for around 20 MHz, kept below */
#define DSI_TX_ESC_CLK_MAX_KHZ      (20000U)

/* largest low-power command in a vertical blanking line, in bytes, as in
 * ST's BSP */
#define DSI_LP_CMD_SIZE             (16U)

/* VMCR video mode type: burst mode */
#define DSI_VID_MODE_BURST          (DSI_VMCR_VMT1)

/* color coding: 24-bit RGB888 */
#define DSI_COLOR_RGB888            (5U)

/* the device modes this host supports, all of them needed */
#define DSI_MODES_SUPPORTED         (DSI_MODE_VIDEO | DSI_MODE_VIDEO_BURST | \
                                     DSI_MODE_LPM)

static int _wait_flag(const volatile uint32_t *reg, uint32_t mask,
                      uint32_t set)
{
    for (unsigned i = 0; i < DSI_TIMEOUT_US; i++) {
        if ((*reg & mask) == (set ? mask : 0)) {
            return 0;
        }
        busy_wait_us(DSI_POLL_US);
    }
    return -ETIMEDOUT;
}

/* PLL input after the input divider */
static uint32_t _pll_in_khz(const dsi_conf_t *conf)
{
    return (CONFIG_CLOCK_HSE / KHZ(1)) / conf->pll_idf;
}

static uint32_t _lane_byte_clk_khz(const dsi_conf_t *conf)
{
    /* F_PHY = (HSE / IDF) * NDIV / (1 << ODF), lane byte clock = F_PHY / 8 */
    return _pll_in_khz(conf) * conf->pll_ndiv / (1UL << conf->pll_odf) / 8;
}

static void _config_video_mode(const dsi_conf_t *conf, uint8_t channel,
                               const dsi_timings_t *timings)
{
    const uint32_t lbc = _lane_byte_clk_khz(conf);
    const uint32_t pclk = conf->pixel_clk_khz;

    /* burst mode: one packet per line, no chunks, largest null packet */
    DSI->VMCR = (DSI->VMCR & ~DSI_VMCR_VMT) | DSI_VID_MODE_BURST;
    DSI->VPCR = timings->hactive;
    DSI->VCCR = 0;
    DSI->VNPCR = 0xFFF;

    /* virtual channel of the LTDC traffic */
    DSI->LVCIDR = channel;

    /* control signal polarities: all active high */
    DSI->LPCR &= ~(DSI_LPCR_DEP | DSI_LPCR_VSP | DSI_LPCR_HSP);

    /* 24-bit color on host and wrapper */
    DSI->LCOLCR = (DSI->LCOLCR & ~DSI_LCOLCR_COLC) | DSI_COLOR_RGB888;
    DSI->WCFGR = (DSI->WCFGR & ~DSI_WCFGR_COLMUX) |
                 (DSI_COLOR_RGB888 << DSI_WCFGR_COLMUX_Pos);

    /* horizontal timings, converted from pixel clock to lane byte clock
     * units; vertical timings are in lines */
    DSI->VHSACR = (timings->hsync * lbc) / pclk;
    DSI->VHBPCR = (timings->hbp * lbc) / pclk;
    DSI->VLCR = ((timings->hactive + timings->hsync + timings->hbp +
                  timings->hfp) * lbc) / pclk;
    DSI->VVSACR = timings->vsync;
    DSI->VVBPCR = timings->vbp;
    DSI->VVFPCR = timings->vfp;
    DSI->VVACR = timings->vactive;

    /*
     * with the video on, commands go in low-power mode (LPCE) and the lanes
     * may return to low power in every blanking period; a command takes up
     * to DSI_LP_CMD_SIZE bytes of a vertical blanking line and none of an
     * active line (VLPSIZE 0)
     */
    DSI->VMCR |= DSI_VMCR_LPCE | DSI_VMCR_LPHFPE | DSI_VMCR_LPHBPE |
                 DSI_VMCR_LPVAE | DSI_VMCR_LPVFPE | DSI_VMCR_LPVBPE |
                 DSI_VMCR_LPVSAE;
    DSI->LPMCR = (DSI_LP_CMD_SIZE << DSI_LPMCR_LPSIZE_Pos);
}

/* leaves the host in reset with its clock off after a failed init */
static int _init_failed(const dsi_conf_t *conf)
{
    RCC->APB2RSTR |= RCC_APB2RSTR_DSIRST;
    RCC->APB2RSTR &= ~RCC_APB2RSTR_DSIRST;
    periph_clk_dis(APB2, conf->rcc_mask);
    return -ETIMEDOUT;
}

int dsi_init(dsi_t host)
{
    assert(host < DSI_NUMOF);

    const dsi_conf_t *conf = &dsi_config[host];

    DEBUG("[dsi] init\n");

    assert((conf->pll_ndiv >= DSI_PLL_NDIV_MIN) &&
           (conf->pll_ndiv <= DSI_PLL_NDIV_MAX));
    assert((conf->pll_idf >= DSI_PLL_IDF_MIN) &&
           (conf->pll_idf <= DSI_PLL_IDF_MAX));
    assert(conf->pll_odf <= DSI_PLL_ODF_MAX);
    assert((_pll_in_khz(conf) >= DSI_PLL_IN_MIN_KHZ) &&
           (_pll_in_khz(conf) <= DSI_PLL_IN_MAX_KHZ));
    assert((_pll_in_khz(conf) * 2 * conf->pll_ndiv >= DSI_PLL_VCO_MIN_KHZ) &&
           (_pll_in_khz(conf) * 2 * conf->pll_ndiv <= DSI_PLL_VCO_MAX_KHZ));
    assert((_lane_byte_clk_khz(conf) * 8 >= DSI_PLL_OUT_MIN_KHZ) &&
           (_lane_byte_clk_khz(conf) * 8 <= DSI_PLL_OUT_MAX_KHZ));
    assert((conf->lanes >= 1) && (conf->lanes <= DSI_LANES_MAX));

    periph_clk_en(APB2, conf->rcc_mask);

    /* start from the reset state of the host and its wrapper */
    RCC->APB2RSTR |= RCC_APB2RSTR_DSIRST;
    RCC->APB2RSTR &= ~RCC_APB2RSTR_DSIRST;

    /* enable the D-PHY voltage regulator */
    DSI->WRPCR |= DSI_WRPCR_REGEN;
    if (_wait_flag(&DSI->WISR, DSI_WISR_RRS, 1) < 0) {
        DEBUG("[dsi] init: regulator not ready\n");
        return _init_failed(conf);
    }

    /* configure and enable the DSI PLL */
    DSI->WRPCR &= ~(DSI_WRPCR_PLL_NDIV | DSI_WRPCR_PLL_IDF | DSI_WRPCR_PLL_ODF);
    DSI->WRPCR |= (conf->pll_ndiv << DSI_WRPCR_PLL_NDIV_Pos) |
                  (conf->pll_idf << DSI_WRPCR_PLL_IDF_Pos) |
                  (conf->pll_odf << DSI_WRPCR_PLL_ODF_Pos);
    DSI->WRPCR |= DSI_WRPCR_PLLEN;
    busy_wait_us(DSI_PLL_LOCK_DELAY_US);
    if (_wait_flag(&DSI->WISR, DSI_WISR_PLLLS, 1) < 0) {
        DEBUG("[dsi] init: PLL not locked\n");
        return _init_failed(conf);
    }

    /* enable the host to configure the D-PHY */
    DSI->CR |= DSI_CR_EN;

    /* TX escape clock: lane byte clock / div; the dividers 0 and 1 stop
     * the clock */
    uint32_t esc_div = MAX(DIV_ROUND_UP(_lane_byte_clk_khz(conf),
                                        DSI_TX_ESC_CLK_MAX_KHZ), 2U);
    DSI->CCR = (DSI->CCR & ~DSI_CCR_TXECKDIV) | (esc_div & DSI_CCR_TXECKDIV);

    /* D-PHY clock and digital section enable */
    DSI->PCTLR |= DSI_PCTLR_DEN;
    DSI->PCTLR |= DSI_PCTLR_CKE;

    /*
     * number of data lanes, then wait for the PHY to report them stopped;
     * the stop wait time (SW_TIME) and the transition times (DLTCR, CLTCR)
     * stay at their reset values, as in ST's BSP for this kind of panel
     */
    DSI->PCONFR = (DSI->PCONFR & ~DSI_PCONFR_NL) | (conf->lanes - 1);
    uint32_t stopped = DSI_PSR_PSS0 | DSI_PSR_PSSC;
    if (conf->lanes == 2) {
        stopped |= DSI_PSR_PSS1;
    }
    if (_wait_flag(&DSI->PSR, stopped, 1) < 0) {
        DEBUG("[dsi] init: lanes not in stop state\n");
        return _init_failed(conf);
    }

    /* high-speed mode bit period in 0.25 ns units:
     * UIX4 = 4000000 * IDF * (1 << ODF) / (HSE_kHz * NDIV) */
    uint32_t uix4 = (4000000U * conf->pll_idf * (1UL << conf->pll_odf)) /
                    ((CONFIG_CLOCK_HSE / KHZ(1)) * conf->pll_ndiv);
    DSI->WPCR[0] = (DSI->WPCR[0] & ~DSI_WPCR0_UIX4) | uix4;

    /* no error interrupts */
    DSI->IER[0] = 0;
    DSI->IER[1] = 0;

    /* the host is configured disabled */
    DSI->CR &= ~DSI_CR_EN;

    /* clock lane: high-speed, no automatic control */
    DSI->CLCR = (DSI->CLCR & ~(DSI_CLCR_DPCC | DSI_CLCR_ACR)) | DSI_CLCR_DPCC;

    /* bus-turn-around requests, needed for the reads */
    DSI->PCR |= DSI_PCR_BTAE;

    /* with the video on, reads start only in gaps of max_read_time_us
     * (RM0410 20.9.4) */
    const uint32_t lbc = _lane_byte_clk_khz(conf);
    assert(conf->max_read_time_us <= DSI_DLTCR_MRD_TIME * 1000UL / lbc);
    DSI->DLTCR = (DSI->DLTCR & ~DSI_DLTCR_MRD_TIME) |
                 (conf->max_read_time_us * lbc / 1000);

    /* command mode until dsi_attach(): packets go out at once, in low-power
     * mode as with the video on */
    DSI->CMCR |= DSI_CMCR_DSW0TX | DSI_CMCR_DSW1TX | DSI_CMCR_DLWTX |
                 DSI_CMCR_DSR0TX | DSI_CMCR_MRDPS;
    DSI->MCR |= DSI_MCR_CMDM;
    DSI->WCFGR |= DSI_WCFGR_DSIM;
    DSI->CR |= DSI_CR_EN;

    return 0;
}

static int _wait_cmd_fifo_empty(void)
{
    return _wait_flag(&DSI->GPSR, DSI_GPSR_CMDFE, 1);
}

int dsi_attach(dsi_t host, uint8_t channel, const dsi_device_t *device)
{
    assert((host < DSI_NUMOF) && (channel <= DSI_VCID_MAX) && device);

    const dsi_conf_t *conf = &dsi_config[host];

    /* video burst mode with 24-bit color and the commands in low-power
     * mode, with the active area of the LTDC framebuffer */
    if (((device->mode_flags & DSI_MODES_SUPPORTED) != DSI_MODES_SUPPORTED) ||
        (device->pixfmt != DSI_PIXFMT_RGB888) ||
        (device->lanes != conf->lanes) ||
        (device->timings.hactive != LCD_SCREEN_WIDTH) ||
        (device->timings.vactive != LCD_SCREEN_HEIGHT)) {
        return -ENOTSUP;
    }

    DEBUG("[dsi] attach on channel %u\n", (unsigned)channel);

    /* let the packets sent before go out, then set the video up while the
     * host is stopped */
    if (_wait_cmd_fifo_empty() < 0) {
        return -ETIMEDOUT;
    }
    DSI->CR &= ~DSI_CR_EN;
    _config_video_mode(conf, channel, &device->timings);

    /* the LTDC streams the frames with the same timings and its syncs
     * active high, like the ones of the host (AN4860) */
    const ltdc_timing_t timing = {
        .hsync = device->timings.hsync,
        .vsync = device->timings.vsync,
        .hbp = device->timings.hbp,
        .hfp = device->timings.hfp,
        .vbp = device->timings.vbp,
        .vfp = device->timings.vfp,
        .hsync_pol_high = true,
        .vsync_pol_high = true,
    };
    ltdc_init_timing(&timing);

    /* switch the host and the wrapper to video mode, then stream */
    DSI->MCR &= ~DSI_MCR_CMDM;
    DSI->WCFGR &= ~DSI_WCFGR_DSIM;
    DSI->CR |= DSI_CR_EN;
    DSI->WCR |= DSI_WCR_DSIEN;

    return 0;
}

int dsi_detach(dsi_t host, uint8_t channel)
{
    assert((host < DSI_NUMOF) && (channel <= DSI_VCID_MAX));
    (void)host;
    (void)channel;

    DEBUG("[dsi] detach\n");

    /* the packets sent before go out in the next vertical blanking */
    if (_wait_cmd_fifo_empty() < 0) {
        return -ETIMEDOUT;
    }

    /* stop the host and the wrapper, then back to the command mode of
     * dsi_init(); the LTDC keeps running */
    DSI->CR &= ~DSI_CR_EN;
    DSI->WCR &= ~DSI_WCR_DSIEN;
    DSI->MCR |= DSI_MCR_CMDM;
    DSI->WCFGR |= DSI_WCFGR_DSIM;
    DSI->CR |= DSI_CR_EN;

    return 0;
}

static void _packet_header(uint8_t channel, uint8_t type, uint8_t data0,
                           uint8_t data1)
{
    DSI->GHCR = (type << DSI_GHCR_DT_Pos) | (channel << DSI_GHCR_VCID_Pos) |
                (data0 << DSI_GHCR_WCLSB_Pos) | (data1 << DSI_GHCR_WCMSB_Pos);
}

static int _payload_write(uint32_t word)
{
    if (_wait_flag(&DSI->GPSR, DSI_GPSR_PWRFF, 0) < 0) {
        return -ETIMEDOUT;
    }
    DSI->GPDR = word;
    return 0;
}

static int _write_short(uint8_t channel, uint8_t type, uint8_t data0,
                        uint8_t data1)
{
    if (_wait_cmd_fifo_empty() < 0) {
        return -ETIMEDOUT;
    }
    _packet_header(channel, type, data0, data1);
    return 0;
}

/* long packet with @p first as the first payload byte, then @p data */
static int _write_long(uint8_t channel, uint8_t type, uint8_t first,
                       const uint8_t *data, size_t len)
{
    /* the word count of the packet is 16 bits wide, the first byte
     * included */
    if (len >= UINT16_MAX) {
        return -EINVAL;
    }

    if (_wait_cmd_fifo_empty() < 0) {
        return -ETIMEDOUT;
    }

    uint32_t word = first;
    size_t count = (len < 3) ? len : 3;
    for (size_t i = 0; i < count; i++) {
        word |= (uint32_t)data[i] << (8 * (i + 1));
    }
    if (_payload_write(word) < 0) {
        return -ETIMEDOUT;
    }

    size_t sent = count;
    while (sent < len) {
        count = ((len - sent) < 4) ? (len - sent) : 4;
        word = 0;
        for (size_t i = 0; i < count; i++) {
            word |= (uint32_t)data[sent + i] << (8 * i);
        }
        if (_payload_write(word) < 0) {
            return -ETIMEDOUT;
        }
        sent += count;
    }

    _packet_header(channel, type, (len + 1) & 0xff, ((len + 1) >> 8) & 0xff);
    return 0;
}

static int _read(uint8_t channel, uint8_t cmd, uint8_t *dest, size_t len)
{
    /* drop what an earlier read may have left: words in the read FIFO and
     * error flags (ISR1 is cleared by reading it) */
    while (!(DSI->GPSR & DSI_GPSR_PRDFE)) {
        (void)DSI->GPDR;
    }
    (void)DSI->ISR[1];

    if (_wait_cmd_fifo_empty() < 0) {
        return -ETIMEDOUT;
    }
    _packet_header(channel, DSI_DT_DCS_READ, cmd, 0);

    size_t received = 0;
    for (unsigned i = 0; (i < DSI_TIMEOUT_US) && (received < len); i++) {
        if (!(DSI->GPSR & DSI_GPSR_PRDFE)) {
            uint32_t word = DSI->GPDR;
            size_t count = ((len - received) < 4) ? (len - received) : 4;
            for (size_t j = 0; j < count; j++) {
                dest[received++] = word >> (8 * j);
            }
            continue;
        }
        /* packet size error: the answer was incomplete or corrupted */
        if (!(DSI->GPSR & DSI_GPSR_RCB) && (DSI->ISR[1] & DSI_ISR1_PSE)) {
            return -EIO;
        }
        busy_wait_us(DSI_POLL_US);
    }

    return (received == len) ? 0 : -ETIMEDOUT;
}

int dsi_transfer(dsi_t host, uint8_t channel, const dsi_packet_t *packet)
{
    assert((host < DSI_NUMOF) && (channel <= DSI_VCID_MAX) && packet);
    assert(packet->tx || (packet->tx_len == 0));
    assert(packet->rx || (packet->rx_len == 0));
    (void)host;

    const uint8_t *tx = packet->tx;
    const bool no_answer = (packet->rx_len == 0);

    switch (packet->type) {
    case DSI_DT_DCS_SHORT_WRITE:
        if ((packet->tx_len != 0) || !no_answer) {
            return -EINVAL;
        }
        return _write_short(channel, packet->type, packet->cmd, 0);
    case DSI_DT_DCS_SHORT_WRITE_PARAM:
        if ((packet->tx_len != 1) || !no_answer) {
            return -EINVAL;
        }
        return _write_short(channel, packet->type, packet->cmd, tx[0]);
    case DSI_DT_SET_MAX_RETURN_PACKET_SIZE:
        /* the size, 16 bits, LSB first */
        if ((packet->tx_len != sizeof(uint16_t)) || !no_answer) {
            return -EINVAL;
        }
        return _write_short(channel, packet->type, tx[0], tx[1]);
    case DSI_DT_DCS_LONG_WRITE:
        if (!no_answer) {
            return -EINVAL;
        }
        return _write_long(channel, packet->type, packet->cmd, tx,
                           packet->tx_len);
    case DSI_DT_DCS_READ:
        if ((packet->tx_len != 0) || no_answer) {
            return -EINVAL;
        }
        return _read(channel, packet->cmd, packet->rx, packet->rx_len);
    default:
        return -ENOTSUP;
    }
}
