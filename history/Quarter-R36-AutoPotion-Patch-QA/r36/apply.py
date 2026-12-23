#!/usr/bin/env python3
"""Reproduce the exact R36 ROM from the matching user-owned R35 test ROM."""
import hashlib, json, struct, sys
from pathlib import Path
here=Path(__file__).resolve().parent
meta=json.loads((here/'build.json').read_text())
if len(sys.argv)!=3:
    raise SystemExit('Usage: python apply.py R35.gba R36.gba')
src,dst=map(Path,sys.argv[1:])
rom=bytearray(src.read_bytes())
if len(rom)!=meta['bytes'] or hashlib.sha256(rom).hexdigest()!=meta['input_sha256']:
    raise SystemExit('Incorrect R35 baseline SHA-256')
if dst.exists():
    raise SystemExit('Refusing to overwrite existing output')
for h in meta['hook_records']:
    pos=int(h['offset'],16)
    if struct.unpack_from('<I',rom,pos)[0]!=int(h['before'],16):
        raise SystemExit('Hook precondition failed')
    struct.pack_into('<I',rom,pos,int(h['after'],16))
code=(here/'patch.bin').read_bytes()
if len(code)!=meta['code_size']:
    raise SystemExit('Incorrect code length')
start=int(meta['code_offset'],16)
rom[start:start+len(code)]=code
if hashlib.sha256(rom).hexdigest()!=meta['output_sha256']:
    raise SystemExit('Incorrect output SHA-256')
dst.write_bytes(rom)
print('PASS: R36 output SHA-256',meta['output_sha256'])
