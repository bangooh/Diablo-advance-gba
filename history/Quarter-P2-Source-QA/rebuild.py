"""Reproduce the complete incremental chain from Wounded R7 in a temporary folder."""
import subprocess,tempfile,sys,hashlib,shutil
from pathlib import Path
def run():
    here=Path(__file__).resolve().parent
    r7,mpq=[str(Path(p).resolve()) for p in sys.argv[1:]]
    with tempfile.TemporaryDirectory() as t:
        work=Path(t)
        shutil.copytree(here/'prior',work,dirs_exist_ok=True)
        for f in ['audio.c','paths.py','coef.h','speech.h','build.py']:shutil.copy(here/f,work/f)
        prev=None
        for folder,script,args in [('v081','build.py',[r7]),('p0','build.py',[]),('.','suite/build.py',[]),('.','perf/build.py',[]),('.','build.py',['Diablo-Quarter-v0.8.1-P1-R2.gba',mpq])]:
            dest=work/folder
            if prev and prev.parent!=dest:prev=prev.rename(dest/prev.name)
            subprocess.run([sys.executable,script,*args],cwd=dest,check=True)
            if prev:prev.unlink()
            prev,=dest.glob('*.gba')
            print(prev.name,hashlib.sha256(prev.read_bytes()).hexdigest())
        if hashlib.sha256(prev.read_bytes()).hexdigest()!='37b22b6dba2b66794a981e390a525bdfeaef2b04f695d82ef70a1665984a4408':raise ValueError('Unexpected P2 hash')
        shutil.copyfile(prev,here/prev.name)
if __name__=='__main__':run()
