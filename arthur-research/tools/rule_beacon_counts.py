import sys,struct,collections,re,os
import common
from kwn import Cur
R=collections.Counter();objs=collections.Counter()
for n in common.kwn.levels(common.GAME):
    L=common.level(n);K=collections.defaultdict(list)
    for o in L.objects():
        if o.kind=='object':objs[(o.cat,o.cls)]+=1
        if (o.cat,o.cls)==(12,73) and o.kind=='object':
            c=Cur(o.bytes);nx=c.u32();c.raw(20);nb=c.u16();us=c.u16();B=[]
            for i in range(nb):
                if not c.u8():continue
                m=c.u32();c.u8();bits=c.u8();h=c.u8();s,k,hh=c.u16(),c.u16(),c.u16();bi=c.u16();B.append((bi,m,bits,k,h))
                if m:c.raw(8+8*m)
            K[o.sector].append((o,nx,nb,us,B))
    s=[o for o in L.objects() if (o.cat,o.cls)==(1,11) and o.kind=='object'][0];c=Cur(s.bytes);c.u8()
    H={}
    for i in range(c.u32()):
        a=c.raw(6);c.u32();H[a[3]]=a
    ns=c.u32();R['one entry per sector + level' if ns==L.num_sectors+1 else 'sector count differs']+=1
    for idx in reversed(range(ns)):
        used,nb,arr,bits=c.u32(),c.u32(),c.u32(),c.u32();c.raw((bits+7)//8);ids=[c.u32() for _ in range(c.u32())]
        k=K[idx-1];T=[x for q in k for x in q[4]]
        R['used groups = sum' if used==len(T) else 'used differs']+=1
        R['slots = sum' if nb==sum(q[2] for q in k) else 'slots differ']+=1
        R['beacons = sum' if arr==sum(x[1] for x in T) else 'array size differs']+=1
        R['bits = beacons x bits each' if bits==sum(x[1]*x[2] for x in T) else 'bits differ']+=1
        R['kluster number = position in list' if len(ids)==len(k) else 'list length %s'%('1, first only' if len(ids)==1 else 'differs')]+=1
        run=sorted(x[:3] for x in T if x[1]);p=0;ok=True
        for b,m,w in run:
            if w==0:continue
            ok&=b==p;p+=m*w
        R['bit positions follow each other' if ok else 'bit positions not plain']+=1
print(dict(R))
reg=common.registered();raw=[];
for k,m in objs.items():
    r=reg.get(k)
    if r and r['mode']=='full':continue
    f='arthur-research/layouts/%d_%d.txt'%k;t=open(f,encoding='utf8').read() if os.path.exists(f) else ''
    hasref=bool(re.search(r'^\s*(ref|event) ',t,re.M)) or 'base/' in t
    raw.append((k,m,r and r['mode'],hasref,bool(t)))
print('not fully known to editor',len(raw),'objects',sum(x[1] for x in raw),'with links',sum(x[3] for x in raw),'objects',sum(x[1] for x in raw if x[3]),'modes',collections.Counter(x[2] for x in raw),'no layout',[x[0] for x in raw if not x[4]])
print('with links, biggest',sorted([(x[1],x[0]) for x in raw if x[3]],reverse=True)[:14])
