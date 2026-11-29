CC ?= gcc
CFLAGS := -std=c17 -Wall -Wextra -Werror -pedantic -Iinclude

BUILD_DIR := build
EXE_TARGET := $(BUILD_DIR)/vuart_smoke.exe
DLL_TARGET := $(BUILD_DIR)/vuart.dll

CORE_SRCS := src/vuart_hw.c src/vuart_drv.c
EXE_SRCS  := $(CORE_SRCS) src/main.c
DLL_SRCS  := $(CORE_SRCS) src/vuart_sim.c
HDRS      := include/vuart_regs.h include/vuart_hw.h include/vuart_drv.h include/vuart_sim.h

.PHONY: all dll clean run test

all: $(EXE_TARGET) $(DLL_TARGET)

dll: $(DLL_TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(EXE_TARGET): $(BUILD_DIR) $(EXE_SRCS) $(HDRS)
	$(CC) $(CFLAGS) $(EXE_SRCS) -o $(EXE_TARGET)

$(DLL_TARGET): $(BUILD_DIR) $(DLL_SRCS) $(HDRS)
	$(CC) $(CFLAGS) -shared $(DLL_SRCS) -o $(DLL_TARGET)

run: $(EXE_TARGET)
	./$(EXE_TARGET)

test: $(DLL_TARGET)
	pytest

clean:
	del $(BUILD_DIR)