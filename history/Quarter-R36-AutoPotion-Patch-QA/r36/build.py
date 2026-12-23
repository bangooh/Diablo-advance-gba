#!/usr/bin/env python3
"""Hash-locked new gameplay patch for an existing R35 test ROM.
Does not extract or recreate any assets. Requires libLLVM19 ARM assembler only.
"""
import hashlib, struct, sys, tempfile, subprocess, json
from pathlib import Path
HERE=Path(__file__).resolve().parent
BASE=0x08000000; ORIGIN=0x71b494; END=0x71ba78
EXPECTED='89d8a413ea8b467ff2e5514034e51e74f2eef81192ea11f1be9df67ce7a2a00f'

def elf_text(p):
 b=p.read_bytes();assert b[:7]==b'\x7fELF\x01\x01\x01'
 off=struct.unpack_from('<I',b,32)[0];size,n,nameindex=struct.unpack_from('<HHH',b,46)
 sh=[struct.unpack_from('<10I',b,off+i*size) for i in range(n)]
 def section(i):return b[sh[i][4]:sh[i][4]+sh[i][5]]
 def name(buf,i):return buf[i:buf.index(0,i)].decode()
 names={name(section(nameindex),h[0]):i for i,h in enumerate(sh)}
 assert not any(h[1] in (4,9) and h[5] for h in sh),'Unresolved ARM relocations'
 texti=names['.text'];symbols={};s=sh[names['.symtab']];strings=section(s[6]);table=section(names['.symtab'])
 for pos in range(0,len(table),s[9]):
  nam,val,sz,info,other,index=struct.unpack_from('<IIIBBH',table,pos)
  if index==texti and info>>4==1:symbols[name(strings,nam)]=val
 return section(texti),symbols

def branch(a,b,cond=14,link=False):
 d=b-a-8;assert not d%4 and -(1<<25)<=d<1<<25
 return (cond<<28)|0x0a000000|(0x01000000 if link else 0)|((d//4)&0xffffff)

def build(src,dst):
 rom=bytearray(src.read_bytes());assert len(rom)==32*1024*1024 and hashlib.sha256(rom).hexdigest()==EXPECTED,'Expected exact R35 baseline'
 with tempfile.TemporaryDirectory() as t:
  obj=Path(t)/'patch.o';subprocess.run([sys.executable,str(HERE/'assemble.py'),str(HERE/'auto_potion.s'),str(obj)],check=True);code,sy=elf_text(obj)
 assert ORIGIN+len(code)<=END
 get=lambda a:struct.unpack_from('<I',rom,a)[0]
 records=[]
 def patch(a,old,new):
  assert get(a)==old,(hex(a),hex(get(a)),hex(old))
  struct.pack_into('<I',rom,a,new);records.append({'offset':hex(a),'before':hex(old),'after':hex(new)})
 def hook(a,old,name,cond=14,link=False):patch(a,old,branch(a,ORIGIN+sy[name],cond,link))
 # Extend old boot zeroed span by exactly 8 bytes, leaving 184 bytes at top of EWRAM.
 patch(0x124,0x0203ff40,0x0203ff48)
 hook(0x20a44,0xeb682a8e,'frame_hook',link=True)
 hook(0x2be18,0xe92d4010,'options_input_hook')
 patch(0x2bee8,0xe3510004,0xe3510006)
 patch(0x66804,0x08284330,BASE+ORIGIN+sy['option_names'])
 patch(0x666d8,0xe3580005,0xe3580007)
 patch(0x666f0,0xe289602e,0xe289601e)
 patch(0x66708,0xe289702d,0xe289701d)
 patch(0x667d8,0xe289102f,0xe289101f)
 hook(0x667ac,0x1affffc8,'draw_extra_hook',cond=1)
 hook(0x63ae8,0xe28dd0a0,'revision_hook')
 hook(0x3c65c,0xe5c90fed,'save_hook')
 hook(0x2cbdc,0xe5c10000,'load_hook')
 rom[ORIGIN:ORIGIN+len(code)]=code
 # Only documented hook words and previously reclaimed reciprocal tail may change.
 original=src.read_bytes();changed=sum(a!=b for a,b in zip(original,rom));allowed=set(range(ORIGIN,ORIGIN+len(code)))
 for p in records:allowed.update(range(int(p['offset'],16),int(p['offset'],16)+4))
 assert all(a==b or i in allowed for i,(a,b) in enumerate(zip(original,rom)))
 assert original[:0xc0]==rom[:0xc0]
 assert b'FLASH1M_V103' in rom
 assert not dst.exists(),'Refusing to overwrite output'
 dst.write_bytes(rom)
 result={'input_sha256':EXPECTED,'output_sha256':hashlib.sha256(rom).hexdigest(),'bytes':len(rom),'hook_records':records,'code_offset':hex(ORIGIN),'code_size':len(code),'remaining_reclaimed_bytes':END-ORIGIN-len(code),'changed_bytes':changed,'symbols':{k:hex(ORIGIN+v) for k,v in sy.items()}}
 print(json.dumps(result,indent=2))
 return result
if __name__=='__main__':build(Path(sys.argv[1]),Path(sys.argv[2]))
