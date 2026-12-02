// clboot.c -- the board's restart (cl_restart, the settings page's, after a
// change) against a cold start (cl_init), on the Mac: test/run.sh's
// cloak-restart.
//
//   clboot SETDIR -out FILE [-frames N] [-nv FILE] [-put HEX] [-play N]
//          [-nvat FILE] [-nvout FILE]
//
//   SETDIR      MAME's cloak set, unzipped
//   -nv FILE    the NVRAM at power on (default: all 0, as MAME starts it)
//   -put HEX    the settings page's port 1 (cloak_dips.h) put into the
//               NVRAM (clopts_put) before the board starts, as the plugin
//               does with a good cloak.dip
//   -play N     power on, then N frames of a game (a coin, a start, the
//               sticks), then the page's restart as the plugin does it:
//               -put's options into the NVRAM as it is then, and
//               cl_restart() with the characters' and sprites' ROMs wiped
//               first (on the cart they're gone by then)
//   -nvat FILE  the NVRAM the board starts (or starts again) with
//   -nvout FILE the NVRAM after the last frame
//   -out FILE   a record of each of the N frames (default 1200) from the
//               start, or from the restart: hashes of every RAM, both
//               bitmaps, the palette, the picture at its VBLANK, the sound
//               taken that frame, and both CPUs' registers and cycles
//
// Two runs, one with -play and -nvat, the other a cold start with -nv of
// that file, give the same records if the restart is a power on.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cl.h"
#include "clcv.h"
#include "clopts.h"
#include "cloak_dips.h"

static uint8_t mainrom[0xc000], slaverom[0xe000], chars[0x2000], sprites[0x2000];
static cl_fb_t frame_fb;

static void load(const char *dir, const char *name, uint8_t *dst, size_t size) {
    char path[1024];
    snprintf(path, sizeof path, "%s/136023-%s.bin", dir, name);
    FILE *f = fopen(path, "rb");
    if (!f || fread(dst, 1, size, f) != size) {
        fprintf(stderr, "clboot: can't read %s\n", path);
        exit(1);
    }
    fclose(f);
}

static void file(const char *path, uint8_t *nv, bool write) {
    FILE *f = fopen(path, write ? "wb" : "rb");
    if (!f || (write ? fwrite(nv, 1, 0x200, f) : fread(nv, 1, 0x200, f)) != 0x200) {
        fprintf(stderr, "clboot: can't %s %s\n", write ? "write" : "read", path);
        exit(1);
    }
    fclose(f);
}

static uint64_t hash(uint64_t h, const void *p, size_t n) {         // FNV-1a
    const uint8_t *b = p;
    for (size_t i = 0; i < n; i++) h = (h ^ b[i]) * 1099511628211ULL;
    return h;
}

// a coin at 600, one player at 700, then the sticks, a new pair every 20
// frames from a fixed pseudo-random run, and the igniter now and then
// (test/clscript.py's game in the cart's tests)
static void play(int n) {
    static const uint8_t dirs[8] = {2, 1, 8, 4, 2 | 8, 2 | 4, 1 | 8, 1 | 4};
    uint32_t x = 7;
    for (int f = 1; f <= n; f++) {
        cl_frame();
        cl_in.system = (uint8_t)(f >= 600 && f < 606 ? CL_SYSTEM & ~0x08 : CL_SYSTEM);
        cl_in.start = (uint8_t)(f >= 700 && f < 706 ? CL_START | 0x80 : CL_START);
        if (f >= 760 && f % 20 == 0) {
            x = (x * 1103515245 + 12345) & 0x7fffffff;
            unsigned mv = dirs[(x >> 16) % 8];
            x = (x * 1103515245 + 12345) & 0x7fffffff;
            unsigned fire = dirs[(x >> 16) % 8];
            cl_in.p1 = (uint8_t)~(mv << 4 | fire);
            x = (x * 1103515245 + 12345) & 0x7fffffff;
            if ((x >> 16) % 6 == 0) cl_in.system &= (uint8_t)~0x80;
        }
        int32_t s1[256], s2[256];
        uint16_t c[256];
        while (cl_audio_take(s1, s2, c, 256) > 0) {}
    }
}

