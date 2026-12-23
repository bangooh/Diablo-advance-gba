import lab
from bench import *
lab.rom=next(Path('.').glob('*P1.gba')).resolve()
many(bench('fast'))
