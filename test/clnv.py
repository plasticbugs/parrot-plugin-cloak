#!/usr/bin/env python3
"""clnv.py -- Cloak & Dagger's options in its NVRAM, for the tests (the
bytes are src/cloak/clopts.h's).

    clnv.py show FILE     the options of a 512-byte NVRAM (cloak.nv, the same
                          as MAME's nvram/cloak/nvram), on one line:
                          "lives 3 difficulty B extra yes free yes checks ok ok"
    clnv.py set IN OUT LIVES A-D yes|no yes|no [--bad-checks]
                          IN's NVRAM with these options (lives 3-5,
                          difficulty, extra lives, free games) and their
                          checks, in both blocks, as the game's operator
                          screen leaves them; --bad-checks: both checks one
                          off (the game then takes its factory settings)
"""
import sys

COPY = 0x186


def good(b):
    return b[0] ^ b[1] ^ b[2] ^ b[3] ^ b[4] == 0xA0


def show(nv):
    b = nv[0:5]
    yn = lambda v: "yes" if v == 0 else "no" if v == 0xFF else "%#x" % v
    diff = "ABCD"[b[1]] if b[1] < 4 else "%#x" % b[1]
    return "lives %d difficulty %s extra %s free %s checks %s %s" % (
        b[2] + 1, diff, yn(b[3]), yn(b[4]), "ok" if good(nv[0:5]) else "BAD", "ok" if good(nv[COPY:COPY + 5]) else "BAD")


def main():
    a = sys.argv[1:]
    if len(a) == 2 and a[0] == "show":
        nv = open(a[1], "rb").read()
        if len(nv) != 512:
            sys.exit("%s: %d bytes, not 512" % (a[1], len(nv)))
        print(show(nv))
    elif len(a) in (7, 8) and a[0] == "set":
        nv = bytearray(open(a[1], "rb").read())
        if len(nv) != 512:
            sys.exit("%s: %d bytes, not 512" % (a[1], len(nv)))
        lives, diff = int(a[3]), "ABCD".index(a[4])
        nv[1:5] = bytes([diff, lives - 1, 0 if a[5] == "yes" else 0xFF, 0 if a[6] == "yes" else 0xFF])
        nv[0] = nv[1] ^ nv[2] ^ nv[3] ^ nv[4] ^ 0xA0 ^ (1 if a[7:] == ["--bad-checks"] else 0)
        nv[COPY:COPY + 5] = nv[0:5]
        open(a[2], "wb").write(nv)
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
