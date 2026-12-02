// clcard.h -- the plugin's files on the card, through fsro: the ROMs
// (MAME's cloak.zip as it is, or its files loose, where the menu found it,
// NEEDS, firmware 1.11, or in /ARCADE, /CLOAK or /CLOAK.ZIP), and the high
// scores in cloak.nv next to the set. Portable: the plugin and the Mac
// test (test/card.sh, on disk images) share it. (Pac-Man's pmcard.c and
// Q*bert's qbcard.c.)
#pragma once
#include <stdbool.h>
#include <stdint.h>

#include "../sdplayer/fsro.h"
#include "clroms.h"

#define CLCARD_HOME "/CLOAK"
#define CLCARD_ZIP  "/CLOAK.ZIP"
#define CLCARD_NV   "cloak.nv"

// Every file in CLCARD_HOME, then CLCARD_ZIP, until all are found: each
// ROM to its place in cl_rom_store. A zip is never read whole: its
// directory, then each wanted entry's packed bytes into buf and unpacked
// after them. buf: max bytes (the directory, and a packed ROM with the ROM
// after it, must fit); tick: called between sectors (the plugin serves the
// console), or NULL. Returns clroms' found bits.
uint32_t clcard_load_roms(fs_t *fs, uint8_t *buf, uint32_t max, void (*tick)(void));

// The set from the plugin's need (cvplugin's NEEDS: /ARCADE/cloak.zip):
// path and f as the menu found it (cvsd_need), that file first, then the
// other files in its folder (f left out by its first cluster), until all
// are found. path NULL (an older menu): dflt (CVPLUGIN_NEED0) and its
// folder if it's there, then CLCARD_HOME and CLCARD_ZIP as
// clcard_load_roms has them. No ROM is taken twice. *set: the file the
// set was read from (path; without it, dflt, CLCARD_HOME "/" or
// CLCARD_ZIP, where the ROMs were all found; NULL if they weren't), for
// the save beside it. Returns clroms' found bits.
uint32_t clcard_load_need(fs_t *fs, const char *path, const fs_file_t *f, const char *dflt, uint8_t *buf, uint32_t max,
                          void (*tick)(void), const char **set);

// The NVRAM (cl_nvram, 512 bytes: the high scores and the operator's
// settings) from its file, CLCARD_NV in the folder of set
// (clcard_load_need's), before cl_init: false, and cl_nvram untouched,
// if there is no file of that size. The file is MAME's nvram/cloak/nvram,
// byte for byte, so it can be copied either way.
bool clcard_nv_load(fs_t *fs, const char *set);
// cl_nvram to the file, made if it isn't there (fs needs its writer; a
// file there of another size is left alone)
bool clcard_nv_save(fs_t *fs, const char *set);
