#!/usr/bin/env python3
"""Generate relocation records for original static game display lists."""
import argparse
from pathlib import Path
import re

parser = argparse.ArgumentParser()
parser.add_argument('--source', required=True, type=Path)
parser.add_argument('--output', required=True, type=Path)
args = parser.parse_args()
source = args.source.read_text()
list_re = re.compile(r'\bGfx\s+(\w+)\s*\[\s*\]\s*=\s*\{(.*?)\};', re.S)
command_re = re.compile(r'\b(gsSPVertex|gsDPLoadTileTexture)\s*\(\s*([A-Za-z_]\w*)\s*,')
records = []

def replace_list(match):
    name = match.group(1)
    body = match.group(2)
    supported = {'gsSPVertex', 'gsDPLoadTileTexture', 'gsDPSetPrimColor',
                 'gsDPSetupTile', 'gsSP1Triangle', 'gsSP1Quadrangle',
                 'gsSPLine3D', 'gsSPEndDisplayList'}
    commands = set(re.findall(r'\b(gs\w+)\s*\(', body))
    if commands - supported:
        raise ValueError(f'{name}: unreviewed commands {sorted(commands - supported)}')
    address_commands = re.findall(r'\b(?:gsSPVertex|gsDPLoadTileTexture)\s*\(', body)
    if len(address_commands) != len(command_re.findall(body)):
        raise ValueError(f'{name}: unsupported address expression in static command')
    def replace_command(command):
        marker = 0x7e000001 + len(records)
        opcode = 0x04 if command.group(1) == 'gsSPVertex' else 0xfd
        symbol = command.group(2)
        records.append((name, marker, opcode, symbol))
        return command.group(0).replace(symbol, f'0x{marker:08x}U', 1)
    return match.group(0).replace(body, command_re.sub(replace_command, body), 1)

source = list_re.sub(replace_list, source)
if not records:
    raise SystemExit(f'{args.source}: no relocations found')
name = args.source.stem
source += '\n#include "sf64_ps3/gfx_reloc.h"\n'
source += f'const Sf64GfxRelocation *sf64_{name}_relocations(size_t *count) {{\n'
source += '    static const Sf64GfxRelocation records[] = {\n'
for display_list, marker, opcode, symbol in records:
    source += (f'        {{ {display_list}, sizeof({display_list}) / sizeof(Gfx), '
               f'0x{marker:08x}U, 0x{opcode:02x}U, {symbol}, sizeof({symbol}) }},\n')
source += '    };\n    *count = sizeof(records) / sizeof(records[0]);\n    return records;\n}\n'
args.output.parent.mkdir(parents=True, exist_ok=True)
args.output.write_text(source)
