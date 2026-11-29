#include "vuart_hw.h"
#include <string.h>

static bool fifo_push(vuart_fifo_t *f, uint8_t byte) {
    if (f->count >= VUART_FIFO_CAP) {
        return false;
    }
    f->buf[f->head] = byte;
    f->head = (f->head + 1u) % VUART_FIFO_CAP;
    f->count++;
    return true;
}

static bool fifo_pop(vuart_fifo_t *f, uint8_t *out) {
    if (f->count == 0u) {
        return false;
    }
    *out = f->buf[f->tail];
    f->tail = (f->tail + 1u) % VUART_FIFO_CAP;
    f->count--;
    return true;
}

static void fifo_clear(vuart_fifo_t *f) {
    memset(f, 0, sizeof(*f));
}

static void sync_status(vuart_hw_t *hw) {
    uint32_t err_bits = hw->regs.status & VUART_STAT_ERR_OVERRUN;
    uint32_t st = err_bits;

    if ((hw->regs.ctrl & VUART_CTRL_ENABLE) != 0u) {
        st |= VUART_STAT_READY;
    }
    if (hw->tx.count >= VUART_FIFO_CAP) {
        st |= VUART_STAT_TX_FULL;
    }
    if (hw->rx.count > 0u) {
        st |= VUART_STAT_RX_AVAIL;
    }
    hw->regs.status = st;
}

static void perform_reset(vuart_hw_t *hw) {
    fifo_clear(&hw->tx);
    fifo_clear(&hw->rx);
    hw->wire_len = 0u;
    hw->regs.tx_data = 0u;
    hw->regs.rx_data = 0u;
    hw->regs.status = 0u; /* Clears sticky ERR_OVERRUN */
    hw->regs.ctrl &= ~VUART_CTRL_RESET; /* Auto-clear RESET bit */
    sync_status(hw);
}

void vuart_hw_init(vuart_hw_t *hw) {
    memset(hw, 0, sizeof(*hw));
    sync_status(hw);
}

void vuart_hw_write_reg(vuart_hw_t *hw, uint32_t offset, uint32_t value) {
    switch (offset) {
        case VUART_OFF_CTRL:
            hw->regs.ctrl = value;
            if ((hw->regs.ctrl & VUART_CTRL_RESET) != 0u) {
                perform_reset(hw);
                return;
            }
            sync_status(hw);
            break;

        case VUART_OFF_TX_DATA:
            if ((hw->regs.ctrl & VUART_CTRL_ENABLE) == 0u) {
                return;
            }
            hw->regs.tx_data = value & 0xFFu;
            (void)fifo_push(&hw->tx, (uint8_t)(value & 0xFFu));
            sync_status(hw);
            break;

        case VUART_OFF_STATUS:
        case VUART_OFF_RX_DATA:
        default:
            /* Read-only or unknown offset: ignore write */
            break;
    }
}

uint32_t vuart_hw_read_reg(vuart_hw_t *hw, uint32_t offset) {
    uint8_t byte = 0u;

    switch (offset) {
        case VUART_OFF_CTRL:
            return hw->regs.ctrl;

        case VUART_OFF_STATUS:
            sync_status(hw);
            return hw->regs.status;

        case VUART_OFF_RX_DATA:
            if ((hw->regs.ctrl & VUART_CTRL_ENABLE) == 0u) {
                return 0u;
            }
            if (fifo_pop(&hw->rx, &byte)) {
                hw->regs.rx_data = (uint32_t)byte;
            } else {
                hw->regs.rx_data = 0u;
            }
            sync_status(hw);
            return hw->regs.rx_data;

        case VUART_OFF_TX_DATA:
        default:
            return 0u;
    }
}

void vuart_hw_tick(vuart_hw_t *hw) {
    if ((hw->regs.ctrl & VUART_CTRL_ENABLE) == 0u || hw->stalled) {
        sync_status(hw);
        return;
    }

    uint8_t byte = 0u;
    if (fifo_pop(&hw->tx, &byte)) {
        if ((hw->regs.ctrl & VUART_CTRL_LOOPBACK) != 0u) {
            if (!fifo_push(&hw->rx, byte)) {
                hw->regs.status |= VUART_STAT_ERR_OVERRUN;
            }
        } else if (hw->wire_len < sizeof(hw->wire_log)) {
            hw->wire_log[hw->wire_len++] = byte;
        }
    }

    sync_status(hw);
}

void vuart_hw_set_stall(vuart_hw_t *hw, bool stall) {
    hw->stalled = stall;
}

bool vuart_hw_inject_rx_byte(vuart_hw_t *hw, uint8_t byte) {
    if (hw == NULL || (hw->regs.ctrl & VUART_CTRL_ENABLE) == 0u) {
        return false;
    }
    if (!fifo_push(&hw->rx, byte)) {
        hw->regs.status |= VUART_STAT_ERR_OVERRUN;
        sync_status(hw);
        return false;
    }
    sync_status(hw);
    return true;
}