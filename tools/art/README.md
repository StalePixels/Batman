# The painting programs

They read the original's pixels from `original/`, through `tools/map/orig.py`, and write the finished pictures to `art/`, where git ignores them. They need Pillow and numpy.

    python3 tools/art/make.py            paint all, then write the palettes and the masks
    python3 tools/art/make.py --paint    paint all, and write no masks
    python3 tools/art/sheets.py          sheets to look at, in build/art/
    python3 tools/art/sheets.py rooms    whole rooms

Names after `sheets.py` choose some sheets: `thing`, `door`, `wall`, `floor`, `scenes`, `loading`. Room numbers after `rooms`, such as `3630`, choose some rooms and show them larger. `sheets.py thing p10 p17 4` shows some pictures of a group in the colours of `scene4`.

## Files

- `palette.py`: the ramps. It writes `src/game/ramps.h` and `gfx/palettes/`.
- `original.py`: the pixels and masks of the original.
- `canvas.py`: the tools for painting: areas, steps of light, paint.
- `figures.py`: the hero and the enemies.
- `objects.py`: the gear, the furniture and the blocks.
- `scenery.py`: walls, floors, edges, doors and the font.
- `loading.py`: the loading screen.
- `rooms.c`: says which pictures make up a room. `sheets.py rooms` builds it with the game's own rules and drawing. It needs a C compiler, and `src/disk/pics.h`, which `make` writes.

## Colours

A ramp has 8 colours of one material, from dark to light, with indexes in a row. All colours are Next colours, 3 bits for each channel.

| Indexes | What |
|---|---|
| 0 to 103 | `common`: grey, suit, cape, skin, gold, red, wood, green, bone, orange, violet, aqua, blue |
| 104 to 159 | `common`: the text colours, one for each row of a letter |
| 160 to 223 | `scene0` to `scene7`: wall, trim, floor, deep, timber, metal, accent, glow |
| 224 to 226, 236 to 239 | free |
| 227 | transparent |
| 228 to 235 | `scene0` to `scene7`: leaf |
| 240 to 255 | the program |

The loading screen has a palette of its own, `loading`: the colours of `common`, and from 160 on sun, shield and night.

A picture of the room uses the name of a ramp, never a colour, so it is right in all eight scenes. `floor` keeps to the dark end of its ramp, and things to the light end of theirs.

## Light

The light comes from above. Ink under a line is one step lighter, and ink over a line is one step darker. The sides of a block have two steps, the left one lighter. Movers have no lighter side, because the game mirrors them.

## How a picture is painted

Each picture has its own function. It divides the picture into areas, and gives each area a ramp and a step for its ink, for its inner lines and for the line round it. The outline is always the original's.
