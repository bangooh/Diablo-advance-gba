"""Recreate Quarter attack PCM and block ADPCM from the retail archive."""
from pathlib import Path
import audioop, hashlib, json, struct, subprocess, sys
ROOT = Path(__file__).resolve().parent
sys.path.insert(0,str(ROOT/'codec'))
import mpyq
from mpq_read import read_mpq

def render(archive, mode, name):
    wav = read_mpq(archive,name)
    pcm = subprocess.check_output(['ffmpeg','-nostdin','-loglevel','error','-i','pipe:0',
            '-ac','1','-ar','6144','-f','s16le','pipe:1'],input=wav)
    peak = audioop.max(pcm,2)
    if not peak:
        raise ValueError(name)
    if mode == 'attack':
        data = bytes(round(v*92/peak)&255 for v in memoryview(pcm).cast('h'))
        return data + bytes(-len(data)%256)
    if mode != 'effect':
        raise ValueError(mode)
    pcm = audioop.mul(pcm,2,23552/peak)
    state = (0,0)
    data = bytearray()
    for i in range(0,len(pcm),512):
        data.extend(struct.pack('<hH',*state))
        block,state = audioop.lin2adpcm(pcm[i:i+512].ljust(512,b'\0'),2,state)
        data.extend(block)
    return bytes(data)

def slots():
    return json.loads((ROOT/'slots.json').read_text())

def generate(mpq):
    archive = mpyq.MPQArchive(str(mpq),listfile=False)
    try:
        for pos,mode,name,length,digest in slots():
            data = render(archive,mode,name)
            if len(data)!=length or hashlib.sha256(data).hexdigest()!=digest:
                raise ValueError('Sample mismatch '+name+' (reference FFmpeg 7.1.1)')
            yield pos,data
    finally:
        archive.file.close()
