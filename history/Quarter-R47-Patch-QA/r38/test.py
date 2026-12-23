exec(open('visual/cap.py').read().split("save('town')")[0])
b=snap()
def run(name,x,z,key,n=95):
 LoadState(b);place(x,z);wr(0x28a4c,0);wr(0x28a50,0);press(20);press(n,key);press(18);save(name)
 print(name,x,z,'=>',rd(0x25f98),rd(0x25f94),rd(0x25fac),rd(0x3777c))
for name,x,z,k in [('east',17152+215,4900,32),('west',15872-180,4900,16),('north',16384,3840-210,64),('south',16384,5632+210,128),('smith',14208,6912-210,64),('retreat',17152+41,4900,16),('closer',17152+46,4900,32),('slide',17152+41,4900,64),('cottage',4608-180,9520,16),('adria',16896-180,17900,16),('inn',9728-180,7550,16)]:
 run(name,x,z,k)
run('cathedral',4480,14600,64,100)
s=snap();press(12,1);press(180);print("walked then entered",rd(0x25fac)==0);LoadState(s)
place(4480,14976);press(18);press(12,1);press(180);print('entered dungeon',rd(0x25fac)==0)
