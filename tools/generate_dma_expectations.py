#!/usr/bin/env python3
"""Generate independent hashes for the original ROM DMA payloads."""
import argparse
from pathlib import Path
import struct
import zlib
from extract_title_bank import decode_mio0

p = argparse.ArgumentParser()
p.add_argument('rom', type=Path)
p.add_argument('output', type=Path)
a = p.parse_args()
rom = a.rom.read_bytes()
if rom[:4] != bytes.fromhex('80371240') or rom[0x3e:0x40] != b'E\x01':
    raise SystemExit('expected big-endian SF64 US Rev 1 ROM')
records = bytearray()
for i in range(90):
    virtual, start, end, flag = struct.unpack_from('>IIII', rom, 0xde480 + 16 * i)
    if (virtual, start, end, flag) == (0, 0, 0, 0):
        break
    if not start < end <= len(rom) or flag not in (0, 1):
        raise SystemExit(f'invalid DMA entry {i}')
    payload = rom[start:end]
    if flag:
        length = struct.unpack_from('>I', payload, 4)[0]
        payload = decode_mio0(payload, length)
    records.extend(struct.pack('>III', i, len(payload), zlib.crc32(payload)))
a.output.parent.mkdir(parents=True, exist_ok=True)
a.output.write_bytes(records)
