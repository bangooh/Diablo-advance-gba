from pathlib import Path
import ctypes,re,zlib,subprocess,json
R=Path(__file__).resolve().parents[2]
subprocess.run(['cc','-shared','-fPIC','-O3',str(R/'tools/campaign/lz77.c'),'-o',str(R/'build/lz77.so')],check=True)
f=ctypes.CDLL(str(R/'build/lz77.so')).campaign_lz77;f.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p];f.restype=ctypes.c_uint
arr=lambda h,n:list(map(int,re.search(n+r'\[\]=\{([^}]+)',h)[1].split(',')))
result=[]
for name in ['monster','ranged','magic','wall']:
 h=(R/('campaign/region_art.h' if name=='wall' else f'campaign/{name}_'+('assets' if name=='monster' else 'codec')+'.h')).read_text()
 data=(R/('campaign/region-walls.bin' if name=='wall' else f'campaign/{name}-pixels.bin')).read_bytes()
 if name=='monster':offs=[int(n) for n in re.findall(r'\{(\d+),',h.split('monsterFrames[]={')[1].split('};')[0])];sizes=arr(h,'campaignFrameBytes')
 else:offs=arr(h,'campaign'+name.capitalize()+'Offsets');sizes=arr(h,'campaign'+name.capitalize()+'Sizes')
 seen=set();fixed=0;lz=0;rawsize=0;out=ctypes.create_string_buffer(50000)
 for off,n in zip(offs,sizes):
  if off in seen:continue
  seen.add(off);raw=zlib.decompress(data[off:off+n],-15);rawsize+=len(raw)
  c=zlib.compressobj(9,zlib.DEFLATED,-15,8,zlib.Z_FIXED);fixed+=len(c.compress(raw)+c.flush())
  lz+=f(raw,len(raw),out)
 r=dict(bank=name,unique=len(seen),raw=rawsize,deflate=len(data),fixed=fixed,lz77=lz);result.append(r);print(r,flush=True)
(R/'build/campaign16/codec-sizes.json').write_text(json.dumps(result,indent=2))
