import mpyq,os
from extract_assets import read_mpq
a=mpyq.MPQArchive(os.environ['D']+'/DIABDAT.MPQ',listfile=False)
for n in ['dintro','dtowne','dlvla','dlvlb','dlvlc','dlvld']:
 name='music\\'+n+'.wav'
 h=a.get_hash_table_entry(name)
 print(n, a.block_table[h.block_table_index] if h else None,flush=True)
 if h:open(n+'.wav','wb').write(read_mpq(a,name))
