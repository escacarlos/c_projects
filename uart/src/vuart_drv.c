#include "vuart_drv.h"

static bool has_bus_ops(const vuart_drv_t *drv) {
    return drv != NULL &&
           drv->bus.read_reg != NULL &&
           drv->bus.write_reg != NULL;
}

static uint32_t drv_read(const vuart_drv_t *drv, uint32_t offset) {
    return drv->bus.read_reg(drv->bus.ctx, offset);
}

static void drv_write(const vuart_drv_t *drv, uint32_t offset, uint32_t val) {
    drv->bus.write_reg(drv->bus.ctx, offset, val);
}

int vuart_init(vuart_drv_t *drv, vuart_bus_t bus, bool loopback) {
    if (drv == NULL || bus.read_reg == NULL || bus.write_reg == NULL) {
        return VUART_ERR_PARAM;
    }

    drv->bus = bus;
    drv->initialized = true;
    drv->tx_bytes_total = 0u;
    drv->rx_bytes_total = 0u;
    drv->timeout_count = 0u;
    drv->overrun_count = 0u;

    /* Reset hardware first so stale FIFOs and flags are cleared */
    drv_write(drv, VUART_OFF_CTRL, VUART_CTRL_RESET);

    uint32_t ctrl = VUART_CTRL_ENABLE;
    if (loopback) {
        ctrl |= VUART_CTRL_LOOPBACK;
    }
    drv_write(drv, VUART_OFF_CTRL, ctrl);

    uint32_t status = drv_read(drv, VUART_OFF_STATUS);
    if ((status & VUART_STAT_READY) == 0u) {
        drv->initialized = false;
        return VUART_ERR_NOT_READY;
    }

    return VUART_OK;
}

int vuart_write(vuart_drv_t *drv, const uint8_t *buf, size_t len,
                uint32_t max_spins, size_t *out_written) {
    if (out_written != NULL) {
        *out_written = 0u;
    }
	
	if (!has_bus_ops(drv) || (len > 0u && buf == NULL)) {
			return VUART_ERR_PARAM;
		}
    if (!drv->initialized) {
        return VUART_ERR_NOT_READY;
    }

    uint32_t status = drv_read(drv, VUART_OFF_STATUS);
    if ((status & VUART_STAT_READY) == 0u) {
        return VUART_ERR_NOT_READY;
    }

    size_t sent = 0u;
    while (sent < len) {
        uint32_t spins = 0u;
        while ((drv_read(drv, VUART_OFF_STATUS) & VUART_STAT_TX_FULL) != 0u) {
            if (spins >= max_spins) {
                drv->timeout_count++;
                if (out_written != NULL) {
                    *out_written = sent;
                }
                return VUART_ERR_TIMEOUT;
            }
            spins++;
        }

        drv_write(drv, VUART_OFF_TX_DATA, (uint32_t)buf[sent]);
        sent++;
        drv->tx_bytes_total++;
    }

    if (out_written != NULL) {
        *out_written = sent;
    }
    return VUART_OK;
}

int vuart_read(vuart_drv_t *drv, uint8_t *buf, size_t len, size_t *out_read) {
    if (out_read != NULL) {
        *out_read = 0u;
    }
	if (!has_bus_ops(drv) || (len > 0u && buf == NULL)) {
			return VUART_ERR_PARAM;
		}
    if (!drv->initialized) {
        return VUART_ERR_NOT_READY;
    }

    size_t count = 0u;
    while (count < len) {
        uint32_t status = drv_read(drv, VUART_OFF_STATUS);
        if ((status & VUART_STAT_RX_AVAIL) == 0u) {
            break;
        }
        uint32_t raw = drv_read(drv, VUART_OFF_RX_DATA);
        buf[count] = (uint8_t)(raw & 0xFFu);
        count++;
        drv->rx_bytes_total++;
    }

    if (out_read != NULL) {
        *out_read = count;
    }

    uint32_t final_status = drv_read(drv, VUART_OFF_STATUS);
    if ((final_status & VUART_STAT_ERR_OVERRUN) != 0u) {
        drv->overrun_count++;
        return VUART_ERR_OVERRUN;
    }

    return VUART_OK;
}

int vuart_recover(vuart_drv_t *drv, bool loopback) {
    if (drv == NULL || drv->bus.read_reg == NULL || drv->bus.write_reg == NULL) {
        return VUART_ERR_PARAM;
    }
    drv->initialized = true;
    drv_write(drv, VUART_OFF_CTRL, VUART_CTRL_RESET);

    uint32_t ctrl = VUART_CTRL_ENABLE;
    if (loopback) {
        ctrl |= VUART_CTRL_LOOPBACK;
    }
    drv_write(drv, VUART_OFF_CTRL, ctrl);

    if ((drv_read(drv, VUART_OFF_STATUS) & VUART_STAT_READY) == 0u) {
        return VUART_ERR_NOT_READY;
    }
    return VUART_OK;
}