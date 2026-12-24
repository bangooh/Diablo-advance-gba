"""Regenerate the ordinary unique palette rows from the player's MPQ."""
from pathlib import Path
import sys,re,json,collections
root=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(root),str(root/'tools'),str(root/'tools/vendor/mpyq')]
from native_tables import retail,table
from build_monsters import decode,normalize_translation,mpyq,read_mpq

def build(mpq):
    if (root/'roster.json').exists():
        from native_tables import recipe_tables
        rows,u=recipe_tables(root)
        selected=[(i,v,v[0]) for i,v in u.items() if i>=10]
    else:
        source=retail((root/'reference/monstdat.cpp').read_text())
        u=table(source,'UniqMonstStruct UniqMonst[] = {')
        rows=table(source,'MonsterData monsterdata[] = {')
        ids={n:int(v,0) for n,v in re.findall(r'(MT_\w+)\s*=\s*(0x[0-9A-Fa-f]+|\d+)',(root/'reference/gameplay/native/enums.h').read_text().split('typedef enum _monster_id {')[1].split('} _monster_id;')[0])}
        selected=[(i,v,ids[v[0]]) for i,v in enumerate(u) if i>=10 and v[0] in ids]
    catalog=json.loads((root/'campaign/monster-catalog.json').read_text())['records']
    normal={a['native_id']:a for a in catalog if a['normal']}
    arc=mpyq.MPQArchive(mpq,listfile=False)
    pal=(root/'L1.PAL').read_bytes()
    colors=list(map(int,re.search(r'palette\[.*?\]\s*=\s*\{([^}]+)',(root/'assets.h').read_text())[1].split(',')))
    rgb=[tuple(((c>>s)&31)*255//31 for s in (0,5,10)) for c in colors[:168]]
    lut=bytes(min(range(168),key=lambda j:sum((rgb[j][k]-pal[i*3+k])**2 for k in range(3))) for i in range(256))
    def translation(name):
        return normalize_translation(read_mpq(arc,'Monsters\\Monsters\\'+json.loads(name)+'.TRN'))
    def base_palette(k):
        r=catalog[k-6]
        if 'unique_id' in r:return translation(u[r['unique_id']][2])
        trn=rows[r['native_id']][7]
        return normalize_translation(read_mpq(arc,json.loads(trn))) if trn!='NULL' else bytes([*range(255),0])
    body={}
    for fam in json.loads((root/'campaign/palette-sharing.json').read_text())['families']:
        for k in fam['types']:body[k]=fam
    maps={};result=[];old_error=new_error=changed=total=0
    for uid,v,native_id in selected:
        if native_id not in normal or not 1<=int(v[3])<=16:continue
        a=normal[native_id];base=a['kind'];fam=body[base];key=tuple(fam['types'])
        if key not in maps:
            r=rows[a['native_id']];counts=collections.Counter()
            for letter,n in zip('nwahds',map(int,re.findall(r'\d+',r[8]))):
                if not n:continue
                for group in decode(read_mpq(arc,json.loads(r[2]).replace('%c',letter)),int(r[0])):
                    for _,image in group[:n]:
                        counts.update(c for line in image for c in line if c>=0)
            variants=[base_palette(k) for k in key]
            buckets={}
            for c in sorted(counts):
                sig=tuple(lut[t[c]] for t in variants)
                buckets.setdefault(sig,[]).append(c)
            assert len(buckets)==fam['exact_colors'],(base,len(buckets),fam)
            maps[key]=list(buckets.values()),counts
        groups,counts=maps[key]
        tr=translation(v[2])
        # Shared indices cannot be split without rebuilding the entire bank.
        # Minimize weighted RGB squared error in the available GBA palette.
        table8=[]
        for g in groups:
            weights=collections.Counter()
            for c in g:weights[lut[tr[c]]]+=counts[c]
            prev=lut[tr[max(g,key=counts.get)]]
            def error(idx):
                return sum(w*sum((a-b)**2 for a,b in zip(rgb[k],rgb[idx])) for k,w in weights.items())
            new=prev if len(weights)==1 else min(range(168),key=lambda k:(error(k),k!=prev))
            assert error(new)<=error(prev)
            old_error+=error(prev);new_error+=error(new)
            changed+=new!=prev;total+=1
            table8.append(new)
        result.append(dict(id=uid,name=json.loads(v[1]),base=base,level=int(v[3]),palette=table8))
    print("changed/total, before/after SSE:",changed,total,old_error,new_error)
    assert len(result)==72
    (root/'campaign/unique_colors.json').write_text(json.dumps(result,indent=1)+'\n')
    print('MPQ translations:',len(result),'families:',len(maps))
if __name__=='__main__':build(sys.argv[1])
