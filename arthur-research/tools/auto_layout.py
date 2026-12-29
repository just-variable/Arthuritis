"""auto.py LAYOUT|CAT CLS [--size N] [--max K]  : run prefix layout, then guess the tail fields; prints layout lines"""
import sys,struct,pickle,os,contextlib
sys.path.insert(0,'arthur-research/tools'); sys.setrecursionlimit(100000);sys.argv[1:]=[y for x in sys.argv[1:2] for y in ([x] if x.endswith('.txt') else x.split())]+sys.argv[2:]
import common,kwn,layout
from collections import Counter
a=sys.argv[1:]
opt=lambda k,d=None:a[a.index(k)+1] if k in a else d
def load(path):
    (cat,cls),prog=layout.parse(path)
    R=[]
    for n,L,o in common.instances(cat,cls):
        if opt('--hero') and o.bytes[0x1c]!=int(opt('--hero')): continue
        if opt('--size') and o.size!=int(opt('--size')): continue
        c=kwn.Cur(o.bytes);env={};out=[]
        try: layout.run(prog,c,L,o.sector if isinstance(o.sector,int) else -1,env,out)
        except layout.Bad as e: print('BAD',n,o.label(),e.args); continue
        R.append([o.bytes,c.p,L,env.get('(sector)',o.sector if isinstance(o.sector,int) else -1),o,n])
    return R
def u32(b,p): return struct.unpack_from('<I',b,p)[0]
NUL=0xffffffff
def tgt(r,p):
    b=r[0]
    if p+4>len(b): return None
    v=u32(b,p)
    if v==NUL: return 0
    if v<64: return None
    return common.target(r[2],v,r[3]) or common.target_any(r[2],v)
def rnd(f):
    return f==0 or float('%.4g'%f)==float('%.7g'%f)
def lists(R,p):
    # event / counted list / marker ref
    if any(r[0][r[1]+p:r[1]+p+4]==b'\xfd\xff\xff\xff' and r[2].by_uuid.get(r[0][r[1]+p+4:r[1]+p+20]) for r in R): 
        return 'ref',None
    small=True
    for d in (1,2,3):
        ts=[tgt(r,r[1]+p-d) if p-d>=0 else None for r in R]
        if all(t is not None for t in ts) and any(ts): small=False
    for t,sz in (('u32',4),('u16',2),('u8',1)):
        if sz<4 and not small: continue
        ok=True;tot=0;nn=0;cl=Counter()
        for r in R:
            q=r[1]+p
            if q+sz>len(r[0]): ok=False;break
            n=int.from_bytes(r[0][q:q+sz],'little')
            if n>200 or q+sz+4*n>len(r[0]): ok=False;break
            for i in range(n):
                x=tgt(r,q+sz+4*i)
                if x is None: ok=False;break
                if x==0: nn+=1; continue
                cl[(x.cat,x.cls)]+=1
            if not ok:break
            tot+=n
        tot-=nn
        if ok and tot and len({k[0] for k in cl})==1 and (len(cl)==1 or (len(cl)<=4 and tot>len(R)*1.5)):
            k=next(iter(cl)) if len(cl)==1 else (next(iter(cl))[0],'')
            if k==(12,141) and t=='u32': return 'event',None
            if tot>=2 and tot>len(R): return t,k
    return None
def strides(R,back=0):
    T=[len(r[0])-r[1] for r in R]; H=[]
    if len(set(T))<3: return
    for p in range(-60*back if back else 0,min(T)+0):
        for t,sz in (('u32',4),('u16',2),('u8',1)):
            try: ns=[int.from_bytes(r[0][r[1]+p:r[1]+p+sz],'little') for r in R]
            except Exception: continue
            if any(r[1]+p<0 or r[1]+p+sz>len(r[0]) for r in R) or max(ns)>300 or len(set(ns))<2: continue
            for k in range(1,130):
                d=len({x-k*n for x,n in zip(T,ns)})
                if all(x>=k*n for x,n in zip(T,ns)): H.append((d,p,t,k,Counter(ns).most_common(4)))
    H.sort(key=lambda h:h[0])
    for d,p,t,k,c in H[:4]:
        if d<=len(set(T))*.7: print(f'  STRIDE? {t} at +{p} ({R[0][1]+p:X}), item {k} bytes: distinct tails {len(set(T))} -> {d}; counts {c}')
