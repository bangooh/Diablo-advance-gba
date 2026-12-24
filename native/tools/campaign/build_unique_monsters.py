"""Add named types and linked followers without enlarging Enemy or copying poses."""
import json,re
from .native_tables import retail,table

def build(root):
    p=root/'build/combat_monsters.h'
    h=p.read_text()
    data=json.loads((root/'campaign/unique_colors.json').read_text())
    if (root/'roster.json').exists():
        from .native_tables import recipe_tables
        _,native=recipe_tables(root)
    else:
        native=table(retail((root/'reference/monstdat.cpp').read_text()),'UniqMonstStruct UniqMonst[] = {')
    rows=[native[r['id']] for r in data]
    bases=[r['base'] for r in data]
    types=h.split('monsterTypes[]={')[1].split('};')[0].strip().splitlines()
    colors=re.findall(r'\{([^{}]+)\}',h.split('campaignMonsterLut[][256]={')[1].split('};')[0])
    assert len(types)==len(colors)==105 and len(data)==72 and len(set(r['id'] for r in data))==72
    ai=dict(re.findall(r'CAMPAIGN_(AI_\w+)=(\d+)',h))
    ai['AI_ACIDUNIQ']=max(map(int,ai.values()))+1
    h+='\n#define CAMPAIGN_AI_ACIDUNIQ %d\n'%ai['AI_ACIDUNIQ']
    def csv(arr):return ','.join(map(str,arr))
    def add(marker,extra):
        nonlocal h
        prefix,tail=h.split(marker+'={',1)
        body,suffix=tail.split('};',1)
        h=prefix+marker+'={'+body.rstrip().rstrip(',')+',\n'+',\n'.join(extra)+'};'+suffix
    leaders=[];followers=[];luts=[]
    for r,v,b in zip(data,rows,bases):
        assert r['name']==v[1].strip('"') and r['level']==int(v[3]) and 0<len(r['palette'])<=256
        stats,poses=types[b].strip().rstrip(',')[1:].split(',{{')
        a=list(map(int,stats.split(',')))
        flags=int(v[10])
        def kind(a):
            assert max(a[4:9])<=255 and a[9]<=65535
            return '{'+csv(a)+',{{'+poses
        f=a.copy()
        if flags&2:f[2]*=2;f[3]*=2
        followers.append(kind(f))
        # The three non-Hidden sneak bodies have 15, 16 and 10 special
        # poses. Use their own animation lengths, including on reverse.
        if v[5] in ('AI_SNEAK','AI_ACIDUNIQ'):
            special=int(re.findall(r'\{(\d+),(\d+),(\d+)\}',types[b])[5][1])
            assert special>0
        a[0]=int(ai[v[5]])
        a[1]=2*r['level'];a[2]=a[3]=int(v[4]);a[6:8]=map(int,v[7:9]);a[9]*=2
        if flags&4:a[4]=int(v[11])
        if flags&8:a[8]=int(v[11])
        leaders.append(kind(a))
        luts.append('{'+csv(r['palette'])+'}')
    add('monsterTypes[]',leaders+followers)
    add('campaignMonsterLut[][256]',luts+['{'+colors[b]+'}' for b in bases])
    h+='''
#define CAMPAIGN_UNIQUES 1
enum { UNIQUE_FIRST=105, MEMBER_FIRST=177, UNIQUE_COUNT=72 };
#define CAMPAIGN_BASE(k) campaignBases[(unsigned)(k)]
'''
    for name,values in [('campaignBases',list(range(105))+bases*2),('uniqueFloors',[v[3] for v in rows]),('uniqueFlags',[v[10] for v in rows])]:
        h+='static const u8 '+name+'[]={'+csv(values)+'};\n'
    h+='static const char*const uniqueNames[]={'+csv(json.dumps(r['name'].upper()) for r in data)+'};\n'
    def extend(m):
        a=m[3].strip().rstrip(',').split(',')
        assert len(a)==105
        members=[a[b] for b in bases];named=members.copy()
        for j,v in enumerate(rows):
            if m[2].endswith('Intelligence'):named[j]=v[6]
            if m[2].endswith('Resist'):
                named[j]=sum(bit<<i for bit,prefix in [(1,'IMMUNE_'),(8,'RESIST_')] for i,n in enumerate(['MAGIC','FIRE','LIGHTNING']) if prefix+n in v[9])
            if v[5]=='AI_RHINO' and m[2].endswith(('ChargeMin','ChargeMax')):named[j]=v[7 if m[2].endswith('Min') else 8]
        return m[1]+csv(a+named+members)
    for file in ['monster_roster.h','monster_classes.h']:
        h+=re.sub(r'(static const u(?:8|16) (campaignMonster\w+)\[\]=\{)([^}]+)',extend,(root/'campaign'/file).read_text())+'\n'
    p.write_text(h)
