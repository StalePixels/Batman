# Batman Enhancer

The isometric Batman of 1986 for the ZX Spectrum, by Jon Ritman and Bernie Drummond for Ocean, as a program of its own for the ZX Spectrum Next. It is the same game: the same 151 rooms, rules, timing, controls and sounds of the 128K version. The pictures have 256 colours, and everything that moves goes smoothly at 50 or 60 pictures a second. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/turtles.png" width="256" height="192" alt="Batman by the turtles, in a room of red and green arches"> <img src="docs/screenshots/blocks.png" width="256" height="192" alt="A room full of blocks, with two rooms behind it"> <img src="docs/screenshots/flames.png" width="256" height="192" alt="A magenta room with flames on its walls">

Robin is missing. Find the seven parts of the Batcraft, bring Batman back to it, and take the controls.

## Get the game

The game is on SPUN, the Next's package manager: [Batman Enhancer](https://spun.nextbestnetwork.com/catalogue/6m6i54). On a Next with SPUN:

```
.spun get 6m6i54
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/6m6i54/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/batman](https://www.stalepixels.com/dev/spooge/batman/).

## What you need

- A ZX Spectrum Next, with 1 MB or 2 MB.
- `Batman.nex`.
- The original tape file, `Batman (The Hit Squad).tzx`, 49828 bytes. The program reads its pictures, rooms and tunes from it. Put it in the folder of `Batman.nex`. When it is not there and the Next is on a WiFi network, the program downloads it at the first start.

You must own the original or be allowed to use it. It belongs to its owners.

## Controls

| What | Keys |
|---|---|
| left, right | O or 6, P or 7 |
| up, down | Q or 9, A or 8 |
| jump | 0, SPACE, SYMBOL SHIFT, M, N, B |
| carry | CAPS SHIFT, Z, X, C, V, SPACE |
| pause | 1 |

A Kempston joystick in the first port moves and jumps. The first page asks for the controller: "Fuller" is the same joystick here. "Select the keys" in the menu changes the keys.

At the start Batman has nothing. The boots let him jump, the bag lets him carry, the belt slows his fall, and with the thruster he can steer in the air.

## Build

You need Docker, git, GNU make and Python 3.9 or later. After a clone, get the framework:

```
git submodule update --init
```

```
make            build/debug/Batman.nex
make release    build/release/Batman.nex
```

The build does not need the original. The tools for the pictures, the map and the tests read it in `original/`, which git ignores.

## More

- [AGENTS.md](AGENTS.md): how the program works.
- [docs/map.md](docs/map.md): the original, its data and its rules.
- [gfx/README.md](gfx/README.md): pictures and masks. [tools/art/README.md](tools/art/README.md): the programs that paint them.
- [test/README.md](test/README.md): the tests.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
