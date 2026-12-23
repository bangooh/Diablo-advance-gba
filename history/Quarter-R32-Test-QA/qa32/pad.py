import os,sys;sys.stdout=os.fdopen(os.dup(1),"w",1);os.dup2(os.open("/dev/null",os.O_WRONLY),1)
import ctypes as ct,sys,os,time,math,hashlib
from pathlib import Path
from PIL import Image
core=ct.CDLL('./qa32/game.so')
def rd(x):return core.rd(x+0x2000000)
def byte(x):return rd(x&~3)>>((x&3)*8)&255
def word(x):return rd(x&~3)>>((x&3)*8)&65535
def pos():return rd(0x25f98)/256,rd(0x25f94)/256
def info():return (frames,rd(0x25fb4),rd(0x25f70),rd(0x25fac),rd(0x29a98)+1,rd(0x28a48),rd(0x28a4c),*map(lambda f:round(f,2),pos()))
def begin(n,save):
 global frames,folder,log
 folder=Path('out')/n;folder.mkdir(exist_ok=True,parents=True)
 log=(folder/'keys').open('w',1)
 frames=0
 assert core.boot(os.getenv('ROM','r31.gba').encode(),save.encode())==0
def press(n,k=0):
 global frames
 core.tick(n,k);frames+=n;log.write('%d:%x '%(n,k))
def seq(s):
 for item in s.split():
  n,_,k=item.partition(':');press(int(n),int(k or '0',16))
def pic(n):
 p=folder/'shot';core.grab(str(p).encode());im=Image.frombytes('RGBA',(240,160),p.read_bytes()).convert('RGB');im.save(folder/(str(n)+'.png'));return im
start=Path('r32/start').read_text()+' 140'
save=Path('r32/regression/save').read_text()+' 150'
load=Path('r32/regression/load').read_text()+' 14:1 430'
