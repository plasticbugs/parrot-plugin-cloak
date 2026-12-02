// cloak_dips.h -- the settings page's table (lib/dips). Port 0 is MAME's
// DIP switches, made by tools/mkdips.py from MAME 0.288's cloak (Cloak &
// Dagger (rev 5)). Port 1 is the game's NVRAM options, added by hand:
// running the command again drops them, so put them back after.
// Its ports: 0 DSW; 1 the NVRAM's options (clopts.h).
// Command: tools/mkdips.py cloak --title 'CLOAK & DAGGER' -o src/cloak/cloak_dips.h
//
// The DSW is read once, at power on ($4C0B in the game's ROM). Coin A is
// coin 1's price, the coin the cart's keys put in (clpad.h); Coin B, coin
// 2's, and Demo Freeze Mode are left out (mkdips.py's choice).
#pragma once
#include "dips/dips.h"

// The NVRAM's options (by hand, not from MAME). Cloak & Dagger keeps its
// options in its NVRAM, set from its own operator screen, which the cart
// can't reach: $2801-$2804, with a check byte at $2800 and a copy of the
// five at $2986 (clopts.h has the bytes). Here each is an index into the
// game's own list of its settings, packed into a port of our own:
//   port 1: bits 0-1 LIVES (3, 4, 5: $2802 2-4), bits 2-3 DIFFICULTY (A-D,
//           as the game names them: $2801 0-3), bit 4 EXTRA LIVES (yes,
//           no: $2803 0 or $FF), bit 5 FREE GAMES (yes, no: $2804 0 or $FF)
// The defaults are the game's factory settings ($EF9B in its ROM). On the
// page the game's own settings come first, in its operator screen's order,
// and the coins last.
static const dips_switch_t cloak_dips_sw[] = {
    {"LIVES", 1, 0x03, 6, 3},           // NVRAM $2802
    {"EXTRA LIVES", 1, 0x10, 9, 2},     // NVRAM $2803
    {"FREE GAMES", 1, 0x20, 11, 2},     // NVRAM $2804
    {"DIFFICULTY", 1, 0x0c, 13, 4},     // NVRAM $2801
    {"COIN A", 0, 0x10, 0, 2},   // DSW Coin A
    {"CREDITS", 0, 0x03, 2, 4},   // DSW Credits
};

static const dips_option_t cloak_dips_opt[] = {
    {0x00, DIPS_ALWAYS, 0, 0, "1 COIN/1 CREDIT"},
    {0x10, DIPS_ALWAYS, 0, 0, "1 COIN/2 CREDITS"},
    {0x02, DIPS_ALWAYS, 0, 0, "1 CREDIT/1 GAME"},
    {0x01, DIPS_ALWAYS, 0, 0, "1 CREDIT/2 GAMES"},
    {0x03, DIPS_ALWAYS, 0, 0, "2 CREDITS/1 GAME"},
    {0x00, DIPS_ALWAYS, 0, 0, "FREE PLAY"},
    // the NVRAM's (by hand), in the game's order
    {0x00, DIPS_ALWAYS, 0, 0, "3"},
    {0x01, DIPS_ALWAYS, 0, 0, "4"},
    {0x02, DIPS_ALWAYS, 0, 0, "5"},
    {0x00, DIPS_ALWAYS, 0, 0, "YES"},
    {0x10, DIPS_ALWAYS, 0, 0, "NO"},
    {0x00, DIPS_ALWAYS, 0, 0, "YES"},
    {0x20, DIPS_ALWAYS, 0, 0, "NO"},
    {0x00, DIPS_ALWAYS, 0, 0, "A"},
    {0x04, DIPS_ALWAYS, 0, 0, "B"},
    {0x08, DIPS_ALWAYS, 0, 0, "C"},
    {0x0c, DIPS_ALWAYS, 0, 0, "D"},
};

static const dips_game_t cloak_dips = {
    "CLOAK & DAGGER", "cloak", 2, 6, 0,
    {0x02, 0x04},                       // MAME's DSW; 3 lives, yes, yes, B
    {0x13, 0x3f},
    cloak_dips_sw, cloak_dips_opt,
};