def hexs(R):
    q=sorted(R,key=lambda r:len(r[0])-r[1])
    for r in [q[0],q[len(q)//2],q[-1]][:len(R)]: print('   ',r[5],r[4].label()[-40:],len(r[0])-r[1],':',r[0][r[1]:r[1]+int(opt('--hx','90'))].hex(' '))
import builtins
CAND=[]
def print(*x,**k):
    t=' '.join(map(str,x)); builtins.print(t)
    for l in t.split('\n'):
        w=l.split()
        if w and w[0] in ('u8','u16','u32','f32','ref','event','repeat','end','vec3'): CAND.append('  '*(w[0]=='ref' and l.startswith('  '))+l.split('  #')[0].strip())
def main():

    if a[0].endswith('.txt'): R=load(a[0])
    else:
        p=f'{os.path.dirname(os.path.abspath(__file__))}/tmp_{a[0]}_{a[1]}.txt'
        open(p,'w').write(f"class {a[0]} {a[1]}\nuse base/{ {'2':'hook','4':'group'}.get(a[0],'')}.txt\n" if a[0] in '24' else f"class {a[0]} {a[1]}\n")
        R=load(p)
        nm=Counter(r[4].name for r in R if r[4].name)
        print('names:',' ; '.join(k for k,_ in nm.most_common(6)),'| levels',sorted({r[5] for r in R}))
    print(len(R),'objs; tails',Counter(len(r[0])-r[1] for r in R).most_common(8))
    N=len(R); off0=R[0][1]
    done=False;guard=0
    while not done and guard<60:
        guard+=1
        m=min(len(r[0])-r[1] for r in R)
        if m==0: print('END; leftovers',Counter(len(r[0])-r[1] for r in R).most_common(6)); break
        cut=None
        for p in range(m):
            x=lists(R,p)
            if x: cut=(p,x);break
        end=cut[0] if cut else m
        best=[(-1e9,None)]*(end+1);best[0]=(0,None)
        def cand(p):
            c=[]
            raw=[r[0][r[1]+p:r[1]+p+4] for r in R]
            if p+4<=end:
                vs=[struct.unpack('<I',x)[0] for x in raw]
                ts=[tgt(r,r[1]+p) for r in R]
                if all(t is not None for t in ts):
                    cl=Counter((t.cat,t.cls) for t in ts if t)
                    if cl: c.append((4,1 if all(k[0]<2 for k in cl) else 5 if N>1 and len(set(vs))==1 and vs[0]<65536 else 12 if len(cl)<3 else 8,'ref',cl,sum(1 for t in ts if t==0)))
                    else: c.append((4,6,'ref',cl,N))
                fs=[struct.unpack('<f',x)[0] for x in raw]
                S=Counter(vs)
                if all(v==0 for v in vs): c.append((4,4.2,'u32',S,0))
                else:
                    if sum(f==0 or 1e-4<abs(f)<1e6 for f in fs)>=.9*N and all(abs(f)<1e7 for f in fs) and (N>3 or all(f==0 or 1e-4<abs(f) for f in fs)):
                        c.append((4,(4 if N>3 or 1e-3<max(map(abs,fs))<1e4 else 2)+2.5*sum(map(rnd,fs))/N,'f32',Counter('%.5g'%f for f in fs),0))
                    if all(v<65536 or v==NUL for v in vs):
                        c.append((4,5.5 if all(v<256 or v==NUL for v in vs) else 3.6,'u32',Counter(v if v!=NUL else -1 for v in vs),0))
            b=Counter(x[0] for x in raw)
            c.append((1,.9 if set(b)<={0,1} else .4,'u8',b,0))
            return c
        for p in range(end):
            for w,s,*i in cand(p):
                if best[p][0]+s>best[p+w][0]: best[p+w]=(best[p][0]+s,(p,w,i))
        out=[];p=end
        while p>0: out.append(best[p][1]);p=best[p][1][0]
        out=out[::-1]; stop=None
        for i in range(len(out)):
            j=i
            while j<len(out) and out[j][1]==1 and max(out[j][2][1])>3: j+=1
            if j-i>=9: stop=out[i][0]; out=out[:i]; break
        for p,w,(t,S,nul) in out:
            nmx=f'unk{R[0][1]+p:X}'
            if t=='ref':
                cs=S.most_common(9)
                s=' %d %d'%cs[0][0] if len(cs)==1 else ''
                info=' '.join(f'({k[0]},{k[1]})x{v}' for k,v in cs)+(f' null x{nul}' if nul else '')
            else: 
                s='';info=' '.join(f'{k}x{v}' for k,v in S.most_common(4))+(f' +{len(S)-4}' if len(S)>4 else '')
            print(f'{t} {nmx}{s}  # {info}')
        if stop is not None:
            for r in R: r[1]+=stop
            print('NOISE at',hex(R[0][1]),'tails',Counter(len(r[0])-r[1] for r in R).most_common(8))
            strides(R); hexs(R); return
        for r in R: r[1]+=end
        if not cut: 
            left=Counter(len(r[0])-r[1] for r in R)
            print('leftovers',left.most_common(8)); 
            if len(left)>1: strides(R,1); hexs(R)
            break
        t,k=cut[1]
        nmx=f'{R[0][1]:X}'
        if t=='event':
            C=Counter()
            for r in R: n=u32(r[0],r[1]);C[n]+=1;r[1]+=4+4*n
            print(f'event event{nmx}  # counts {dict(C)}')
        elif t=='ref':
            C=Counter()
            for r in R:
                if r[0][r[1]:r[1]+4]==b'\xfd\xff\xff\xff':
                    x=r[2].by_uuid.get(r[0][r[1]+4:r[1]+20]);r[1]+=20
                else: x=tgt(r,r[1]);r[1]+=4
                C[(x.cat,x.cls) if x else x]+=1
            print(f'ref unk{nmx}  # uuid ref {dict(C)}')
        else:
            sz={'u32':4,'u16':2,'u8':1}[t];C=Counter()
            for r in R: n=int.from_bytes(r[0][r[1]:r[1]+sz],'little');C[n]+=1;r[1]+=sz+4*n
            print(f'{t} count{nmx}\nrepeat count{nmx}  # counts {dict(C)}\n  ref item{nmx} {k[0]} {k[1]}\nend')
main()

if a[0].endswith('.txt'): pre=open(a[0]).read().rstrip(); nm=os.path.basename(a[0])
else: nm=f'{a[0]}_{a[1]}.txt'; pre=open(f'{os.path.dirname(os.path.abspath(__file__))}/tmp_{nm}').read().rstrip()
open(f'{os.path.dirname(os.path.abspath(__file__))}/cand_{nm}','w').write(pre+'\n'+'\n'.join(CAND)+'\n')