int main(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : NULL, *out = NULL, *nv = NULL, *nvat = NULL, *nvout = NULL;
    int frames = 1200, play_n = 0, put = -1;
    for (int i = 2; i + 1 < argc; i += 2) {
        if (!strcmp(argv[i], "-out")) out = argv[i + 1];
        else if (!strcmp(argv[i], "-frames")) frames = atoi(argv[i + 1]);
        else if (!strcmp(argv[i], "-nv")) nv = argv[i + 1];
        else if (!strcmp(argv[i], "-put")) put = (int)strtol(argv[i + 1], NULL, 16);
        else if (!strcmp(argv[i], "-play")) play_n = atoi(argv[i + 1]);
        else if (!strcmp(argv[i], "-nvat")) nvat = argv[i + 1];
        else if (!strcmp(argv[i], "-nvout")) nvout = argv[i + 1];
        else {
            fprintf(stderr, "clboot: what is %s?\n", argv[i]);
            return 2;
        }
    }
    if (!dir || !out) {
        fprintf(stderr, "usage: clboot SETDIR -out FILE [-frames N] [-nv FILE] [-put HEX] [-play N] [-nvat FILE] [-nvout FILE]\n");
        return 2;
    }
    load(dir, "501", mainrom, 0x2000);
    load(dir, "502", mainrom + 0x2000, 0x2000);
    load(dir, "503", mainrom + 0x4000, 0x4000);
    load(dir, "504", mainrom + 0x8000, 0x4000);
    static const char *const sl[7] = {"509", "510", "511", "512", "513", "514", "515"};
    for (int i = 0; i < 7; i++) load(dir, sl[i], slaverom + i * 0x2000, 0x2000);
    load(dir, "105", chars, 0x1000);
    load(dir, "106", chars + 0x1000, 0x1000);
    load(dir, "107", sprites, 0x1000);
    load(dir, "108", sprites + 0x1000, 0x1000);
    cl_roms_t roms = {mainrom, slaverom, chars, sprites};
    dips_t d;
    dips_init(&d, &cloak_dips);
    if (put >= 0) d.port[1] = (uint8_t)put;

    memset(cl_nvram, 0, sizeof cl_nvram);
    if (nv) file(nv, cl_nvram, false);
    if (put >= 0 && !play_n) clopts_put(&d, cl_nvram, mainrom);
    cl_frame_fb = &frame_fb;
    cl_init(&roms);
    cl_audio_rate_q8(CLCV_RATE_Q8);     // (clrun_start's)
    if (play_n) {
        play(play_n);
        if (put >= 0) clopts_put(&d, cl_nvram, mainrom);
        memset(chars, 0x55, sizeof chars);
        memset(sprites, 0xaa, sizeof sprites);
        cl_in = (cl_inputs_t){CL_P1, CL_SYSTEM, CL_START, CL_DSW};
        cl_restart();
        cl_audio_rate_q8(CLCV_RATE_Q8);
    }
    if (nvat) file(nvat, cl_nvram, true);

    FILE *f = fopen(out, "wb");
    if (!f) {
        fprintf(stderr, "clboot: can't write %s\n", out);
        return 1;
    }
    for (int n = 1; n <= frames; n++) {
        cl_frame();
        struct {
            uint32_t frame;
            uint64_t ram, vram, shared, nvram, spr, sram, pal, bm0, bm1, rgb, picture, sound, gfx;
            uint8_t bm_sel, bm_x, bm_y, latch;
            cl_regs_t cpu[2];
            uint64_t main_cycles, slave_cycles, time;
        } r;
        memset(&r, 0, sizeof r);
        r.frame = (uint32_t)n;
        const uint64_t h0 = 14695981039346656037ULL;
        r.ram = hash(h0, cl_ram, sizeof cl_ram);
        r.vram = hash(h0, cl_vram, sizeof cl_vram);
        r.shared = hash(h0, cl_shared, sizeof cl_shared);
        r.nvram = hash(h0, cl_nvram, sizeof cl_nvram);
        r.spr = hash(h0, cl_spr, sizeof cl_spr);
        r.sram = hash(h0, cl_sram, sizeof cl_sram);
        r.pal = hash(h0, cl_pal, sizeof cl_pal);
        r.bm0 = hash(h0, cl_bm[0], sizeof cl_bm[0]);
        r.bm1 = hash(h0, cl_bm[1], sizeof cl_bm[1]);
        r.rgb = hash(h0, cl_rgb, sizeof cl_rgb);
        r.picture = hash(h0, frame_fb, sizeof frame_fb);
        r.gfx = hash(hash(h0, cl_char_rows, sizeof cl_char_rows), cl_sprite_rows, sizeof cl_sprite_rows);
        r.sound = h0;
        int32_t s1[256], s2[256];
        uint16_t c[256];
        int k;
        while ((k = cl_audio_take(s1, s2, c, 256)) > 0) {
            r.sound = hash(r.sound, s1, (size_t)k * sizeof s1[0]);
            r.sound = hash(r.sound, s2, (size_t)k * sizeof s2[0]);
            r.sound = hash(r.sound, c, (size_t)k * sizeof c[0]);
        }
        r.bm_sel = cl_bm_sel;
        r.bm_x = cl_bm_x;
        r.bm_y = cl_bm_y;
        r.latch = cl_latch;
        cl_regs(0, &r.cpu[0]);
        cl_regs(1, &r.cpu[1]);
        r.main_cycles = cl_main_cycles();
        r.slave_cycles = cl_slave_cycles();
        r.time = cl_time();
        fwrite(&r, sizeof r, 1, f);
    }
    fclose(f);
    if (nvout) file(nvout, cl_nvram, true);
    printf("clboot: %d frames%s, %u watchdog resets\n", frames, play_n ? " after the restart" : "", cl_resets);
    return 0;
}
