#!/bin/sh
# test/run.sh -- the plugin on a Mac: its own code (src/cloak) run against
# the starter kit's models of the console, the card and the pads (the kit's
# test/host), with a script of inputs, then the lists it sent played to the
# SDK's real frame kernel in headless MAME, whose picture must be the
# model's.
#
#   PARROTCART_KIT=path/to/kit CLOAK_ZIP=path/to/cloak.zip test/run.sh [test ...]
#
#   cloak          no card; then the set, a coin, a game
#   cloak-dips     the settings page (keypad 3): cloak.dip, the NVRAM's options
#   cloak-restart  the board started again after the page (cl_restart) against
#                  a cold start, frame by frame (test/clboot.c)
#
# PARROTCART_KIT is the starter kit (https://github.com/plasticbugs/parrot-plugin-template),
# with lib/dips: its test/host builds this plugin for the Mac, its
# tools/mkcard.sh makes the card images (a Mac's hdiutil) and its
# tools/mame-replay.sh plays the lists. CLOAK_ZIP is MAME's cloak.zip, which
# doesn't go in the repository. The MAME step needs mame, sjasmplus and
# MAME_ROMPATH, a folder with the ColecoVision's BIOS, coleco.zip (NO_MAME=1
# skips it). Output in $TMPDIR/parrotcart-test.
#
# Two things the models find in every run are the release's own (0.1.9's
# lists, unchanged here), said and not failed: the lists with the sound are
# 50-75 T short of a frame by MAME's costs ("a back-to-back list runs 59663
# T", and MAME's kernel waits for the next frame after each), and clcv.c's
# filter shifts a negative number left (UBSan; the M33 does what's meant).
set -e
here=$(cd "$(dirname "$0")" && pwd)
top=$(cd "$here/.." && pwd)
kit=${PARROTCART_KIT:?set PARROTCART_KIT to the starter kit folder}
kit=$(cd "$kit" && pwd)
[ -f "$kit/test/host/build.sh" ] && [ -f "$kit/lib/dips/dips.h" ] || { echo "test/run.sh: $kit isn't the kit, with lib/dips" >&2; exit 2; }
out=${TMPDIR:-/tmp}/parrotcart-test
mkdir -p "$out"
names=$(sed -n 's/^if wanted \([A-Za-z0-9_-]*\);.*/\1/p' "$0" | sort -u)
for want in "$@"; do
    printf '%s\n' "$names" | grep -qx -- "$want" || { echo "test/run.sh: no test \"$want\". The tests:" $names >&2; exit 2; }
done
wanted() { [ -z "$ONLY" ] && return 0; case " $ONLY " in *" $1 "*) return 0 ;; esac; return 1; }
ONLY="$*"
status=0
have_mame=1
[ -z "${NO_MAME:-}" ] && command -v mame >/dev/null 2>&1 && command -v sjasmplus >/dev/null 2>&1 && [ -n "${MAME_ROMPATH:-}" ] || have_mame=0
[ $have_mame = 1 ] || echo "(no MAME step: NO_MAME is set, mame or sjasmplus isn't here, or MAME_ROMPATH isn't set)"

# the plugin for the Mac: src/cloak as the cart builds it (CMakeLists.txt's
# NEEDS), MAME's board code as someone else's (no UBSan). The model's sound
# bins are fewer (CL_NBIN): the Mac's stack is the model's core 0's.
# test/host has what the kit's model lacks: the SDK's hardware/watchdog.h
# and cvxip_fast().
bin=$out/cloak-host/run
mkdir -p "$out/cloak-host"
"$kit/test/host/build.sh" "$top/src/cloak" "$bin" --vendor cl.c --vendor m6502.c \
    --src ../starwars/swzip.c --src ../../lib/dips/dips.c --src ../../lib/dips/dipscard.c \
    --src ../../test/host/cvxip_host.c --include ../../lib --include ../../test/host \
    --define 'CVPLUGIN_NEED0="/ARCADE/cloak.zip"' --define CL_NBIN=128 \
    2>"$out/cloak-host/build.log" || { echo "the Mac build FAILED:"; head -20 "$out/cloak-host/build.log"; exit 1; }
