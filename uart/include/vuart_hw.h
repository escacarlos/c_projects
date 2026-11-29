#ifndef VUART_HW_H
#define VUART_HW_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "vuart_regs.h"

typedef struct {
    uint8_t buf[VUART_FIFO_CAP];
    size_t head;  /* Next write index */
    size_t tail;  /* Next read index */
    size_t count; /* Current number of stored bytes */
} vuart_fifo_t;

typedef struct {
    vuart_regs_t regs;
    vuart_fifo_t tx;
    vuart_fifo_t rx;
    uint8_t wire_log[256];
    size_t wire_len;
    bool stalled;
} vuart_hw_t;

void vuart_hw_init(vuart_hw_t *hw);
void vuart_hw_write_reg(vuart_hw_t *hw, uint32_t offset, uint32_t value);
uint32_t vuart_hw_read_reg(vuart_hw_t *hw, uint32_t offset);
void vuart_hw_tick(vuart_hw_t *hw);
void vuart_hw_set_stall(vuart_hw_t *hw, bool stall);
bool vuart_hw_inject_rx_byte(vuart_hw_t *hw, uint8_t byte);

#endif /* VUART_HW_H */