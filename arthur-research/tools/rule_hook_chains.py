import sys,struct,collections
import common
R=collections.Counter();X=collections.Counter()
for n in common.kwn.levels(common.GAME):
    L=common.level(n);H={o.id:o for o in L.objects() if o.cat==2 and o.kind=='object'};G={o.id:o for o in L.objects() if o.cat==4 and o.kind=='object'};B={o.id:o for o in L.objects() if (o.cat,o.cls)==(12,3) and o.kind=='object'}
    w=lambda b,i:struct.unpack_from('<I',b,4*i)[0]
    heads=collections.Counter(w(g.bytes,8) for g in G.values());nexts=collections.Counter(w(h.bytes,3) for h in H.values())
    # bundle content
    bl=collections.Counter()
    for b in B.values():
        for i in range(b.size//4):
            for off in range(0,1):
                v=w(b.bytes,i)
                if v in H:bl[v]+=1
    for i,h in H.items():
        R['hooks']+=1;R['head of a group' if heads[i] else 'next of another hook' if nexts[i] else 'in no group chain']+=1
        if heads[i]+nexts[i]>1:R['in two chains']+=1
        life=w(h.bytes,4);R['has life' if life!=0xffffffff else 'no life']+=1
        R['bundle direct' if bl[i] else 'not directly in bundle']+=1
        if not heads[i] and not nexts[i]:X[(h.cat,h.cls)]+=1
    for i,g in G.items():
        c=w(g.bytes,8);m=0;first=None;same=True
        while c in H and m<9999:
            m+=1;k=(H[c].cat,H[c].cls);first=first or k;same&=k==first;c=w(H[c].bytes,3)
        R['groups']+=1;R['group with one hook type' if same else 'group with mixed types']+=1
print(dict(R));print(X.most_common(12))
b=next(iter(B.values()));print(b.size,b.bytes.hex(' ',4)[:200])
