BOARD ?= stm32f469i-disco
include ../Makefile.drivers_common

DISABLE_MODULE += test_utils_interactive_sync

# the test draws into the framebuffer of the LTDC, the video source of the
# DSI host
FEATURES_REQUIRED += periph_ltdc

USEMODULE += otm8009a
USEMODULE += ztimer
USEMODULE += ztimer_msec

# add include path for riot_logo.h
INCLUDES += -I$(RIOTBASE)/tests

include $(RIOTBASE)/Makefile.include
