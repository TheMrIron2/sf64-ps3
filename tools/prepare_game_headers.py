#!/usr/bin/env python3
"""Prepare N64 graphics layouts for the PPU without editing imported source."""
import argparse
from pathlib import Path
import re

parser = argparse.ArgumentParser()
parser.add_argument('--source', type=Path, required=True)
parser.add_argument('--output', type=Path, required=True)
args = parser.parse_args()
source = (args.source / 'include/PR/gbi.h').read_text()
for pattern, replacement, expected in [
    (r'typedef long\s+Mtx_t\[4\]\[4\];', 'typedef s32 Mtx_t[4][4];', 1),
    (r'long int\s+force_structure_alignment\[4\];', 's32 force_structure_alignment[4];', 1),
    (r'unsigned long\s+color;', 'u32 color;', 1),
    (r'unsigned long\s+(w[0-3]);', r'u32 \1;', 4),
]:
    source, count = re.subn(pattern, replacement, source)
    if count != expected:
        raise SystemExit(f'GBI layout changed: {pattern}: expected {expected}, got {count}')
# Dynamic commands receive either registered native pointers or mapped N64 addresses.
for macro, old, new in [
    ('gDma1p', '_g->words.w1 = (unsigned int)(s);', '_g->words.w1 = sf64_game_gfx_address((uintptr_t)(s));'),
    ('gSetImage', '_g->words.w1 = (unsigned int)(i);', '_g->words.w1 = sf64_game_gfx_address((uintptr_t)(i));'),
]:
    start = source.index('#define\t' + macro + '(')
    end = source.index('\n}', start) + 2
    body = source[start:end]
    if body.count(old) != 1:
        raise SystemExit(f'{macro} encoding changed; review address translation')
    source = source[:start] + body.replace(old, new) + source[end:]
old_segment = 'gMoveWd(pkt, G_MW_SEGMENT, (segment)*4, base)'
new_segment = 'gMoveWd(pkt, G_MW_SEGMENT, (segment)*4, sf64_game_gfx_address((uintptr_t)(base)))'
if source.count(old_segment) != 1:
    raise SystemExit('gSPSegment encoding changed; review address translation')
source = source.replace(old_segment, new_segment)
source = source.replace('#define\t_GBI_H_' , '#define\t_GBI_H_\n#include "sf64_ps3/gfx_address.h"', 1)
output = args.output / 'PR/gbi.h'
output.parent.mkdir(parents=True, exist_ok=True)
output.write_text(source)
