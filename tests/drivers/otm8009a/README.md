## About

This is a manual test application for the OTM8009A DSI display panel
driver. It runs on the STM32F469I-DISCO up to board revision B03, and draws
into the framebuffer of the LTDC, the video source of the DSI host.

## Usage

```sh
make -C tests/drivers/otm8009a flash term
```

## Expected output

The application initializes the panel, draws three vertical bands (red,
green and blue) for two seconds, sweeps the brightness from the lowest to
the highest level in about two seconds, restores the initial brightness
and finally draws the RIOT logo in the middle of the screen:

```
OTM8009A DSI display panel test application
Initializing display...[OK]
Drawing red, green and blue bands
Sweeping the brightness
Drawing the RIOT logo
SUCCESS
```

On later board revisions, which carry an NT35510 controller instead of an
OTM8009A, the initialization fails with `-ENODEV`:

```
Initializing display...[Failed] (-19)
```
