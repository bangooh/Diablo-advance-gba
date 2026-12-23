from pathlib import Path
import sys,struct,ctypes as ct
sys.path.insert(0,'pk')
import mpyq
a=mpyq.MPQArchive(str(next(Path('data').rglob('DIABDAT.MPQ'))),listfile=False)
lib=ct.CDLL('./blast.so')
def fetch(name):
 h=a.get_hash_table_entry(name)
 if not h:return
 t=a.block_table[h.block_table_index]
 a.file.seek(t.offset+a.header['offset']);s=a.file.read(t.archived_size)
 key=a._hash(name.split(chr(92))[-1],"TABLE")
 def dec(v,k):return a._decrypt(v,k)+v[len(v)//4*4:] if t.flags&65536 else v
 if not t.flags&256:return b"".join(dec(s[i:i+4096],key+i//4096)for i in range(0,len(s),4096))
 table=dec(s[:4*((t.size+4095)//4096+1)],key-1)
 stride=512<<a.header['sector_size_shift']
 out=bytearray()
 for j in range(0,t.size,stride):
  l,r=struct.unpack_from('<II',table,j//stride*4);v=dec(s[l:r],key+j//stride);size=min(t.size-j,stride)
  if len(v)<size:
   dest=ct.create_string_buffer(65536)
   n=lib.expand(v,len(v),dest);assert n==size,(name,n,size)
   v=dest.raw[:n]
  out.extend(v)
 return bytes(out)
if __name__=='__main__':
 for n in sys.argv[1:]:
  v=fetch(n)
  if v:print(n,len(v),v[:12]);Path(n.split(chr(92))[-1].lower()).write_bytes(v)
