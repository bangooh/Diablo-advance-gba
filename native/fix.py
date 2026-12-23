from pathlib import Path
import sys
p=Path(next((arg for arg in sys.argv[1:] if arg!='--pad-rom'),'Diablo-Quarter-v0.86.gba'));b=bytearray(p.read_bytes());logo=bytes.fromhex('24 FF AE 51 69 9A A2 21 3D 84 82 0A 84 E4 09 AD 11 24 8B 98 C0 81 7F 21 A3 52 BE 19 93 09 CE 20 10 46 4A 4A F8 27 31 EC 58 C7 E8 33 82 E3 CE BF 85 F4 DF 94 CE 4B 09 C1 94 56 8A C0 13 72 A7 FC 9F 84 4D 73 A3 CA 9A 61 58 97 A3 27 FC 03 98 76 23 1D C7 61 03 04 AE 56 BF 38 84 00 40 A7 0E FD FF 52 FE 03 6F 95 30 F1 97 FB C0 85 60 D6 80 25 A9 63 BE 03 01 4E 38 E2 F9 A2 34 FF BB 3E 03 44 78 00 90 CB 88 11 3A 94 65 C0 7C 63 87 F0 3C AF D6 25 E4 8B 38 0A AC 72 21 D4 F8 07');assert len(logo)==156
b[4:160]=logo;b[160:172]=b'DIABLO QVIEW';b[172:176]=b'DQ86';b[176:178]=b'00';b[178]=0x96;b[179:189]=bytes(10);b[189]=(-sum(b[160:189])-0x19)&255;b.extend(bytes((-len(b))%4))
if '--pad-rom' in sys.argv:
    rom_size=32*1024*1024
    if len(b)>rom_size:raise SystemExit("ROM exceeds 32 MiB")
    b.extend(b"\xff"*(rom_size-len(b)))
p.write_bytes(b)
print(len(b))
