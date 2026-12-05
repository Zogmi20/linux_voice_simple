# ============ config.mk ============
TARGET ?= native

ifeq ($(TARGET),cross)
CROSS   = arm-linux-gnueabihf-
else
CROSS   =
endif

CC      = $(CROSS)gcc
CFLAGS  = -O2 -g -Wall -Wextra -std=gnu99 -pthread
CFLAGS += -I src -I src/audio_hal -I src/common -I lib/include

LDFLAGS = -pthread -L lib/lib -Wl,-rpath,'$$ORIGIN/lib/lib'

LIBS    = -lasound -lcurl -lssl -lcrypto -lcjson
BUILD_DIR = build