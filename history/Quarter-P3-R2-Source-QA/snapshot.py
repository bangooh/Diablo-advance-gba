from pathlib import Path
def prepare():
 old=Path('base.gba').read_bytes()[0x1268+0x6f3c:0x1268+0x7004]
 new=next(Path('.').glob('*P3-R2.gba')).read_bytes()[0x1268+0x6f3c:0x1268+0x7004]
 Path('map').mkdir(exist_ok=True)
 for name in ['t']+['s%d'%j for j in range(1,17)]:
  data=Path('../p1/map/'+name).read_bytes()
  assert data.count(old)==1
  Path('map/'+name).write_bytes(data.replace(old,new))
if __name__=='__main__':prepare()
