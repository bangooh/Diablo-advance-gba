"""Native shoreline identity, bank bounds and hardware tile budget."""
from pathlib import Path
import re,json
R=Path(__file__).resolve().parents[2];h=(R/'campaign/town_assets.h').read_text();b=(R/'campaign/town-bank.bin').read_bytes();report=json.loads((R/'campaign/town-hardware.json').read_text())
def arr(name):return list(map(int,re.findall(r'\d+',re.search(r'\b'+name+r'\[[^;]+?=\{(.*?)\};',h,re.S)[1])))
off=int(re.search('townHardwareFloorOffset=(\\d+)',h)[1]);count=report['variants'];assert count<255 and off+count*1024<=len(b)
packed=int(re.search(r'townHardwareTilesOffset=(\d+)',h)[1])
for p in range(count):
 expected=bytes(b[off+p*1024+((t//2)*16+r*2)*32+(t%2)*16+x*2] for t in range(4) for r in range(8) for x in range(8))
 assert b[packed+p*256:packed+(p+1)*256]==expected,p
# The first five are land medoids. Every following near pattern must remain
# byte-identical to the original diamond after the same palette/orientation.
floors=arr('townFloorOffsets');pieces=arr('townPieces');patterns=arr('townGroundPatterns');water=arr('townWaterCells');checked=set()
for i,p in enumerate(patterns):
 if p<5:continue
 source=b[floors[pieces[i]]:floors[pieces[i]]+1024];actual=b[off+p*1024:off+(p+1)*1024];assert source==actual,(i,p);checked.add(p)
assert len(checked)==len(report['representatives'])-5
assert sum(water)==report['water_cells'];assert len(arr('townBridgeCells'))==12
print('PASS',len(checked),'native water/bank/bridge patterns byte-identical;',count,'ROM variants with exact hardware sampling; bridge markers 6')
