#include "vuart_sim.h"
#include <stdlib.h>
#include "vuart_drv.h"
#include "vuart_hw.h"

struct vuart_sim {
    vuart_hw_t hw;
    vuart_drv_t drv;
};

static uint32_t sim_bus_read(void *ctx, uint32_t offset) {
    vuart_sim_t *sim = (vuart_sim_t *)ctx;
    return vuart_hw_read_reg(&sim->hw, offset);
}

static void sim_bus_write(void *ctx, uint32_t offset, uint32_t value) {
    vuart_sim_t *sim = (vuart_sim_t *)ctx;
    vuart_hw_write_reg(&sim->hw, offset, value);
}

vuart_sim_t *vsim_create(void) {
    vuart_sim_t *sim = (vuart_sim_t *)calloc(1u, sizeof(*sim));
    if (sim == NULL) {
        return NULL;
    }
    vuart_hw_init(&sim->hw);
	sim->drv.bus.ctx = sim;
    sim->drv.bus.read_reg = sim_bus_read;
    sim->drv.bus.write_reg = sim_bus_write;
    return sim;
}

void vsim_destroy(vuart_sim_t *sim) {
    free(sim);
}

int vsim_init(vuart_sim_t *sim, bool loopback) {
    if (sim == NULL) {
        return VUART_ERR_PARAM;
    }
    vuart_bus_t bus = {
        .ctx = sim,
        .read_reg = sim_bus_read,
        .write_reg = sim_bus_write
    };
    return vuart_init(&sim->drv, bus, loopback);
}

int vsim_recover(vuart_sim_t *sim, bool loopback) {
    if (sim == NULL) {
        return VUART_ERR_PARAM;
    }
    return vuart_recover(&sim->drv, loopback);
}

int vsim_write(vuart_sim_t *sim, const uint8_t *buf, size_t len,
               uint32_t max_spins, size_t *out_written) {
    if (sim == NULL) {
        if (out_written != NULL) {
            *out_written = 0u;
        }
        return VUART_ERR_PARAM;
    }
    return vuart_write(&sim->drv, buf, len, max_spins, out_written);
}

int vsim_read(vuart_sim_t *sim, uint8_t *buf, size_t len,
              size_t *out_read) {
    if (sim == NULL) {
        if (out_read != NULL) {
            *out_read = 0u;
        }
        return VUART_ERR_PARAM;
    }
    return vuart_read(&sim->drv, buf, len, out_read);
}

void vsim_tick(vuart_sim_t *sim, uint32_t ticks) {
    if (sim == NULL) {
        return;
    }
    for (uint32_t i = 0u; i < ticks; i++) {
        vuart_hw_tick(&sim->hw);
    }
}

void vsim_set_stall(vuart_sim_t *sim, bool stall) {
    if (sim == NULL) {
        return;
    }
    vuart_hw_set_stall(&sim->hw, stall);
}

bool vsim_inject_rx(vuart_sim_t *sim, const uint8_t *buf, size_t len) {
    if (sim == NULL || (len > 0u && buf == NULL)) {
        return false;
    }
    bool all_ok = true;
    for (size_t i = 0u; i < len; i++) {
        if (!vuart_hw_inject_rx_byte(&sim->hw, buf[i])) {
            all_ok = false;
        }
    }
    return all_ok;
}

uint32_t vsim_status(vuart_sim_t *sim) {
    if (sim == NULL) {
        return 0u;
    }
    return vuart_hw_read_reg(&sim->hw, VUART_OFF_STATUS);
}