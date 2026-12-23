exec(open('visual/cap.py').read().split("save('town')")[0])
import hashlib
#assert hashlib.sha256(Path(rom).read_bytes()).hexdigest()=='0e5b17464cb769efa785c2d59a34984235f43ce6bf2bf7ddc74d002ef14680d1'
def iq(i):return BusRead32(0x3007100+i)
def pos():return rd(0x25f98),rd(0x25f94)
def travel(n):
 if n>1:
  for i in range(80):wr(0x28a6c+40*i,0)
  wr(0x375c0,0);wr(0x3a0c0,0)
  if n==5:BusWrite8(0x202661b,3)
  if n==14:BusWrite8(0x202661f,1)
  if n==16:BusWrite8(0x2026604+15,3)
 place(iq(52)*256+128,iq(56)*256+128);press(18);press(12,1);press(520)
 print(n,rd(0x29a98),rd(0x25fac),pos(),iq(52),iq(56),rd(0x25fb4),rd(0x28a48),rd(0x29a9c),rd(0x25f70))
 assert rd(0x29a98)==n-1 and rd(0x25fac)==0 and rd(0x25f70)==0
def routes(seed):
 if seed:wr(0x29a9c,seed);wr(0x29aa0,seed)
 for n in range(17):
  if n:travel(n)
  Path('r47/control/s%d-%d.bin'%(seed,n)).write_bytes(snap().raw)
if __name__=='__main__':routes(int(sys.argv[2]))
