from scan import *
import csv
idx={int(row['offset'],16)for row in csv.DictReader(open('edits.csv'))}
with open('check.bin','wb')as fp:
 seen=set()
 for t,i,a,l,r,p in frames(d):
  if a in seen:continue
  seen.add(a)
  if a in idx:fp.write(struct.pack('<IIII',0x8000000+a,l&32767,int.from_bytes(d[a+1:a+3],'little'),p.size)+p.tobytes())
