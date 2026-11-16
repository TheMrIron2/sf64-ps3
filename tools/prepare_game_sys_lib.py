#!/usr/bin/env python3
"""Use the game's declared 32-bit DMA size on the 64-bit PPU ABI."""
import argparse
from pathlib import Path

parser = argparse.ArgumentParser()
parser.add_argument('--source', type=Path, required=True)
parser.add_argument('--output', type=Path, required=True)
args = parser.parse_args()
source = args.source.read_text()
old = 'void Lib_DmaRead(void* src, void* dst, ptrdiff_t size) {'
new = 'void Lib_DmaRead(void* src, void* dst, s32 size) {'
if source.count(old) != 1:
    raise SystemExit('Lib_DmaRead definition changed; review compatibility patch')
args.output.parent.mkdir(parents=True, exist_ok=True)
args.output.write_text(source.replace(old, new))
