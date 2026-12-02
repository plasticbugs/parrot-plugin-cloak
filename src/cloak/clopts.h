// clopts.h -- Cloak & Dagger's options, kept in the board's NVRAM, as the
// settings page's port 1 (cloak_dips.h). Portable.
//
// The game keeps four options in its NVRAM (cl_nvram, the board's $2800-
// $29FF), set from its own operator screen, which the cart can't reach:
//
//   $2801  difficulty: 0-3, shown as A-D
//   $2802  lives: 2-4, shown as one more (3-5)
//   $2803  extra lives: 0 yes, $FF no
//   $2804  free games: 0 yes, $FF no
//   $2800  their check: $2801-$2804 XORed, XOR $A0 (so the five XOR to $A0)
//
// and the same five again at $2986-$298A. At power on ($C5D0 in its ROM) a
// bad check takes the copy; both bad, and it clears some of its bookkeeping
// (the counters $2805 points at), then puts back its factory settings
// ($EF9B: B, 3 lives, yes, yes), its high score table ($EEAB) and the bytes
// at $29EF-$29F8 ($EDCE), without a word. Its operator screen ($EC08)
// writes an option and its copy, then both checks.
//
// The page's file (<set>.dip) has the page's settings, these included:
//   at the start, after clcard_nv_load() and before cl_init():
//     dips_load() found a good file: clopts_put(), the file's options into the NVRAM
//     else (none, or the menu's empty one): clopts_get(), the page shows the NVRAM's
//   a change on the page: clopts_put(), then the board starts again
//   (cl_restart()), reads them, and the NVRAM saved on the way back to the
//   menu has them
#pragma once
#include <stdbool.h>
#include <stdint.h>

#include "dips/dips.h"

// the NVRAM's options into the page's port 1, from the first block whose
// check is right (else false, and the page keeps what it has: the
// factory's). One at a value the game's own screen doesn't give keeps the
// page's.
bool clopts_get(dips_t *d, const uint8_t nv[0x200]);

// the page's port 1 into the NVRAM, both blocks with their checks. With
// both checks bad (no cloak.nv yet) the game's own first start is done
// first, from its ROM (rom: the master's, from $4000), so the game keeps
// the options and still has its high score table. A setting the page
// doesn't have (a bad file) is the factory's, in the page too.
void clopts_put(dips_t *d, uint8_t nv[0x200], const uint8_t *rom);
