"""Derive sparse HUD dome runs from the current source mask, without RAM caches."""
from pathlib import Path
import re

def build(root):
    text=(root/'panel_assets.h').read_text()
    mask=list(map(int,re.search(r'panelTopMask\[720\]=\{([^}]+)',text)[1].split(',')))
    spans=[]
    for y in range(6):
        x=0
        while x<240:
            if not (mask[y*120+x//2]>>(x%2*8))&255:x+=1;continue
            start=x
            while x<240 and (mask[y*120+x//2]>>(x%2*8))&255:x+=1
            spans.append((y,start,x))
    covered={(y,x) for y,start,end in spans for x in range(start,end)}
    expected={(y,x) for y in range(6) for x in range(240) if (mask[y*120+x//2]>>(x%2*8))&255}
    assert covered==expected and sum(end-start for y,start,end in spans)==len(expected)
    (root/'panel_spans.h').write_text('/* Generated from panelTopMask by build_panel_spans.py. */\nstatic const u8 panelDomeSpans[][3]={'+','.join('{'+','.join(map(str,t))+'}' for t in spans)+'};\n')
    return len(spans),len(covered)

if __name__=='__main__':print('HUD spans / pixels:',build(Path(__file__).resolve().parents[2]))
