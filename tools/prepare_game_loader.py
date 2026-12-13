#!/usr/bin/env python3
"""Bind original scene loader calls to the native PS3 ROM loader."""
import argparse
from pathlib import Path
from extract_title_starfield_source import extract_function

parser = argparse.ArgumentParser()
parser.add_argument('--source', type=Path, required=True)
parser.add_argument('--output', type=Path, required=True)
args = parser.parse_args()
source = args.source.read_text()
replacements = {
    'Load_RomFile': '''void Load_RomFile(void* vRomAddress, void* dest, ptrdiff_t size) {
    sf64_game_loader_read_or_abort((uintptr_t)vRomAddress, dest, size);
}''',
    'Load_InitDmaAndMsg': '''void Load_InitDmaAndMsg(void) {
    sf64_game_loader_initialize_or_abort();
}''',
}
for name, replacement in replacements.items():
    original = extract_function(source, name)
    if source.count(original) != 1:
        raise SystemExit(f'cannot uniquely locate {name}')
    source = source.replace(original, replacement, 1)
source = '#include "sf64_ps3/game_loader.h"\n' + source
args.output.parent.mkdir(parents=True, exist_ok=True)
args.output.write_text(source)
