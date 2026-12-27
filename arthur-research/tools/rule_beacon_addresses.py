import sys,struct,collections
import common
from kwn import Cur
def one(n):
    L=common.level(n);T={};pos=collections.Counter();own=collections.Counter()
    for o in L.objects():
        if (o.cat,o.cls)!=(12,73) or o.kind!='object':continue
        c=Cur(o.bytes);c.u32();[c.f32() for _ in range(5)];nb=c.u16();used=c.u16();own['klusters']+=1
        for i in range(nb):
            if not c.u8():own['empty slot']+=1;continue
            m=c.u32();c.u8();c.u8();hid=c.u8();s,k,h=c.u16(),c.u16(),c.u16();c.u16()
            if m:c.u32();c.u32();c.raw(8*m)
            T[(s,k,h)]=(hid,m);pos['slot position == handler number' if i==h else 'slot differs']+=1;pos['sector ok' if s==o.sector+1 else 'sector differs']+=1
        assert c.p==len(o.bytes),(n,o.label(),c.p,o.size)
    out=collections.defaultdict(collections.Counter)
    def t(tag,a):
        if a[0]==0xffff:out[tag]['empty']+=1;return
        r=T.get(tuple(a[:3]));out[tag]['ok, type %d'%r[0] if r and a[3]<r[1] else 'BAD']+=1
    for o in L.objects():
        k=(o.cat,o.cls);b=o.bytes
        if o.kind=='global':
            if k==(12,35):
                t('start point',struct.unpack_from('<4H',b,0));m=struct.unpack_from('<I',b,12)[0]
                for i in range(3):t('start point heroes',struct.unpack_from('<4H',b,16+4*m+8*i))
            if k==(12,272):t('egg bag',struct.unpack_from('<4H',b,0))
            if k==(12,115):
                for i in range(struct.unpack_from('<I',b)[0]):t('mul-mul zone',struct.unpack_from('<4H',b,4+8*i))
            continue
        if k in((12,73),(12,18),(11,2)) or len(b)>4000 or o.cat in(10,9,13):continue
        # wide search for addresses in any other type, only telling ones (kluster and handler above 0)
        for p in range(0,len(b)-7):
            a=struct.unpack_from('<4H',b,p)
            if a[0]<=L.num_sectors and a[1]>0 and a[2]>0 and a[1]<2000 and a[2]<40 and tuple(a[:3]) in T and a[3]<T[a[:3]][1]:out['found in %d,%d'%k][p]+=1
    return pos,own,{k:dict(v) for k,v in out.items()}
if __name__=='__main__':
    from concurrent.futures import ProcessPoolExecutor as P
    Pn=collections.Counter();O=collections.Counter();A=collections.defaultdict(collections.Counter)
    with P(6) as ex:
        for a,b,c in ex.map(one,common.kwn.levels(common.GAME)):
            Pn+=a;O+=b
            for k,v in c.items():A[k].update(v)
    print(dict(Pn),dict(O))
    for k,v in A.items():
        if not k.startswith('found'):print(k,dict(v))
    F=[(sum(v.values()),k,v.most_common(3)) for k,v in A.items() if k.startswith('found')];F.sort(key=lambda x:-x[0]);print(*F[:22],sep='\n')
