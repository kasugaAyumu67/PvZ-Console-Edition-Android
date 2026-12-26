#!/usr/bin/env python3
"""Extracts the Zombatar art the creation screen needs from a GOTY main.pak (XOR 0xF7 table).

Usage: extract_pieces.py main.pak out_dir
The output names are the ones LoadScreenAssets (src/zombatar_render/zombatar_screen_draw.cpp) reads.
"""
import os
import struct
import sys

KEY = 0xF7

WANT = {
    'images\\reloaded\\zombatar_bg.jpg': 'bg.jpg',
    'images\\zombatar_widget_bg.png': 'widget_bg.png',
    'images\\zombatar_widget_inner_bg.png': 'inner_bg.png',
    'images\\zombatar_accessory_bg.png': 'cell_bg.png',
    'images\\zombatar_accessory_bg_highlight.png': 'cell_highlight.png',
    'images\\zombatar_accessory_bg_none.png': 'cell_none.png',
    'images\\zombatar_colorpicker.png': 'colorpicker.png',
    'images\\zombatar_skin_button.png': 'tab_skin.png',
    'images\\zombatar_hair_button.png': 'tab_hair.png',
    'images\\zombatar_fhair_button.png': 'tab_fhair.png',
    'images\\zombatar_tidbits_button.png': 'tab_tidbits.png',
    'images\\zombatar_eyewear_button.png': 'tab_eyewear.png',
    'images\\zombatar_clothes_button.png': 'tab_clothes.png',
    'images\\zombatar_accessory_button.png': 'tab_accessory.png',
    'images\\zombatar_hats_button.png': 'tab_hats.png',
    'images\\zombatar_backdrops_button.png': 'tab_backdrops.png',
    'images\\zombatar_finished_button.png': 'finished.png',
    'images\\zombatar_view_button.png': 'view.png',
    'images\\zombatar_back_button.png': 'back.png',
    'images\\zombatar_clothes_1.png': 'clothes1.png',
    'images\\zombatar_hair_1.png': 'hair1.png',
    'images\\zombatar_hair_1_mask.png': 'hair1_mask.png',
}
for i in range(1, 17):
    WANT[f'images\\zombatar_hair_{i}.png'] = f'hair{i}.png'

# Every part image and mask of the pages that have a grid, named <page>_<n>.png and <page>_<n>_mask.png in parts/.
PART_PAGES = ['accessory', 'clothes', 'eyewear', 'facialhair', 'hair', 'hats', 'tidbits']
for page in PART_PAGES:
    for n in range(1, 40):
        WANT[f'images\\zombatar_{page}_{n}.png'] = f'parts\\{page}_{n}.png'
        WANT[f'images\\zombatar_{page}_{n}_mask.png'] = f'parts\\{page}_{n}_mask.png'
WANT['images\\zombatar_zombie_blank.png'] = 'zombie_blank.png'
WANT['images\\zombatar_zombie_blank_skin.png'] = 'zombie_blank_skin.png'
# Backdrops, in the order of the backdrop page (index 0..4), the colours frame and the "none" swatch.
for name, f in [('crazydave', 'backdrop0.png'), ('menu', 'backdrop1.png'), ('menu_dos', 'backdrop2.png'),
                ('roof', 'backdrop3.png'), ('blank', 'backdrop4.png')]:
    WANT[f'images\\zombatar_background_{name}.png'] = f'backgrounds\\{f}'
WANT['images\\zombatar_colors_bg.png'] = 'colors_bg.png'
WANT['images\\zombatar_widget_bg.png'] = 'frame.png'
WANT['images\\zombatar_colorpicker_none.png'] = 'colorpicker_none.png'

# Extra top-level names that LoadScreenAssets reads from the same pak entries (WANT keeps one target per entry).
EXTRA_TARGETS = {
    'images\\zombatar_widget_bg.png': ['widget_bg.png'],
    'images\\zombatar_clothes_1.png': ['clothes1.png'],
    'images\\zombatar_hair_1.png': ['hair1.png'],
    'images\\zombatar_hair_1_mask.png': ['hair1_mask.png'],
}


def main(pak_path, out_dir):
    data = bytes(b ^ KEY for b in open(pak_path, 'rb').read())
    pos, entries = 8, []
    while data[pos] != 0x80:
        pos += 1                      # flags
        nl = data[pos]
        pos += 1
        name = data[pos:pos + nl].decode('latin1')
        pos += nl
        size = struct.unpack('<I', data[pos:pos + 4])[0]
        pos += 12                     # size + FILETIME
        entries.append((name, size))
    pos += 1
    os.makedirs(out_dir, exist_ok=True)
    offset = pos
    found = set()
    for name, size in entries:
        if name in WANT:
            # One pak entry can feed several names: the part grids use parts\ and the
            # LoadScreenAssets names (hair1.png, clothes1.png, ...) live at the top level.
            for target in [WANT[name], *EXTRA_TARGETS.get(name, [])]:
                full = os.path.join(out_dir, target.replace('\\', os.sep))
                os.makedirs(os.path.dirname(full), exist_ok=True)
                open(full, 'wb').write(data[offset:offset + size])
            found.add(name)
        offset += size
    missing = sorted(k for k in WANT if k not in found)
    print(f'extracted {len(found)} files; not in this pak: {len(missing)}')
    for k in missing:
        print('  missing:', k)


if __name__ == '__main__':
    if len(sys.argv) != 3:
        sys.exit('usage: extract_pieces.py main.pak out_dir')
    main(sys.argv[1], sys.argv[2])
