/*
 * SPDX-FileCopyrightText: 2026 Luis A. Ruiz
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @defgroup    drivers_periph_dsi DSI
 * @ingroup     drivers_periph
 * @brief       Low-level MIPI DSI host peripheral driver
 *
 * This interface defines an abstraction for the MIPI Display Serial
 * Interface (DSI) host of a CPU, which drives display panels and bridges,
 * the devices, over a clock lane and one or more data lanes. It follows the
 * DSI host operations of Linux (include/drm/drm_mipi_dsi.h) and Zephyr
 * (include/zephyr/drivers/mipi_dsi.h): attach a device, transfer packets,
 * detach the device.
 *
 * The devices on a host use distinct virtual channels, so the host is a
 * shared resource. Like an SPI or I2C bus, it is acquired with
 * dsi_acquire() before use and released with dsi_release() afterwards.
 *
 * # Usage
 *
 * A device driver, typically a panel driver, uses the host in three steps:
 *
 * 1. dsi_init() powers the host up. Packets go out at once in low-power
 *    mode, so the driver can, for example, check the device ID.
 * 2. dsi_attach() gives the host the description of the device. For a video
 *    mode device, the host starts streaming the frames of the CPU's video
 *    source, e.g. a display controller that reads a framebuffer, with the
 *    timings and the pixel format of the device. From then on, packets go
 *    out in the blanking periods of the video.
 * 3. dsi_detach() stops the video, and the host is back in the state that
 *    dsi_init() leaves.
 *
 * dsi_dcs_write() and dsi_dcs_read() send Display Command Set (DCS)
 * commands, and dsi_transfer() sends any packet type the host supports.
 *
 * The frames are drawn through the interface of the video source, not
 * through this one.
 *
 * @{
 * @file
 * @brief       Low-level DSI host peripheral driver interface definition
 *
 * @author      Luis A. Ruiz <luisan00@hotmail.com>
 */

#include <stddef.h>
#include <stdint.h>

#include "periph_cpu.h"
#include "periph_conf.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   Default DSI host access macro
 */
#ifndef DSI_DEV
#define DSI_DEV(x)          (x)
#endif

/**
 * @brief   Default DSI host undefined value
 */
#ifndef DSI_UNDEF
#define DSI_UNDEF           (UINT_FAST8_MAX)
#endif

/**
 * @brief   Default dsi_t type definition
 */
#ifndef HAVE_DSI_T
typedef uint_fast8_t dsi_t;
#endif

/**
 * @name    DSI data types of the packets sent with dsi_transfer()
 *
 * Values of the MIPI DSI specification, as Linux
 * (include/video/mipi_display.h) and Zephyr
 * (include/zephyr/display/mipi_display.h) define them.
 * @{
 */
/** DCS short write, no parameter */
#define DSI_DT_DCS_SHORT_WRITE              (0x05)
/** DCS short write, one parameter */
#define DSI_DT_DCS_SHORT_WRITE_PARAM        (0x15)
/** DCS read, no parameter */
#define DSI_DT_DCS_READ                     (0x06)
/** Set maximum return packet size, two parameters (LSB first) */
#define DSI_DT_SET_MAX_RETURN_PACKET_SIZE   (0x37)
/** DCS long write */
#define DSI_DT_DCS_LONG_WRITE               (0x39)
/** @} */

/**
 * @name    DSI device mode flags
 *
 * The bit positions are the ones of Linux and Zephyr.
 * @{
 */
/** video mode */
#define DSI_MODE_VIDEO              (1U << 0)
/** video burst mode */
#define DSI_MODE_VIDEO_BURST        (1U << 1)
/** video pulse mode: non-burst, with sync pulses instead of sync events */
#define DSI_MODE_VIDEO_SYNC_PULSE   (1U << 2)
/** send the packets in low-power mode */
#define DSI_MODE_LPM                (1U << 11)
/** @} */

/**
 * @brief   Pixel formats of the video stream, in the order of Linux and
 *          Zephyr
 */
typedef enum {
    DSI_PIXFMT_RGB888,          /**< 24 bits per pixel */
    DSI_PIXFMT_RGB666,          /**< 18 bits per pixel, in 3 bytes */
    DSI_PIXFMT_RGB666_PACKED,   /**< 18 bits per pixel, packed */
    DSI_PIXFMT_RGB565,          /**< 16 bits per pixel */
} dsi_pixfmt_t;

/**
 * @brief   Video timings: pixels for the horizontal ones, lines for the
 *          vertical ones
 */
typedef struct {
    uint16_t hactive;           /**< active pixels of a line */
    uint16_t hfp;               /**< horizontal front porch */
    uint16_t hbp;               /**< horizontal back porch */
    uint16_t hsync;             /**< horizontal sync length */
    uint16_t vactive;           /**< active lines of a frame */
    uint16_t vfp;               /**< vertical front porch */
    uint16_t vbp;               /**< vertical back porch */
    uint16_t vsync;             /**< vertical sync length */
} dsi_timings_t;

/**
 * @brief   Description of a DSI device, given to dsi_attach()
 */
typedef struct {
    dsi_timings_t timings;      /**< video timings, for a video mode device */
    dsi_pixfmt_t pixfmt;        /**< pixel format of the video stream */
    uint16_t mode_flags;        /**< DSI_MODE_* flags */
    uint8_t lanes;              /**< number of data lanes the device uses */
} dsi_device_t;

