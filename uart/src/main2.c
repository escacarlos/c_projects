#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "vuart_drv.h"
#include "vuart_hw.h"

static uint32_t hw_bus_read(void *ctx, uint32_t offset) {
    return vuart_hw_read_reg((vuart_hw_t *)ctx, offset);
}

static void hw_bus_write(void *ctx, uint32_t offset, uint32_t value) {
    vuart_hw_write_reg((vuart_hw_t *)ctx, offset, value);
}

int main(void) {
    vuart_hw_t hw;
    vuart_hw_init(&hw);

    vuart_bus_t bus = {
        .ctx = &hw,
        .read_reg = hw_bus_read,
        .write_reg = hw_bus_write
    };

    vuart_drv_t drv;
    int rc = vuart_init(&drv, bus, true);
    assert(rc == VUART_OK);

    const char *msg = "DRIVER_OK";
    size_t len = strlen(msg);
    size_t written = 0u;

    for (size_t i = 0; i < len; i++) {
        size_t step_written = 0u;
        rc = vuart_write(&drv, (const uint8_t *)&msg[i], 1u, 10u, &step_written);
        assert(rc == VUART_OK && step_written == 1u);
        written += step_written;
        vuart_hw_tick(&hw);
    }
    assert(written == len);

    char rx_buf[32] = {0};
    size_t got = 0u;
    rc = vuart_read(&drv, (uint8_t *)rx_buf, sizeof(rx_buf) - 1u, &got);
    assert(rc == VUART_OK);
    rx_buf[got] = '\0';

    assert(strcmp(rx_buf, "DRIVER_OK") == 0);
    printf("Driver read (%zu bytes): %s\n", got, rx_buf);
    return 0;
}