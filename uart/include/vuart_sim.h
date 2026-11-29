#ifndef VUART_SIM_H
#define VUART_SIM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32) || defined(__CYGWIN__)
#define VUART_API __declspec(dllexport)
#else
#define VUART_API
#endif

typedef struct vuart_sim vuart_sim_t;

VUART_API vuart_sim_t *vsim_create(void);
VUART_API void vsim_destroy(vuart_sim_t *sim);

VUART_API int vsim_init(vuart_sim_t *sim, bool loopback);
VUART_API int vsim_recover(vuart_sim_t *sim, bool loopback);

VUART_API int vsim_write(vuart_sim_t *sim, const uint8_t *buf, size_t len,
                       uint32_t max_spins, size_t *out_written);
VUART_API int vsim_read(vuart_sim_t *sim, uint8_t *buf, size_t len,
                      size_t *out_read);

VUART_API void vsim_tick(vuart_sim_t *sim, uint32_t ticks);
VUART_API void vsim_set_stall(vuart_sim_t *sim, bool stall);
VUART_API bool vsim_inject_rx(vuart_sim_t *sim, const uint8_t *buf, size_t len);
VUART_API uint32_t vsim_status(vuart_sim_t *sim);

#endif /* VUART_SIM_H */