if grep -v '^ld: warning' "$out/cloak-host/build.log" | grep -q 'warning:'; then
    echo "FAIL: warnings:"; grep 'warning:' "$out/cloak-host/build.log" | head; status=1
fi

# the release's two (above), said once a run
known='a back-to-back list runs 59[67][0-9][0-9] T by|clcv\.c:969:25'

# run NAME [patterns] -- the plugin on the models, with PC_* set by the
# caller (the lists back to back, as the plugin sends them); the log must
# match each pattern (grep -E), and MAME's kernel show the same picture
run() {
    name=$1; shift
    o=$out/$name
    rm -rf "$o"; mkdir -p "$o"
    echo "$name"
    PC_OUT=$o PC_BACK_TO_BACK=1 "$bin" >"$o/run.txt" 2>&1 || true
    unset PC_SCRIPT PC_END PC_CARD PC_NEED0
    # (its last line says FAILED for the release's two as well)
    if grep -E '^FAIL|runtime error|Sanitizer' "$o/run.txt" | grep -Eqv "$known"; then
        echo "  FAIL:"; grep -E '^FAIL|runtime error|Sanitizer' "$o/run.txt" | grep -Ev "$known" | head -5 | sed 's/^/    /'; status=1
    elif ! grep -q 'back to the menu' "$o/log.txt"; then
        echo "  FAIL: the run didn't end:"; tail -3 "$o/run.txt" | sed 's/^/    /'; status=1
    fi
    grep -q "a back-to-back list runs 59" "$o/run.txt" && echo "  (the release's lists, $(grep -o '[0-9]* T less than a frame' "$o/run.txt" | head -1) by MAME's costs)"
    for want in "$@"; do
        grep -Eq -- "$want" "$o/log.txt" || { echo "  FAIL: nothing in $o/log.txt matches: $want"; status=1; }
    done
    if [ $have_mame = 1 ]; then
        if "$kit/tools/mame-replay.sh" "$o/lists.bin" "$o" 200 >"$o/mame.log" 2>&1 &&
           python3 -I "$kit/tools/png256.py" same "$o/screen.png" "$o/mame-256x192.png" >>"$o/mame.log" 2>&1; then
            echo "  MAME: the real kernel shows the same picture ($(grep -o '[0-9]* of [0-9]* lists run' "$o/mame.log"))"
            grep -q 'replay: 0 lists took longer' "$o/mame.log" || { echo "  FAIL in MAME: $(grep 'took longer' "$o/mame.log")"; status=1; }
            ! grep -q 'lists back to back' "$o/mame.log" ||
                echo "  (MAME: $(grep -o '[0-9]* lists back to back, [0-9]* of them followed by a wait' "$o/mame.log"))"
        else
            echo "  FAIL in MAME:"; tail -3 "$o/mame.log" | sed 's/^/    /'; status=1
        fi
    fi
}

