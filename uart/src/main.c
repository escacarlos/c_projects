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

static void test_normal_loopback(vuart_hw_t *hw, vuart_drv_t *drv) {
    assert(vuart_recover(drv, true) == VUART_OK);

    const char *msg = "M3_OK";
    size_t len = strlen(msg);
    size_t written = 0u;

    for (size_t i = 0; i < len; i++) {
        size_t n = 0u;
        int rc = vuart_write(drv, (const uint8_t *)&msg[i], 1u, 10u, &n);
        assert(rc == VUART_OK && n == 1u);
        written += n;
        vuart_hw_tick(hw);
    }
    assert(written == len);

    char out[16] = {0};
    size_t got = 0u;
    int rc = vuart_read(drv, (uint8_t *)out, sizeof(out) - 1u, &got);
    assert(rc == VUART_OK && got == len);
    out[got] = '\0';
    assert(strcmp(out, msg) == 0);
}

static void test_tx_stall_timeout(vuart_hw_t *hw, vuart_drv_t *drv) {
    assert(vuart_recover(drv, false) == VUART_OK);
    vuart_hw_set_stall(hw, true);

    /* 20 bytes > 16-byte TX FIFO; hardware is not ticking/draining */
    uint8_t payload[20];
    for (size_t i = 0; i < sizeof(payload); i++) {
        payload[i] = (uint8_t)('A' + (i % 26u));
    }

    size_t written = 0u;
    int rc = vuart_write(drv, payload, sizeof(payload), 5u, &written);
    assert(rc == VUART_ERR_TIMEOUT);
    assert(written == VUART_FIFO_CAP);
    assert(drv->timeout_count == 1u);

    /* Unstall, tick to drain FIFO, and verify recovery */
    vuart_hw_set_stall(hw, false);
    for (size_t i = 0; i < written; i++) {
        vuart_hw_tick(hw);
    }
    assert(vuart_recover(drv, true) == VUART_OK);
}

static void test_rx_overrun_and_recover(vuart_hw_t *hw, vuart_drv_t *drv) {
    assert(vuart_recover(drv, false) == VUART_OK);

    /* Push 20 bytes directly into RX: first 16 fit, last 4 trigger overrun */
    for (uint8_t i = 0; i < 20u; i++) {
        bool pushed = vuart_hw_inject_rx_byte(hw, (uint8_t)(0x10u + i));
        if (i < VUART_FIFO_CAP) {
            assert(pushed);
        } else {
            assert(!pushed);
        }
    }

    assert((vuart_hw_read_reg(hw, VUART_OFF_STATUS) & VUART_STAT_ERR_OVERRUN) != 0u);

    uint8_t rx_buf[32] = {0};
    size_t got = 0u;
    int rc = vuart_read(drv, rx_buf, sizeof(rx_buf), &got);
    assert(rc == VUART_ERR_OVERRUN);
    assert(got == VUART_FIFO_CAP);
    for (size_t i = 0; i < got; i++) {
        assert(rx_buf[i] == (uint8_t)(0x10u + i));
    }

    /* Recover clears sticky overrun flag and resets FIFOs */
    assert(vuart_recover(drv, true) == VUART_OK);
    assert((vuart_hw_read_reg(hw, VUART_OFF_STATUS) & VUART_STAT_ERR_OVERRUN) == 0u);

    const char *probe = "RECOVERED";
    size_t n = 0u;
    assert(vuart_write(drv, (const uint8_t *)probe, strlen(probe), 10u, &n) == VUART_OK);
    for (size_t i = 0; i < n; i++) {
        vuart_hw_tick(hw);
    }

    char check[16] = {0};
    size_t check_got = 0u;
    assert(vuart_read(drv, (uint8_t *)check, sizeof(check) - 1u, &check_got) == VUART_OK);
    check[check_got] = '\0';
    assert(strcmp(check, probe) == 0);
}

static void test_uninitialized_guard(vuart_bus_t bus) {
    vuart_drv_t uninit_drv;
    memset(&uninit_drv, 0, sizeof(uninit_drv));
    uninit_drv.bus = bus;

    uint8_t b = 'X';
    size_t n = 0u;
    assert(vuart_write(&uninit_drv, &b, 1u, 5u, &n) == VUART_ERR_NOT_READY);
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
    assert(vuart_init(&drv, bus, true) == VUART_OK);

    test_normal_loopback(&hw, &drv);
    test_tx_stall_timeout(&hw, &drv);
    test_rx_overrun_and_recover(&hw, &drv);
    test_uninitialized_guard(bus);

    printf("Milestone 3 passed: loopback, stall timeout, overrun recovery, and guards OK.\n");
    return 0;
}