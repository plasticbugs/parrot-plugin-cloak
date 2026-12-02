// clopts.c -- see clopts.h.
#include "clopts.h"

#include <string.h>

#define COPY    0x186                   // the copy's block ($2986), from the NVRAM's start ($2800)
#define CHECK   0xA0                    // a block's five bytes XOR to this

// the page's port 1 (cloak_dips.h): each option's bits
#define LIVES   0x03                    // 3, 4, 5 lives: $2802 2, 3, 4
#define DIFF    0x0c                    // A-D: $2801 0-3
#define EXTRA   0x10                    // extra lives: 0 yes ($2803 0), 1 no ($FF)
#define FREE    0x20                    // free games: 0 yes ($2804 0), 1 no ($FF)

static bool good(const uint8_t *b) { return (b[0] ^ b[1] ^ b[2] ^ b[3] ^ b[4]) == CHECK; }

bool clopts_get(dips_t *d, const uint8_t nv[0x200]) {
    const uint8_t *b = good(nv) ? nv : good(nv + COPY) ? nv + COPY : NULL;
    if (!b) return false;
    uint8_t p = d->port[1];
    if (b[2] >= 2 && b[2] <= 4) p = (uint8_t)((p & ~LIVES) | (b[2] - 2));
    if (b[1] <= 3) p = (uint8_t)((p & ~DIFF) | b[1] << 2);
    p = (uint8_t)((p & ~(EXTRA | FREE)) | (b[3] ? EXTRA : 0) | (b[4] ? FREE : 0));      // (as the game reads them)
    d->port[1] = p;
    memcpy(d->edit, d->port, sizeof d->edit);
    return true;
}

// the game's start with both checks bad ($C5EC, $EDCE), its NVRAM writes in
// its order: the counters $2805 points at cleared, the factory's settings
// and their copy, the high score table, $29EF-$29F8
static void first_start(uint8_t nv[0x200], const uint8_t *rom) {
    unsigned x = (nv[5] & 0x1f) << 1;
    nv[0x06 + x] = nv[0x07 + x] = 0;
    nv[0x86 + x] = nv[0x87 + x] = 0;
    nv[0x46 + x] = nv[0x47 + x] = 0;
    for (int k = 0; k < 3; k++, x += 0x40) nv[0xc6 + x] = nv[0xc7 + x] = 0;
    memcpy(nv, rom + 0xEF9B - 0x4000, 5);
    memcpy(nv + COPY, rom + 0xEF9B - 0x4000, 5);
    memcpy(nv + 0x18b, rom + 0xEEAB - 0x4000, 0x50);
    for (int i = 1; i <= 10; i++) nv[0x1ee + i] = (uint8_t)i;
}

void clopts_put(dips_t *d, uint8_t nv[0x200], const uint8_t *rom) {
    if (!good(nv) && !good(nv + COPY)) first_start(nv, rom);
    uint8_t p = d->port[1];
    if ((p & LIVES) > 2) p = (uint8_t)((p & ~LIVES) | (d->g->defaults[1] & LIVES));     // (a file the page didn't write)
    d->port[1] = p;
    memcpy(d->edit, d->port, sizeof d->edit);
    nv[1] = (uint8_t)((p & DIFF) >> 2);
    nv[2] = (uint8_t)((p & LIVES) + 2);
    nv[3] = p & EXTRA ? 0xff : 0;
    nv[4] = p & FREE ? 0xff : 0;
    nv[0] = (uint8_t)(nv[1] ^ nv[2] ^ nv[3] ^ nv[4] ^ CHECK);
    memcpy(nv + COPY, nv, 5);
}
