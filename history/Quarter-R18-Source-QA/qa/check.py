from scenes import *
for j in range(1,17):
 for s in (0,7,17):
  def data(v):return Path(f'/dev/shm/r{v}/cold/seed{s}/f{j}').read_bytes()[0x20455:0x24f56]
  assert data(317)==data(318)
print('48 terrain and MIN buffers matched')
for i in range(2):
 b=Path(f'review{i}/f').read_bytes()
 assert b[0x26611]==2+i
 print('quest',b[0x26611])
a=[np.fromfile(f'lava/shots/{k}.rgb',np.uint8).reshape(160,240,4) for k in [13,14,15]]
print('lava crop delta',[(i!=a[0]).any(-1)[30:60,25:85].sum().item() for i in a])
t=np.loadtxt('perf.log',int)[:,-1].reshape(4,12,2)
print(t.sum(1))
