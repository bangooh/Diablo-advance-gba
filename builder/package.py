"""Package only explicitly listed source files. Do not scan for user assets."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import sys
ROOT=Path(__file__).resolve().parent
FILES = ('.gitignore README.md editions.py check_assets.py build.py test_build.py art.py sound.py build77.py priority.s magic.s build78.py slots.json package.py '
         'codec/LICENSE codec/mpyq.py codec/mpq_read.py codec/dclimplode.py codec/blast_bridge.c '
         'codec/vendor/blast/blast.c codec/vendor/blast/blast.h '
         'engine/assemble.py engine/direct.s engine/direct.ld').split()

def package(output):
    if output.suffix.lower()!='.zip' or ROOT in output.resolve().parents:
        raise ValueError('Write the source archive outside the checkout')
    files={}
    for name in FILES:
        path=ROOT/name
        if path.resolve()!=path or not path.is_file() or path.stat().st_size>100000:
            raise ValueError(name)
        data=path.read_bytes()
        if b'\0' in data:
            raise ValueError(name)
        data.decode('utf-8')
        files[name]=data
    with ZipFile(output,'x',compression=ZIP_DEFLATED) as archive:
        for name,data in files.items():
            archive.writestr('Quarter-MPQ/'+name,data)

if __name__=='__main__':
    package(Path(sys.argv[1]))
