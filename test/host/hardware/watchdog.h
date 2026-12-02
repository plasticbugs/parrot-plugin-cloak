// test/host/hardware/watchdog.h -- the pico-sdk's watchdog for the kit's
// Mac model of the cart (test/run.sh): nothing to do there. The model has
// a watchdog of its own for the exit function (its host.c).
#pragma once
#include <stdbool.h>
#include <stdint.h>

static inline void watchdog_enable(uint32_t ms, bool pause_on_debug) { (void)ms; (void)pause_on_debug; }
static inline void watchdog_update(void) {}
