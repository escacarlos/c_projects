#ifndef VUART_DRV_H
#define VUART_DRV_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "vuart_regs.h"

/* Driver return codes */
#define VUART_OK            0
#define VUART_ERR_PARAM    -1
#define VUART_ERR_NOT_READY -2
#define VUART_ERR_OVERRUN  -3
#define VUART_ERR_TIMEOUT  -4

/* Bus abstraction so the driver only uses register reads/writes */
typedef uint32_t (*vuart_reg_read_fn)(void *ctx, uint32_t offset);
typedef void (*vuart_reg_write_fn)(void *ctx, uint32_t offset, uint32_t value);

typedef struct {
    void *ctx;
    vuart_reg_read_fn read_reg;
    vuart_reg_write_fn write_reg;
} vuart_bus_t;

typedef struct {
    vuart_bus_t bus;
    bool initialized;
    size_t tx_bytes_total;
    size_t rx_bytes_total;
    uint32_t timeout_count;
    uint32_t overrun_count;
} vuart_drv_t;

int vuart_init(vuart_drv_t *drv, vuart_bus_t bus, bool loopback);
int vuart_write(vuart_drv_t *drv, const uint8_t *buf, size_t len,
                uint32_t max_spins, size_t *out_written);
int vuart_read(vuart_drv_t *drv, uint8_t *buf, size_t len, size_t *out_read);
int vuart_recover(vuart_drv_t *drv, bool loopback);

#endif /* VUART_DRV_H */