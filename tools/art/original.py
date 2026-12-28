"""The original's pictures as arrays, read through tools/map/orig.py.

get(id) gives (lit, solid): `lit` is True where a pixel has ink, `solid` where
the picture hides what is behind it. A picture with no mask is solid all over.
"""
import json
import os
import sys

import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.dont_write_bytecode = True
sys.path.insert(1, os.path.join(ROOT, 'tools', 'map'))
from orig import MEM, screen_rows  # noqa: E402,F401

with open(os.path.join(ROOT, 'tools', 'map', 'map.json')) as _f:
    ITEMS = {i['id']: i for i in json.load(_f)}


def bits(address, width, height):
    data = np.frombuffer(bytes(MEM[address:address + width * height]), np.uint8).reshape(height, width)
    return np.unpackbits(data, axis=1).astype(bool)


def get(name):
    i = ITEMS[name]
    address, width, height = int(i['address'], 16), i['width_bytes'], i['height'] * i.get('count', 1)
    lit = bits(address, width, height)
    if i.get('mask') == 'after':
        return lit, lit | ~bits(address + width * height, width, height)
    return lit, np.ones_like(lit)
