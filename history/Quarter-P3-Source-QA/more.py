from qa import *
def other():
 for n,f,x,y in [('chest',1,47,16),('barrel',1,37,17),('sarc',1,34,17),('shrine',4,53,65),('shrine2',3,49,7),('pickup',5,25,43)]:
  yield n,f'-../../p1/map/s{f} clear w20375c4=0'+pos(x,y)+' 16:1 100'
 yield 'sorc',start.replace('16:0','16:40')+' down 20 16:1 160 ready clear'+pos(27,19)+' 20:1 100 15:2 70'
 yield 'sorc2','-../../p1/char20/enemy 20:1 90 20:1 100'
 yield 'quick',start+' 15:8 30 15:200 80'
 yield 'cancel',start+' w3007114=0 90 '+enter+' 70 12:2 50 14:1 100'
if __name__=='__main__':many(other())
if __name__=='__main__':
 many([('altar','-../../p1/map/s2 clear w20375c4=0'+pos(7,21)+' 16:1 80'),('spell0','-../../p1/char20/enemy 16:8 40 16:100 40 16:80 40 16:1 45 16:2 40 16:2 50 15:2 120')])
