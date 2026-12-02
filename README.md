# Cloak & Dagger

This plugin plays Atari's 1983 Cloak & Dagger arcade game on the ColecoVision. It needs the game's ROMs from MAME, which you supply.

## Setup

1. Copy `CLOAK.CVP` into the `/PLUGINS` folder on the card.
2. Put MAME's `cloak.zip` anywhere on the card, as it is, or the files from it loose. The cart looks for `/ARCADE/cloak.zip` first. If it isn't there, the cart asks you to pick it the first time and remembers where it is. For loose files, pick any one of them. Cart firmware older than 1.11 looks only in `/ARCADE`, `/CLOAK` and `/CLOAK.ZIP`.
3. Start Cloak & Dagger from the Plugins page in the menu.

The files can have any names, because the plugin knows each ROM by its size and contents. If a ROM is missing, the screen names it.

## Controls

The arcade game has two 8-way sticks, one to move Agent X and one to fire, and a button.

On the ColecoVision controller:

- The joystick moves Agent X.
- Hold the left fire button and the joystick fires that way instead.
- The right fire button is the arcade's button.
- Keypad * or # adds a coin.
- Keypad 1 starts a one-player game, and keypad 2 a two-player game.
- Keypad 3 opens the game's settings: lives, extra lives, free games, difficulty and coins. The stick picks one and changes it, fire or 3 goes back, and 0 puts back the factory's settings. A change starts the game again.
- Press RESET on the console to go back to the menu, or hold both fire buttons and \* for 2 seconds (Select and Start on a USB pad).

On a USB pad, through a powered hub:

- The D-pad or the left stick moves Agent X.
- The right stick fires that way. The four face buttons fire too, each its own way (left, up, right, down), for pads with one stick.
- A shoulder button is the arcade's button.
- Minus adds a coin, and Plus starts a one-player game.
- Home opens the settings.

## Picture and sound

The arcade screen is 256 by 232 pixels. The ColecoVision shows 256 by 192, so the plugin joins two lines into one in each band of eight, or two pairs in some bands, and keeps any line one pixel thin. Text and the floors' edges stay whole.

Colors are the nearest of the ColecoVision's 15. Each run of eight pixels can only have two of them, so a few edges where three colors meet look rougher than in the arcade.

The two sound chips play through the ColecoVision's sound chip as 5,962 samples a second.

The high scores are saved as `cloak.nv` in the same folder as the set when you press RESET to go back to the menu. Versions before 0.1.9 kept them in `/CLOAK/CLOAK.NV`, which is the same file while the set is in `/CLOAK`. If you move the set, move that file with it as `cloak.nv`. The file is the same as MAME's `nvram/cloak/nvram`, so you can copy it either way.

The settings are kept in `cloak.dip` next to the set, made the first time you change one. Lives, extra lives, free games and difficulty are also kept in `cloak.nv`, as the game keeps them. Without a `cloak.dip`, the settings page starts from the ones in `cloak.nv`, so a `cloak.nv` from MAME brings its settings with it.

## Credits

The arcade emulation is a port of MAME 0.288's code, under the BSD-3-Clause license. Its authors are:

- Dan Boris and Mirko Buffoni, for the Cloak & Dagger driver.
- Olivier Galibert, for the 6502 CPU.
- Brad Oliver, Eric Smith and Juergen Buchmueller, for the POKEY sound chip.
- Aaron Giles, for MAME's scheduler, screen and NVRAM.
- Nicola Salmoria and Aaron Giles, for the graphics decoding.
- AJR, for the 74LS259 latch.
- Couriersud, for the resistor network colors.

You can find MAME at https://www.mamedev.org. The zip reader follows Mark Adler's puff, from zlib. USB support comes from TinyUSB by Ha Thach, under the MIT license. The Xbox pad support is ported from OGX-Mini by wiredOpposite, OpenStickCommunity, Jason Skuby and Ryan Wendland, under the MIT license.

The plugin itself is by Parrot Cart, and it's free. Its source is in this repository, https://github.com/plasticbugs/parrot-plugin-cloak.

Cloak & Dagger is a trademark of its owner. This plugin isn't made or approved by them. It doesn't include any game ROMs.

## Build it yourself

You need the Raspberry Pi Pico SDK 2.1.1, an Arm GNU toolchain, CMake,
Ninja, Python 3, sjasmplus and picotool. Releases are built with the Arm
GNU Toolchain 9-2019-q4 (GCC 9.2.1) and picotool 2.3.1. With those you get
the same file, byte for byte.

```sh
cmake -B build -G Ninja -DPICO_SDK_PATH=$HOME/pico-sdk
ninja -C build
```

This makes `build/CLOAK.CVP`. Copy it into the `/PLUGINS` folder on the card.

On Ubuntu, `tools/ci/setup.sh` installs the same tools that GitHub uses to
build each release.

`CART-README.md` is the text the cart shows on the plugin's page. This
README starts with the same text.

## Tests

`test/run.sh` runs the plugin on the starter kit's model of the console
(https://github.com/plasticbugs/parrot-plugin-template, with `lib/dips`),
then plays the lists it sent on the real frame kernel in headless MAME. The
ones that play the game take your own MAME set, which never goes in the
repository. `MAME_ROMPATH` is a folder with the ColecoVision's BIOS for the
MAME step.

```sh
PARROTCART_KIT=path/to/kit CLOAK_ZIP=path/to/cloak.zip MAME_ROMPATH=path/to/bios test/run.sh
```

- `test/run.sh cloak`: no card, then a game from the set.
- `test/run.sh cloak-dips`: the settings page. 5 lives set, kept in `cloak.dip` and in `cloak.nv`, and a game started again with them. Then the same card with the page left shut, a card whose page was never opened, the menu's empty `cloak.dip`, a `cloak.nv` with settings of its own and no `cloak.dip`, a `cloak.nv` with bad checksums next to a `cloak.dip`, and free play set on the page.
- `test/run.sh cloak-restart`: the game started again after a change, frame by frame against a cold start with the same NVRAM (`test/clboot.c`), and the factory settings the plugin writes against the ones the game writes itself.

## License

The plugin is under the BSD 3-Clause license (`LICENSE`). `THIRD-PARTY.md`
lists the parts that came from elsewhere, and their licenses.