/**
 * @brief   DSI packet, sent with dsi_transfer()
 */
typedef struct {
    uint8_t type;               /**< data type, see DSI_DT_* */
    uint8_t cmd;                /**< DCS command, for the DCS data types */
    const void *tx;             /**< parameters, may be NULL if tx_len is 0 */
    size_t tx_len;              /**< number of parameters */
    void *rx;                   /**< buffer for the answer of a read */
    size_t rx_len;              /**< number of bytes to read */
} dsi_packet_t;

/**
 * @brief   Initialize the given DSI host
 *
 * Powers the host and its lanes up and leaves it ready to send packets at
 * once in low-power mode. Calling it again starts the host over, which
 * detaches the attached devices.
 *
 * Unlike SPI and I2C buses, the host is not initialized at boot, as it
 * powers the physical layer up: the device driver initializes it.
 *
 * @pre     the host is acquired
 *
 * @param[in] host      DSI host to initialize
 *
 * @retval  0           on success
 * @retval  -ETIMEDOUT  the host or its lanes did not get ready
 */
int dsi_init(dsi_t host);

/**
 * @brief   Get exclusive access to the given DSI host
 *
 * Blocks until the host is free.
 *
 * @pre     @p host is valid, otherwise an assertion blows up (if assertions
 *          are enabled)
 *
 * @param[in] host      DSI host to access
 */
void dsi_acquire(dsi_t host);

/**
 * @brief   Release the given DSI host
 *
 * @param[in] host      DSI host to release
 */
void dsi_release(dsi_t host);

/**
 * @brief   Attach a device to the given DSI host
 *
 * For a video mode device (@ref DSI_MODE_VIDEO), the host starts streaming
 * the frames of the CPU's video source with the timings and the pixel
 * format of the device. From then on, packets go out in the blanking
 * periods of the video. The packets sent before go out first. @p device is
 * only read during the call.
 *
 * @pre     the host is acquired and initialized
 *
 * @param[in] host      DSI host
 * @param[in] channel   virtual channel of the device [0..3]
 * @param[in] device    description of the device
 *
 * @retval  0           on success
 * @retval  -ENOTSUP    the host does not support the mode, the pixel
 *                      format, the number of lanes or the timings of the
 *                      device
 * @retval  -ETIMEDOUT  a packet sent before did not go out in time
 */
int dsi_attach(dsi_t host, uint8_t channel, const dsi_device_t *device);

/**
 * @brief   Detach the device on the given virtual channel
 *
 * Stops the video stream of a video mode device once the packets sent
 * before have gone out. The host is back in the state that dsi_init()
 * leaves, so packets go out at once again.
 *
 * @pre     the host is acquired and the device is attached
 *
 * @param[in] host      DSI host
 * @param[in] channel   virtual channel of the device [0..3]
 *
 * @retval  0           on success
 * @retval  -ETIMEDOUT  a packet sent before did not go out in time
 */
int dsi_detach(dsi_t host, uint8_t channel);

/**
 * @brief   Send a packet and, for a read, receive the answer
 *
 * Before dsi_attach() the packet goes out at once. With a video stream it
 * goes out in a blanking period, so a read can take up to a frame period,
 * and some hosts hold the video source back meanwhile: read the device
 * before dsi_attach() where possible.
 *
 * @pre     the host is acquired and initialized
 *
 * @param[in] host      DSI host
 * @param[in] channel   virtual channel of the device [0..3]
 * @param[in] packet    packet to send, and the buffer for a read
 *
 * @retval  0           on success
 * @retval  -ENOTSUP    the host does not support the data type
 * @retval  -EINVAL     the lengths do not fit the data type
 * @retval  -ETIMEDOUT  the packet did not go out or the answer did not come
 *                      in time
 * @retval  -EIO        the answer was incomplete or corrupted
 */
int dsi_transfer(dsi_t host, uint8_t channel, const dsi_packet_t *packet);

/**
 * @brief   Send a DCS command
 *
 * Uses a short write for up to one parameter and a long write otherwise.
 *
 * @pre     the host is acquired and initialized
 *
 * @param[in] host      DSI host
 * @param[in] channel   virtual channel of the device [0..3]
 * @param[in] cmd       DCS command
 * @param[in] params    parameters, may be NULL if @p len is 0
 * @param[in] len       number of parameters
 *
 * @retval  0           on success
 * @retval  <0          as dsi_transfer()
 */
int dsi_dcs_write(dsi_t host, uint8_t channel, uint8_t cmd,
                  const void *params, size_t len);

/**
 * @brief   Read with a DCS command
 *
 * When @p len is above one, the maximum return packet size is set to
 * @p len first, as a device may answer a single byte otherwise.
 *
 * @pre     the host is acquired and initialized
 *
 * @param[in]  host     DSI host
 * @param[in]  channel  virtual channel of the device [0..3]
 * @param[in]  cmd      DCS command
 * @param[out] data     buffer for the answer
 * @param[in]  len      number of bytes to read, at least 1
 *
 * @retval  0           on success
 * @retval  <0          as dsi_transfer()
 */
int dsi_dcs_read(dsi_t host, uint8_t channel, uint8_t cmd,
                 void *data, size_t len);

#ifdef __cplusplus
}
#endif

/** @} */
