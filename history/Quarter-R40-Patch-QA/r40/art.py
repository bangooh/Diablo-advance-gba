# Original 24px indexed tiles, in the game's UI palette
tiles=bytearray()
for c in range(3):
 t=[38]*576
 def p(x,y,k):
  if 0<=x<24 and 0<=y<24:t[y*24+x]=k
 for y in range(1,23):
  for x in range(1,23):
   d=(2*x-23)**2+(2*y-23)**2
   p(x,y,([69,70,71,82],[40,37,44,47],[77,75,75,74])[c][max(0,3-d//104)])
 for i in range(2,22):
  for x,y,h in [(i,1,53),(1,i,49),(i,22,43),(22,i,41)]:p(x,y,h)
 for x in [2,21]:
  for y in [2,21]:p(x,y,61)
 if c==0:
  # Three curved trails tearing down through the red field.
  for j in range(3):
   for i in range(13+(j==1)*4):
    x=10+5*j-i//2-i*i//42;y=3+i+(j!=1)*2
    for dx,k in [(2,69),(1,83),(0,39 if i<10 else 86),(-1,68),(-2,78)]:
     if i<9 or abs(dx)<2:p(x+dx,y,k)
    if i<5:p(x,y,33)
 elif c==1:
  for x0,y0,dx,dy in [(11,3,-1,2),(20,12,-2,1),(19,4,-1,1)]:
   for i in reversed(range(14)):
    x=x0+dx*i//(2 if dy==2 else 1 if dx==-1 else 2)
    y=y0+dy*i//(2 if dy==2 or dx==-2 else 1)
    p(x+1,y+1,38);p(x,y,63 if i<10 else 54)
    if i in (10,11,12):p(x-1,y,58);p(x,y+1,52)
   for i in range(5):
    for j in range(5-i):
     x=x0-i;y=y0+j
     if dy==2:x+=j//2;y+=i//2
     if dx==-2:y-=i//2;x-=j//2
     p(x,y,33 if i==j else 64 if i>j else 54)
 else:
  for y in range(3,21):
   for x in range(3,21):
    d=(2*x-23)**2+(y-10)**2*4
    if 158<d<219:p(x,y,73 if y>10 else 72)
  shape=['   ##   ','  ####  ','  ####  ','   ##   ','  ####  ',' ###### ',' # ## # ','# #### #',' # ## # ','  ####  ',' ###### ','##    ##']
  for y,row in enumerate(shape):
   for x,v in enumerate(row):
    if v=='#':p(8+x,6+y,33 if y<5 else 72)
  for x in range(5,19):
   p(x,18-abs(x-11)//5,72);p(x,19-abs(x-11)//5,73)
  for x,y in [(11,2),(12,2),(11,3),(12,3),(3,10),(20,10)]:p(x,y,64)
 tiles.extend(t)
Path('r40/icons.bin').write_bytes(tiles)
