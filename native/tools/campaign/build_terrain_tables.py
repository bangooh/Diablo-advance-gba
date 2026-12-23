from pathlib import Path
import struct
R=Path(__file__).resolve().parents[2]
lines=['/* Generated from native TIL/SOL; piece IDs remain region-local. */']
for region in (2,3,4):
 base=R/f'campaign-assets/Levels/L{region}Data'
 for ext,typ in [('TIL','uint16_t'),('SOL','uint8_t')]:
  raw=(base/f'L{region}.{ext}').read_bytes();v=struct.unpack('<'+'H'*(len(raw)//2),raw) if ext=='TIL' else raw
  lines.append('static const '+typ+f' campaignL{region}{ext}[]={{'+','.join(map(str,v))+'};')
(R/'campaign/terrain_tables.inc').write_text('\n'.join(lines)+'\n')
