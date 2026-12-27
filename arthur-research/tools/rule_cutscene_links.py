import sys,struct,collections,re
import common
u=lambda b,p:struct.unpack_from('<I',b,p)[0]
key=lambda v:(v&63,v>>6&2047,v>>17)
res=collections.defaultdict(collections.Counter);bad=[]
for n in common.kwn.levels(common.GAME):
    L=common.level(n);O=[o for o in L.objects() if o.kind=='object']
    uq=lambda v:L.unique.get(key(v))
    # trigger domain sector per trigger, then scenes started by them
    dom={}
    for o in O:
        if (o.cat,o.cls)==(12,163):
            b=o.bytes;a=u(b,4);c=u(b,12);m=u(b,16);p=20+4*c;assert p+4*m==len(b)
            for i in range(m):dom[u(b,p+4*i)]=a-1
    trg=collections.defaultdict(set)
    for o in O:
        if (o.cat,o.cls)!=(12,138) and not (o.id in dom):continue
        if o.id not in dom:continue
        b=o.bytes;p=4;c=u(b,p);p+=4
        for i in range(c):
            t=u(b,p);p+=16*(t==0xfffffffd);ty=u(b,p+6);p+=10+(1 if ty==0 else 4);p+=16*(ty==3 and u(b,p-4)==0xfffffffd)
            if key(t)[:2]==(12,37):trg[t].add(dom[o.id])
    scene={}
    for s in O:
        if (s.cat,s.cls)!=(12,37):continue
        b=s.bytes;p=4;c=u(b,p);p+=4;A=set()
        for i in range(c):
            d=uq(u(b,p+4*i));a=uq(u(d.bytes,4)) if d else None
            if a:A.add(a.sector)
        m=re.match(r'[sS](\d+)',s.name or '');nm=int(m.group(1))-1 if m else None
        scene[s.id]=dict(anim=A,trig=trg.get(s.id,set()),name=nm,o=s)
        res['scene']['anim sectors %d'%len(A)]+=1;res['scene']['trigger sectors %d'%len(trg.get(s.id,()))]+=1
        if len(A)==1 and nm is not None:res['scene']['anim=name' if A=={nm} else 'anim!=name']+=1
        if len(trg.get(s.id,()))==1 and nm is not None:res['scene']['trig=name' if trg[s.id]=={nm} else 'trig!=name']+=1
        # sound dictionary: position after node list, door, 1+4+7*4, event(s), groups
        p+=4*c;m2=u(b,p);p+=4+4*m2+4+1+4+28
        e=u(b,p);p+=4+4*e;g=u(b,p);p+=4+4*g;v=u(b,p);assert v==0xffffffff or key(v)[0]==9,(n,s.name,hex(v))
        test=[('sound list',v,s.id)]
        for t,v,sid in test:
            scene[sid]['snd']=v
    def chk(tag,v,sid):
        r=res[tag]
        if v==0xffffffff:r['null']+=1;return
        k=key(v)
        if k in L.unique:r['unique']+=1;return
        if (-1,)+k in L.shared:r['level file']+=1;return
        S={x for x in range(L.num_sectors) if (x,)+k in L.shared};sc=scene.get(sid);r['needs sector']+=1
        if not sc:r['no scene']+=1;return
        for cn,c in(('anim',sc['anim']),('trig',sc['trig']),('name',set() if sc['name'] is None else {sc['name']})):
            r[cn+(' none' if not c else ' ok' if len(c)==1 and c<=S else ' several' if len(c)>1 else ' WRONG')]+=1
        if len(S)==1:r['certain answer known']+=1
        if not any(len(c)==1 and c<=S for c in(sc['anim'],sc['trig'])):bad.append((tag,n,sc['o'].name,sorted(S),sc['anim'],sc['trig'],sc['name']))
    for sid,s in scene.items():chk('sound list',s['snd'],sid)
    for o in O:
        if o.cat!=8:continue
        b=o.bytes;sid=u(b,30) if len(b)>34 else None
        if o.cls==23:chk('camera > node',u(b,43),sid)
        if o.cls==9:
            for t,q in(('attach 1',34),('attach root',38),('attach 2',42)):chk(t,u(b,q),sid)
        if o.cls==12:
            m=u(b,34)
            for i in range(m):chk('particles',u(b,38+4*i),sid)
for t in res:print(t,dict(res[t]))
for b in bad[:25]:print(b)
print(len(bad))
