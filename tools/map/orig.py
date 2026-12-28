#!/usr/bin/env python3
"""Memory as the original game has it when it runs, read from the TZX.

LOADED is 64K as the loader leaves it. MEM is 64K after the game's own start
on a 128K machine: the part from 0xA4C4 up is moved, and routines for the AY
sound replace those for the beeper. MUSIC is the block that the start puts at
0xC000 in RAM bank 1. SRC has the file offset of each byte of MEM, or -1 for a
byte that the file does not have, and MUSIC_SRC those of MUSIC. Run as a program, it writes the game's block and the
loading screen to build/map/.
"""
import os
import struct
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'build', 'map')
with open(os.path.join(ROOT, 'original', 'Batman (The Hit Squad).tzx'), 'rb') as _f:
    TZX = _f.read()

# file offset, length, address
SCREEN = (2163, 6912, 0x4000)
GAME = (9075, 40751, 0x5B00)
START = 0x6580

MEM = bytearray(65536)
SRC = [-1] * 65536


def load(block):
    offset, length, address = block
    MEM[address:address + length] = TZX[offset:offset + length]
    SRC[address:address + length] = range(offset, offset + length)


def png(path, rows, scale=1):
    """Writes rows of (r, g, b) pixels."""
    raw = b''
    for row in rows:
        raw += (b'\0' + b''.join(bytes(p) * scale for p in row)) * scale

    def chunk(kind, body):
        return struct.pack('>I', len(body)) + kind + body + struct.pack('>I', zlib.crc32(kind + body))
    head = struct.pack('>IIBBBBB', len(rows[0]) * scale, len(rows) * scale, 8, 2, 0, 0, 0)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', head) + chunk(b'IDAT', zlib.compress(raw)) + chunk(b'IEND', b''))


def colour(attr, ink):
    c = attr & 7 if ink else attr >> 3 & 7
    level = 255 if attr & 64 else 205
    return tuple(level if c & bit else 0 for bit in (2, 4, 1))


def screen_rows(screen):
    return [[colour(screen[6144 + (y >> 3) * 32 + (x >> 3)],
                    screen[(y & 192) << 5 | (y & 7) << 8 | (y & 56) << 2 | x >> 3] >> (7 - (x & 7)) & 1)
             for x in range(256)] for y in range(192)]


def copy(source, to, length):
    data, places = LOADED[source:source + length], LOADED_SRC[source:source + length]
    MEM[to:to + length] = data
    SRC[to:to + length] = places


load(SCREEN)
load(GAME)
LOADED, LOADED_SRC = bytes(MEM), list(SRC)

# What the routine at 0xA450 does on a 128K machine.
copy(0xA4C4, 0xA838, 0x555C)
MUSIC, MUSIC_SRC = LOADED[0x9FF0:0xA384], LOADED_SRC[0x9FF0:0xA384]
copy(0xA384, 0x8634, 0x70)
for _n in range(18):
    _at = 0xA3F4 + 4 * _n
    copy(_at + 2, LOADED[_at] | LOADED[_at + 1] << 8, 2)
copy(0xA43C, 0x8EE3, 0x14)

if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, 'game_5b00.bin'), 'wb') as f:
        f.write(TZX[GAME[0]:GAME[0] + GAME[1]])
    png(os.path.join(OUT, 'loading.png'), screen_rows(MEM[0x4000:0x5B00]), 2)
