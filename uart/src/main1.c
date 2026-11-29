#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "vuart_hw.h"

int main(void) {
    vuart_hw_t hw;
    vuart_hw_init(&hw);

    /* Enable device and loopback mode */
    vuart_hw_write_reg(&hw, VUART_OFF_CTRL, VUART_CTRL_ENABLE | VUART_CTRL_LOOPBACK);
    assert((vuart_hw_read_reg(&hw, VUART_OFF_STATUS) & VUART_STAT_READY) != 0u);

    const char *msg = "HELLO";
    size_t len = strlen(msg);

    for (size_t i = 0; i < len; i++) {
        vuart_hw_write_reg(&hw, VUART_OFF_TX_DATA, (uint8_t)msg[i]);
    }

    /* Advance hardware clock enough ticks to drain TX -> RX */
    for (size_t i = 0; i < len; i++) {
        vuart_hw_tick(&hw);
    }

    char received[16] = {0};
    for (size_t i = 0; i < len; i++) {
        assert((vuart_hw_read_reg(&hw, VUART_OFF_STATUS) & VUART_STAT_RX_AVAIL) != 0u);
        received[i] = (char)(vuart_hw_read_reg(&hw, VUART_OFF_RX_DATA) & 0xFFu);
    }

    assert(strcmp(received, "HELLO") == 0);
    printf("Loopback OK: %s\n", received);
    return 0;
}