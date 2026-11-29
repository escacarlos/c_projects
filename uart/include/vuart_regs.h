#ifndef VUART_REGS_H
#define VUART_REGS_H

#include <stdint.h>

/* Register offsets (byte offsets from base address) */
#define VUART_OFF_CTRL     0x00u
#define VUART_OFF_STATUS   0x04u
#define VUART_OFF_TX_DATA  0x08u
#define VUART_OFF_RX_DATA  0x0Cu

/* CTRL bit masks (Read / Write) */
#define VUART_CTRL_ENABLE    (1u << 0) /* 1 = device powered/active */
#define VUART_CTRL_RESET     (1u << 1) /* 1 = reset FIFOs/errors (auto-clears) */
#define VUART_CTRL_LOOPBACK  (1u << 2) /* 1 = route TX bytes back to RX FIFO */

/* STATUS bit masks (Read-Only) */
#define VUART_STAT_READY       (1u << 0) /* 1 = enabled and ready */
#define VUART_STAT_TX_FULL     (1u << 1) /* 1 = TX FIFO at capacity */
#define VUART_STAT_RX_AVAIL    (1u << 2) /* 1 = at least 1 byte in RX FIFO */
#define VUART_STAT_ERR_OVERRUN (1u << 7) /* 1 = RX FIFO overflowed */

#define VUART_FIFO_CAP 16u

typedef struct {
    uint32_t ctrl;
    uint32_t status;
    uint32_t tx_data;
    uint32_t rx_data;
} vuart_regs_t;

#endif /* VUART_REGS_H */