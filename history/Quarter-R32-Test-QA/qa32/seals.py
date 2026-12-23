import sys
for n in sys.argv[1:]:
 b=open('qa32/'+n,'rb').read()[0x21000:]
 i=0x28a54+40*48
 print(n,list(b[0x375d1:0x375f1:8]),b[0x26609],b[0x26619],b[i+1],b[i+5],int.from_bytes(b[i+24:i+26],'little'))
