#!/usr/bin/env python3
"""Extracts the test pieces from a GOTY main.pak (XOR 0xF7 table, see src/goty). Usage: extract_pieces.py main.pak out_dir"""
import os, struct, sys

KEY = 0xF7
WANT = {
    'images\\reloaded\\zombatar_bg.jpg': 'bg.jpg',
    'images\\zombatar_clothes_1.png': 'clothes1.png',
    'images\\zombatar_hair_1.png': 'hair1.png',
    'images\\zombatar_hair_1_mask.png': 'hair1_mask.png',
    'images\\zombatar_eyewear_1.png': 'eyewear1.png',
    'images\\zombatar_eyewear_1_mask.png': 'eyewear1_mask.png',
}

def main(pak_path, out_dir):
    data = bytes(b ^ KEY for b in open(pak_path, 'rb').read())
    pos, entries = 8, []
    while data[pos] != 0x80:
        pos += 1                      # flags
        nl = data[pos]; pos += 1
        name = data[pos:pos + nl].decode('latin1'); pos += nl
        size = struct.unpack('<I', data[pos:pos + 4])[0]; pos += 12  # size + FILETIME
        entries.append((name, size))
    pos += 1
    os.makedirs(out_dir, exist_ok=True)
    offset = pos
    for name, size in entries:
        if name in WANT:
            open(os.path.join(out_dir, WANT[name]), 'wb').write(data[offset:offset + size])
            print('extracted', WANT[name])
        offset += size

if __name__ == '__main__':
    if len(sys.argv) != 3:
        sys.exit('usage: extract_pieces.py main.pak out_dir')
    main(sys.argv[1], sys.argv[2])
