/* The RAM of the game, in 8K pages. src/spooge.h has the pages of the start-up,
 * gfx/pictures.json those of the original and of the pictures.
 *
 * 18 to 23    Layer 2, what the player sees
 * 32, 33      code bank rules (banks.mk)
 * 34, 35      code bank view (banks.mk)
 * 48 to 53    the original from 0x4000, as the loader leaves it
 * 54 to 68    the pictures
 * 70 to 75    the picture that is being drawn, in the form of Layer 2
 * 76          the palettes of the rooms
 * 77          the sprites of the pictures that wait, and the cell of movers.c
 *
 * After the start, the CPU sees:
 * 0x0000      a page of pictures, 0x2000 a page of the drawing
 * 0x4000      pages 48 and 49, so ORIG() works in every bank
 * 0x8000      main memory, 0xC000 a code bank */
#ifndef PAGES_H
#define PAGES_H

#define BANK_RULES      16
#define BANK_VIEW       17
#define PAGE_ORIG       48
#define PAGE_FRONT      18
#define PAGE_BACK       70
#define PAGE_PALETTES   76
#define PAGE_QUEUE      77

#endif
