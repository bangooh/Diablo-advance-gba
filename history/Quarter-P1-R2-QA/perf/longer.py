from runbench import *
def scenes(tag):
 for f in (8,9,10,12,16):
  for k in (0,1):
   yield f'{tag}_{f}_{k}',load(f)+' w2028a48=7000'+pos(*dense(f))+f' 1800:{k}'
def chunks(s):
 r=rows(s)[-1800:]
 return [sum(r[j][2]!=r[j-1][2] for j in range(1+i,600+i))for i in [0,600,1200]]
if __name__=='__main__':
 for tag in ['P1','R2']:
  lab.rom=next(Path('.').glob('*'+tag+'.gba')).resolve()
  many(scenes(tag))
 for s,_ in scenes('P1'):print(s,chunks(s),chunks(s.replace('P1','R2')))
