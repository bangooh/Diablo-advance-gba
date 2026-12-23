exec(open('visual/cap.py').read().split("save('town')")[0])
print("start",rd(0x25fac),rd(0x3777c))
save('start');b=snap()
for cl in range(3):
 for tier in range(3):
  LoadState(b);wr(0x28a2c,cl);BusWrite8(0x2025f7c,tier)
  press(26);save(f'hero{cl}{tier}-idle')
  for j in range(12):
   press(7,64);save(f'hero{cl}{tier}-{j}')
  print(cl,tier,rd(0x28a10),rd(0x28a34),rd(0x25f98),rd(0x25f94),rd(0x3777c),hex(rd(0x3980c)))
  for j in range(8):
   wr(0x28a4c,(32*j+224)&255);press(14);save(f'dir{cl}{tier}-{j}')
  print('rotation',rd(0x3777c))
