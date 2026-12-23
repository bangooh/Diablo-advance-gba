exec(open('visual/cap.py').read().split("save('town')")[0])
b=snap()
for cl in range(3):
 LoadState(b);wr(0x28a2c,cl);press(12,8);press(22);press(12,256);press(22);save('book'+str(cl))
