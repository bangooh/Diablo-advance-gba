"""Generate a private local converter from the two verified builds."""
from pathlib import Path
import sys,base64,json,hashlib
BASE='3ae78aba7c967a2c689930a5efb029e4b1a5d8e9c58b416573a9b869dfc6fb2b'
TARGET='37b22b6dba2b66794a981e390a525bdfeaef2b04f695d82ef70a1665984a4408'
def delta(src,dst):
    if hashlib.sha256(src).hexdigest()!=BASE or hashlib.sha256(dst).hexdigest()!=TARGET:
        raise ValueError('Unexpected source or target ROM')
    changes=[]
    for i in range(0,len(src),64):
        if src[i:i+64]==dst[i:i+64]:continue
        if changes and changes[-1][1]==i:changes[-1][1]+=64
        else:changes.append([i,i+64])
    return [[i,base64.b64encode(dst[i:j]).decode()]for i,j in changes]
def apply(src,changes):
    if hashlib.sha256(src).hexdigest()!=BASE:raise ValueError('Invalid base')
    out=bytearray(src)
    for i,encoded in changes:
        v=base64.b64decode(encoded);out[i:i+len(v)]=v
    if hashlib.sha256(out).hexdigest()!=TARGET:raise ValueError('Invalid result')
    return out
if __name__=='__main__':
    x,y=[Path(p).read_bytes()for p in sys.argv[1:]]
    data=delta(x,y)
    if apply(x,data)!=y:raise ValueError('Mismatch')
    html=Path('template.html').read_text().replace('__SRC__',BASE).replace('__DST__',TARGET).replace('__DATA__',json.dumps(data))
    Path('Quarter-P2-Converter.html').write_text(html)
