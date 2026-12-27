import sys,collections
import common
from array import array
def one(n):
    L=common.level(n);tot=collections.Counter();cov=collections.Counter();first=collections.Counter();cnt=collections.Counter()
    objs=[o for o in L.objects()];ids=collections.defaultdict(list)
    for o in objs:
        if o.kind=='object':ids[o.id].append(o);tot[(o.cat,o.cls)]+=1
    seen=collections.defaultdict(collections.Counter)
    for s in objs:
        k=(s.cat,s.cls)
        if s.cat in(10,) or s.size<4 or s.size>400000:continue
        b=s.bytes;hits=[]
        for off in range(4):
            m=(len(b)-off)//4*4;hits+=[x for x in array('I',b[off:off+m]) if x in ids]
        for x in hits:
            if x>63:
                T=ids[x]
                T=[t for t in T if t.sector==s.sector] or T
                for t in T[:1]:
                    if t is not s:seen[(t.id,t.sector)][k+(('G',) if s.kind=='global' else ())]+=1
    for (i,sec),c in seen.items():
        t=(i&63,i>>6&2047)
        for k,m in c.items():cov[(t,k)]+=1;cnt[(t,k,min(m,2))]+=1
    un=collections.Counter((o.cat,o.cls) for o in objs if o.kind=='object' and (o.id,o.sector) not in seen)
    return tot,cov,cnt,un
if __name__=='__main__':
    from concurrent.futures import ProcessPoolExecutor as P
    R=[collections.Counter() for _ in range(4)]
    with P(6) as ex:
        for r in ex.map(one,common.kwn.levels(common.GAME)):
            for a,b in zip(R,r):a.update(b)
    tot,cov,cnt,un=R
    out=open(sys.argv[1],'w',encoding='utf8')
    for t,m in sorted(tot.items()):
        p=[(c/m,k,cnt[(t,k,1)]/c) for (tt,k),c in cov.items() if tt==t and c>=.6*m];p.sort(reverse=True)
        print(t,common.cname(*t).split(') ',1)[-1],m,'unreferenced',un[t],[(k,round(a,3),'once' if q>.97 else '') for a,k,q in p[:7]],file=out)
