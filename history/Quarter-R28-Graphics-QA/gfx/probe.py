from views import *
b=bytearray(Path('r27.gba').read_bytes());struct.pack_into('<I',b,0x5e9f4,0xe12fff1e);Path('mute.gba').write_bytes(b)
def probe(i):capture('mute'+str(i),i,'clear 30 clear down','mute.gba')
pool(probe,[1,5,9,13])
