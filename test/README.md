# Tests

All of them need the original in `original/`, Python 3.9 or later and a C compiler (`cc`). Their output goes to `build/test/`.

| Test | What it checks |
|---|---|
| `rules/compare.py [PASSES [SEED]]` | The rules, on this computer, beside the original in a 128K Spectrum. Each of the 151 rooms is a case, with keys by a formula. The state before each pass must be equal: every thing, its place in the lists, and the hero |
| `rules/screens.py` | The drawing of every room, in black and white, against the original's screen |
| `sound/sounds.py` | What each sound writes to the AY, frame by frame, against the original |
| `next/passes.py [PASSES [SEED [BUILD]]]` | The same cases on the Next against the rules on this computer. It also shows the frames of a pass, the new pictures for each frame, and the stack that is never used |
| `next/pictures.py [PASSES [SEED [BUILD]]]` | The screen of the Next against a room that is painted here in colour: sprites, their order, cuts and colours. It needs Pillow and the PNGs in `art/`, which `tools/masks.py png` makes |
| `next/costs.py ROOM [PASSES [BUILD]]` | The time of each part of a pass in one room |
| `next/look.sh NAME SECONDS KEYS SNAPS [BUILD]` | Runs the game with keys and saves pictures, to look at pages. `look.lua` describes the keys, and how to write a late state |

`BUILD` is `release` or `debug`. The tests on the Next start the NEX from NextZXOS on a copy of the SD card, and read its memory through the link map.

## What they need

| Variable | What |
|---|---|
| `PINESY` | the emulator: MAME with its options after `--` |
| `BATMAN_ROMS` | the folder of MAME's ROM sets, with `spec128` |
| `PINESY_HARNESS` | the folder of pinesy-harness, which starts the Next from a copy of an SD card |
| `PINESY_HARNESS_IMAGES` | a folder for the copies of the SD card |

A test that misses one of them stops and names it. These are for a choice:

| Variable | What |
|---|---|
| `BATMAN_RUN` | another folder in `build/test/` than `next`, to run two of `next/` at the same time. Give each its own `PINESY_HARNESS_IMAGES` too |
| `BATMAN_HZ` | 60 for 60 Hz |
| `BATMAN_NET` | 1: `look.sh` downloads the original from the server, at real speed |
