"""Adds a 15th stage (number 11) and a start point to a COPY of the game. Argument: the folder of the copy.
The copy needs its own GAME.KWN and LVL011 (level 2 with renamed files). Never use it on the original."""
import sys,struct,uuid
import common
T=sys.argv[1];g=common.game();d=g.data
from kwn import Cur
I=lambda x:struct.pack('<I',x);FD=b'\xfd\xff\xff\xff'
c=Cur(d);n=c.u32();c.raw(20);H=[]
k=0
while k<n:
    f,m,h=c.u32(),c.u32(),c.u8();H.append([f,h,[c.raw(16) if h else None for _ in range(m)]]);k+=m
objs={};it=iter(g.objects)
for f,h,L in H:objs[f]=[next(it).bytes for _ in L]
hdr=c.p;last=g.objects[-1].end;names=d[last:len(d)-len(g.tail)]
def build(H,objs,names):
    o=I(sum(len(x[2]) for x in H))+d[4:24]
    for f,h,L in H:o+=I(f)+I(len(L))+bytes([h])+b''.join(x for x in L if x)
    for f,h,L in H:
        for b in objs[f]:o+=I(len(o)+4+len(b))+b
    return o+names+g.tail
assert build(H,objs,names)==d;print('rebuild without changes: identical')
nm={o.name.split(' (')[0]:o for o in g.objects if o.name}
S0,S2,SP2=nm['N00_Niv_menu out game'],nm['N02_Niv_mulmul factory'],nm['N02_S??_Spwn_Start']
SP0=[o for o in g.objects if (o.cat,o.cls)==(12,35) and o.name.startswith('N00')][0]
uS,uP,uI=[uuid.uuid5(uuid.NAMESPACE_DNS,x).bytes for x in('xxl-editor.test.stage11','xxl-editor.test.spawn11','xxl-editor.test.stage11.inner')]
b=S0.bytes;l=struct.unpack_from('<H',b)[0];p=2+l+4+4;assert struct.unpack_from('<I',b,p)[0]==0 and b.count(SP0.uuid)==1
title=b'N11_Niv_test'
stage=struct.pack('<H',len(title))+title+b[2+l:p]+I(11)+uI+b[p+20:].replace(SP0.uuid,uP)
assert SP2.bytes.count(S2.uuid)==1
spawn=SP2.bytes.replace(S2.uuid,uS).replace(b'N02_',b'N11_')
fs,fp,ft=12|29<<6,12|35<<6,12|25<<6
for h in H:
    if h[0]==fs:h[2].append(uS)
    if h[0]==fp:h[2].append(uP)
objs[fs].append(stage);objs[fp].append(spawn)
s=objs[ft][0];assert struct.unpack_from('<I',s,8)[0]==14 and struct.unpack_from('<I',s,1824)[0]==191
e=1828+191*20
s=s[:8]+I(15)+s[12:12+14*20]+FD+uS+s[12+14*20:1824]+I(192)+s[1828:e]+FD+uP+s[e:];objs[ft][0]=s
def ent(u,name):return FD+u+struct.pack('<H',len(name))+name+I(0)+I(0xffffffff)+bytes(16)+I(0xffffffff)+I(0xffffffff)
names=I(struct.unpack_from('<I',names)[0]+2)+names[4:]+ent(uS,b'N11_Niv_test (Structure de jeu)')+ent(uP,b'N11_S??_Spwn_Start (Structure de jeu/N11_Niv_test)')
out=build(H,objs,names);open(T+'/GAME.KWN','wb').write(out);print('GAME.KWN',len(d),'->',len(out))
x=common.kwn.load_game(T+'/GAME.KWN');print([ (o.name,o.size) for o in x.objects if o.name and 'N11' in o.name],x.tail==g.tail)
# level 11: the copied level now belongs to the new stage and start point
L=common.level(2);f=T+'/LVL011/LVL11.KWN';v=bytearray(open(f,'rb').read());te=L.table_end
q=v.find(S2.uuid);assert q<te;v[q:q+16]=uS
c1=bytes(v).count(SP2.uuid);v=bytes(v).replace(SP2.uuid,uP);open(f,'wb').write(v);print('level 11: stage in header, start point replaced',c1,'times')
print('UUIDS',uS.hex(),uP.hex())
for nn in(0,1,5):
    y=common.level(nn);print(nn,[len(y.classes[(12,q)]['globs']) for q in(29,35,26)])