detach() { hdiutil detach -quiet "$1" 2>/dev/null || { sleep 1; hdiutil detach -quiet -force "$1"; }; }
# a card image from a tree: card TREE NAME -> $out/card-NAME.cdr (FAT32, MBR)
card() { "$kit/tools/mkcard.sh" "$1" "$out/card-$2.cdr" fat32 mbr >/dev/null; }
# a new tree with the set in /ARCADE: tree NAME -> $out/tree-NAME
tree() {
    t=$out/tree-$1
    rm -rf "$t"; mkdir -p "$t/ARCADE" "$t/PLUGINS/ARCADE"
    cp "$CLOAK_ZIP" "$t/ARCADE/cloak.zip"
}
# macOS's fsck of a card the plugin wrote to
card_fsck() {
    dev=$(hdiutil attach -nomount -readonly "$out/card-$1.cdr" | awk '$1 ~ /s[0-9]+$/ {d = $1} END {print d}')
    if fsck_msdos -n "$dev" >"$out/fsck-$1.log" 2>&1; then echo "  macOS: fsck clean"
    else echo "  FAIL: fsck_msdos (fsck-$1.log)"; status=1; fi
    detach "${dev%s*}"
}
# a card's /ARCADE/FILE copied out to $out/NAME.FILE (none: no copy)
take() {
    mnt=$out/mnt-$1; mkdir -p "$mnt"
    rm -f "$out/$1.$2"
    hdiutil attach -quiet -readonly -nobrowse -mountpoint "$mnt" "$out/card-$1.cdr"
    [ ! -f "$mnt/ARCADE/$2" ] || cp "$mnt/ARCADE/$2" "$out/$1.$2"
    detach "$mnt"
}
# the checks: is NAME's cloak.dip WANT (hex)? cloak.nv's options WANT? the floor plan's lives N?
dip_is() {
    got=$(od -An -tx1 "$out/$1.cloak.dip" 2>/dev/null | tr -d ' \n')
    if [ "$got" = "$2" ]; then echo "  cloak.dip: $got ($3)"; else echo "  FAIL: cloak.dip is ${got:-not there}, not $2"; status=1; fi
}
nv_is() {
    got=$(python3 -I "$here/clnv.py" show "$out/$1.cloak.nv" 2>&1)
    if [ "$got" = "$2" ]; then echo "  cloak.nv: $got"; else echo "  FAIL: cloak.nv: $got (not $2)"; status=1; fi
}
lives_are() {
    got=$(python3 -I "$here/lives.py" "$out/$1/$2.png" "$kit")
    if [ "$got" = "$3" ]; then echo "  the game: $got lives ($2.png)"; else echo "  FAIL: $2.png shows $got lives, not $3"; status=1; fi
}
no_dip() {
    if [ -f "$out/$1.cloak.dip" ]; then echo "  FAIL: a cloak.dip where the page didn't change anything"; status=1
    else echo "  no cloak.dip made"; fi
}
factory="lives 3 difficulty B extra yes free yes checks ok ok"

if wanted cloak; then
    PC_END=1500 run cloak-nocard 'note "Cloak & Dagger: no card"' 'back to the menu'
    if [ -z "${CLOAK_ZIP:-}" ]; then
        echo "cloak-play"; echo "  (left out: CLOAK_ZIP isn't set)"
    else
        tree play; card "$out/tree-play" play
        PC_CARD=$out/card-play.cdr PC_NEED0=/ARCADE/cloak.zip PC_END=20000 PC_SCRIPT="7000:snap=attract
            10000:key=* 10150:key= 11000:key=1 11150:key= 14000:snap=floor" run cloak-play 'note "CD [0-9]+/s [01]L'
        lives_are cloak-play floor 3
        take play cloak.nv; nv_is play "$factory"
        card_fsck play
    fi
fi

# The settings page, with CLOAK_ZIP. Its page: keypad 3 opens it, the stick
# picks a line (LIVES first) and changes it, fire or 3 closes it when let
# go. The lives a game starts with are counted on its floor plan (lives.py),
# and the NVRAM the plugin saves on the way back to the menu is read
# (clnv.py: the options and both checks).
page_5="6000:key=3 6100:key= 6500:snap=page 6600:joy=right 6700:joy= 6800:joy=right 6900:joy= 7200:snap=changed
    7300:joy=fire 7400:joy="                   # lives 3 to 5, closed with fire
