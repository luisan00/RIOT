## About

This is a manual test application for the DSI host peripheral driver. Its
shell initializes a host and sends DCS reads and writes to the device on a
virtual channel. If the board defines `LCD_RST_PIN`, the reset of its
display panel, the application pulses it at startup, as the panel answers
only after a reset pulse.

## Usage

```
init <host>
read <host> <channel> <cmd> <len>
write <host> <channel> <cmd> [params]
```

The numbers can be decimal or hexadecimal with the `0x` prefix. A read takes
up to 16 bytes and a write up to 16 parameters.

## Example

On the STM32F769I-DISCO with the MB1166-A09 display board, the NT35510 panel
answers on the virtual channel 0. This reads its ID (RDDID), then its power
mode (RDDPM) before and after the sleep out command (SLPOUT).

```
> init 0
dsi_init: 0
> read 0 0 0x04 3
dsi_dcs_read: 0x00 0x80 0x00
> read 0 0 0x0a 1
dsi_dcs_read: 0x08
> write 0 0 0x11
dsi_dcs_write: 0
> read 0 0 0x0a 1
dsi_dcs_read: 0x98
```

A read on a channel without a device times out with `-ETIMEDOUT` (-116 with
newlib).
