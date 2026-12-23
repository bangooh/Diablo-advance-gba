exec(open('visual/cap.py').read().split("save('town')")[0])
place(54*256+128-295,24*256+128)
for i in range(8):
 wr(0x28a4c,32*i);press(26);save('smith'+str(i))
place(17*256+128,58*256+128);wr(0x28a4c,0);press(30);press(12,1);press(180)
print('town?',rd(0x25fac))
exec('a=BusRead32'+open('visual/check.py').read().split('a=BusRead32')[1].split('for k in range(8):')[0])
for i,dx in enumerate([-330,330]):
 p=0x28a54+i*40
 for u in (p,p+16):wr(u,x+dx);wr(u+4,y+15)
 wr(p+24,320*65537);wr(p+28,6);wr(p+32,128);wr(p+36,127<<24 if i else 0)
press(10);save('impact')
