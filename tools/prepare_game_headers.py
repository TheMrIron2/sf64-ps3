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
output = args.output / 'PR/gbi.h'
output.parent.mkdir(parents=True, exist_ok=True)
output.write_text(source)
