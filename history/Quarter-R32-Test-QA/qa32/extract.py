from pathlib import Path
import csv,struct
q=Path('qa32')
names=sorted([p for p in q.glob('mark*') if p.name[4:].isdigit()],key=lambda p:int(p.name[4:]))
with (q/'milestones.csv').open('w')as f,(q/'inputs.txt').open('w')as t:
 w=csv.writer(f);w.writerow('id dungeon town hp xp q7 s7 q15 s15 q5 s5 lever1 lever2 lever3 lever4 LazarusSlotHP DiabloSlotHP'.split())
 for p in names:
  b=p.read_bytes()[0x21000:]
  i=p.name[4:]
  t.write(i+' '+(q/('cmd'+i)).read_text().strip()+'\n')
  rd=lambda n:struct.unpack_from('<I',b,n)[0]
  w.writerow([i,rd(0x29a98)+1,rd(0x25fac),rd(0x28a48),rd(0x37700),*[b[x] for x in (0x2660b,0x2661b,0x26613,0x26623,0x26609,0x26619)],*b[0x375d1:0x375f1:8],*[rd(0x28a6c+40*j)&65535 if b[0x28a70+j*40]==k else '' for j,k in [(36,100),(48,96)]]])