game="20000:key=* 20150:key= 21000:key=1 21150:key= 24000:snap=floor"
# "DIPS", 1, 2 ports: 02 (MAME's DSW: 1 coin 1 credit, 1 credit 1 game), the
# NVRAM's options (cloak_dips.h): 06 = 5 lives, extra yes, free yes, B
dip_5=4449505301020206000000000000008b
if wanted cloak-dips; then
    if [ -z "${CLOAK_ZIP:-}" ]; then
        echo "cloak-dips"; echo "  (left out: CLOAK_ZIP isn't set)"
    else
        # (a) the page opened and shut with nothing changed (the game's
        # picture back whole), then 5 lives: cloak.dip, the board started
        # again, a game with 5 lives, and the NVRAM saved with them
        tree dips; card "$out/tree-dips" dips; cp "$out/card-dips.cdr" "$out/card-none.cdr"
        PC_CARD=$out/card-dips.cdr PC_NEED0=/ARCADE/cloak.zip PC_END=26000 PC_SCRIPT="3000:key=3 3100:key= 3500:snap=page0
            3600:key=3 3700:key= 4700:snap=back $page_5 $game" run cloak-dips 'note "CD [0-9]+/s [01]L'
        take dips cloak.dip; dip_is dips $dip_5 "5 lives"
        take dips cloak.nv; nv_is dips "lives 5 difficulty B extra yes free yes checks ok ok"
        lives_are cloak-dips floor 5
        card_fsck dips
        # (b) the same card again, the page left shut: 5 lives from the start
        PC_CARD=$out/card-dips.cdr PC_NEED0=/ARCADE/cloak.zip PC_END=26000 PC_SCRIPT="$game" run cloak-dips-kept
        lives_are cloak-dips-kept floor 5
        # (c) a card whose page was never opened: no cloak.dip, 3 lives
        PC_CARD=$out/card-none.cdr PC_NEED0=/ARCADE/cloak.zip PC_END=26000 PC_SCRIPT="$game" run cloak-dips-none
        take none cloak.dip; no_dip none
        take none cloak.nv; nv_is none "$factory"
        lives_are cloak-dips-none floor 3
        # (d) cloak.dip as firmware 1.14's menu makes it (USES dips): 16
        # zeros, the factory's settings, and the page's change written into it
        tree menu; head -c 16 /dev/zero > "$out/tree-menu/ARCADE/cloak.dip"; card "$out/tree-menu" menu
        PC_CARD=$out/card-menu.cdr PC_NEED0=/ARCADE/cloak.zip PC_END=12000 PC_SCRIPT="$page_5" run cloak-dips-menu
        take menu cloak.dip; dip_is menu $dip_5 "the menu's file, now 5 lives"
        card_fsck menu
        # (f) cloak.nv with options of its own (good checks; (c)'s NVRAM, the
        # game's own, otherwise) and no cloak.dip: the page shows them, shut
        # again changes nothing, and the game plays them (4 lives)
        tree nv; python3 -I "$here/clnv.py" set "$out/none.cloak.nv" "$out/tree-nv/ARCADE/cloak.nv" 4 D no no
        card "$out/tree-nv" nv; cp "$out/card-nv.cdr" "$out/card-nv2.cdr"
        PC_CARD=$out/card-nv.cdr PC_NEED0=/ARCADE/cloak.zip PC_END=26000 PC_SCRIPT="6000:key=3 6100:key= 6500:snap=page
            6600:key=3 6700:key= $game" run cloak-dips-nv
        take nv cloak.dip; no_dip nv
        take nv cloak.nv; nv_is nv "lives 4 difficulty D extra no free no checks ok ok"
        lives_are cloak-dips-nv floor 4
        # ... and the page had them: one change (lives 4 to 5) writes the
        # other three as the NVRAM has them (3e: 5 lives, extra no, free no, D)
        PC_CARD=$out/card-nv2.cdr PC_NEED0=/ARCADE/cloak.zip PC_END=12000 PC_SCRIPT="6000:key=3 6100:key=
            6600:joy=right 6700:joy= 7300:joy=fire 7400:joy=" run cloak-dips-nv2
        take nv2 cloak.dip; dip_is nv2 444950530102023e0000000000000097 "the NVRAM's D, no, no and 5 lives"
        take nv2 cloak.nv; nv_is nv2 "lives 5 difficulty D extra no free no checks ok ok"
        # (g) cloak.nv with bad checks (the game would take its factory
        # settings) and (a)'s cloak.dip: the game plays the file's 5 lives
        tree bad; python3 -I "$here/clnv.py" set "$out/none.cloak.nv" "$out/tree-bad/ARCADE/cloak.nv" 4 D no no --bad-checks
        cp "$out/dips.cloak.dip" "$out/tree-bad/ARCADE/cloak.dip"; card "$out/tree-bad" bad
        PC_CARD=$out/card-bad.cdr PC_NEED0=/ARCADE/cloak.zip PC_END=26000 PC_SCRIPT="$game" run cloak-dips-bad
        take bad cloak.nv; nv_is bad "lives 5 difficulty B extra yes free yes checks ok ok"
        lives_are cloak-dips-bad floor 5
        # (h) MAME's DIP switches too: CREDITS (the page's sixth line) to
        # FREE PLAY, and the game starts with 1 and no coin
        tree free; card "$out/tree-free" free
        PC_CARD=$out/card-free.cdr PC_NEED0=/ARCADE/cloak.zip PC_END=26000 PC_SCRIPT="6000:key=3 6100:key=
            6200:joy=down 6300:joy= 6400:joy=down 6500:joy= 6600:joy=down 6700:joy= 6800:joy=down 6900:joy=
            7000:joy=down 7100:joy= 7200:joy=right 7300:joy= 7400:joy=right 7500:joy= 7600:joy=right 7700:joy=
            7900:snap=page 8000:key=3 8100:key= 21000:key=1 21150:key= 24000:snap=floor" run cloak-dips-free
        take free cloak.dip; dip_is free 44495053010200040000000000000088 "free play"
        lives_are cloak-dips-free floor 3
    fi
fi

# The restart (the page's, after a change) against a cold start, on MAME's
# board code alone (test/clboot.c, the set unzipped): the board's every RAM,
# bitmap, pen, the picture, the sound and both CPUs, frame by frame
if wanted cloak-restart; then
    echo "cloak-restart"
    if [ -z "${CLOAK_ZIP:-}" ]; then
        echo "  (left out: CLOAK_ZIP isn't set)"
    else
        r=$out/restart
        rm -rf "$r"; mkdir -p "$r/set"
        unzip -q -o "$CLOAK_ZIP" -d "$r/set"
        cc -O2 -Wall -Wextra -Werror -I "$top/src/cloak" -I "$top/lib" -o "$r/clboot" "$here/clboot.c" \
            "$top/src/cloak/cl.c" "$top/src/cloak/m6502.c" "$top/src/cloak/clopts.c" "$top/lib/dips/dips.c" -lm \
            2>"$r/build.log" || { echo "  FAIL: clboot's build"; head "$r/build.log"; status=1; }
        if [ -x "$r/clboot" ]; then
            # a game for 50 s, the page's change (5 lives, extra no, free no,
            # D), the restart with the characters' and sprites' ROMs wiped:
            # 30 s from it, and 30 s from a cold start with that NVRAM
            "$r/clboot" "$r/set" -play 3000 -put 3e -nvat "$r/at.nv" -frames 1800 -out "$r/restart.rec" >/dev/null
            "$r/clboot" "$r/set" -nv "$r/at.nv" -frames 1800 -out "$r/cold.rec" >/dev/null
            if cmp -s "$r/restart.rec" "$r/cold.rec"; then echo "  restart: 1800 frames the same as a cold start's ($(python3 -I "$here/clnv.py" show "$r/at.nv"))"
            else echo "  FAIL: the restart isn't a cold start: $(cmp "$r/restart.rec" "$r/cold.rec")"; status=1; fi
            # (and the records can tell: a cold start with a blank NVRAM isn't it)
            "$r/clboot" "$r/set" -frames 1800 -out "$r/blank.rec" >/dev/null
            if cmp -s "$r/restart.rec" "$r/blank.rec"; then echo "  FAIL: a blank NVRAM's start is the same too"; status=1
            else echo "  (a blank NVRAM's start differs, as it should)"; fi
            # clopts_put() on an NVRAM the game would start afresh (blank, or
            # bad checks over (c)'s): 60 s on, the same NVRAM as the game's own
            for nv in blank bad; do
                n=
                if [ $nv = bad ]; then
                    [ -f "$out/none.cloak.nv" ] || { echo "  (bad checks: left out, cloak-dips's (c) first)"; continue; }
                    python3 -I "$here/clnv.py" set "$out/none.cloak.nv" "$r/bad.nv" 4 D no no --bad-checks; n="-nv $r/bad.nv"
                fi
                # shellcheck disable=SC2086
                "$r/clboot" "$r/set" $n -frames 3600 -nvout "$r/$nv-game.nv" -out "$r/$nv-game.rec" >/dev/null
                # shellcheck disable=SC2086
                "$r/clboot" "$r/set" $n -put 04 -frames 3600 -nvout "$r/$nv-put.nv" -out "$r/$nv-put.rec" >/dev/null
                if cmp -s "$r/$nv-game.nv" "$r/$nv-put.nv"; then echo "  first start ($nv): the NVRAM the game's own makes"
                else echo "  FAIL: first start ($nv): $(cmp "$r/$nv-game.nv" "$r/$nv-put.nv")"; status=1; fi
            done
        fi
    fi
fi
[ $status = 0 ] && echo "all passed" || echo "FAILED"
exit $status
