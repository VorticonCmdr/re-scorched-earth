"""First, separate version of the address check (tools/addresses.py is the one in use).
Compares SCORCH.EXE - OBJ per name, without the symbol list:
    python3 tools/rebuild.py check -v > v.txt; python3 tools/adr.py v.txt
"""
import sys,struct,collections,re
sys.path.insert(0,'tools')
import omf,rebuild as r
src=open('tools/omf.py').read()
src=src.replace('            if loc == 3 and T == 0:','            self.__dict__.setdefault("allfix",[]).append((segi,base,loc,T,targt,ext,datum if T==0 else None,disp,size,(locat>>14)&1))\n            if loc == 3 and T == 0:')
m={'__name__':'omf2'};exec(compile(src,'omf2','exec'),m);Obj=m['Obj']
ok=collections.defaultdict(dict)
for l in open(sys.argv[1]):
    if l.startswith('ok'):
        t=l.split();s,o=[int(v,16) for v in t[3].split(':')];ok[t[1]][t[2]]=((s-0x1000)*16+o,int(t[4]))
D=collections.defaultdict(lambda:collections.defaultdict(list));kinds=collections.Counter();n=0;unl=[]
import os
for mm,p in r.modules():
    name=os.path.splitext(os.path.basename(p))[0]
    o=Obj(open(os.path.join(r.RB,mm+'.OBJ'),'rb').read())
    fs=r.functions(o);ff=r.functions(o,full=True);pl=[]
    for (q,a,b,si),(fq,*_) in zip(fs,ff):
        w=ok[name].get(fq) or ok[name].get(q)
        if w: pl.append((si,a,b,w[0],q))
        else: unl.append((name,q))
    for segi,base,loc,T,targt,ext,datum,disp,size,M in o.allfix:
        if ext in omf.FP_FIXUPS: continue
        for si,a,b,x,q in pl:
            if si==segi and a<=base<b:
                e=x+base-a;d=o.segs[si]['data'];n+=1
                if targt==2: key=('ext',ext)
                elif targt==0: key=('seg',name,o.segs[datum-1]['name'] if datum and datum<=len(o.segs) else datum)
                else: key=('grp',name,datum)
                kinds[(loc,T,targt,M)]+=1
                if loc in(1,5):
                    add=(struct.unpack_from('<H',d,base)[0]+disp)&0xffff;got=struct.unpack_from('<H',r.IMG,e)[0]
                    if not M: got=(got+e+2)&0xffff; add=add;
                    D[key+('off' if M else 'rel',)][(got-add)&0xffff].append((name,q,hex(base-a)))
                elif loc==3:
                    add=(struct.unpack_from('<H',d,base)[0]+disp)&0xffff
                    if r.IMG[e-1]==0x9a or d[base-1]!=0x9a:
                        lo,sg=struct.unpack_from('<HH',r.IMG,e);t=sg*16+lo
                    else: t=e-1+5+struct.unpack_from('<h',r.IMG,e+2)[0]
                    D[key+('far',)][t-add].append((name,q,hex(base-a)))
                elif loc==2: D[key+('seg',)][struct.unpack_from('<H',r.IMG,e)[0]].append((name,q,hex(base-a)))
                break
print('fixups',n,'unplaced',unl[:10],kinds)
bad={k:v for k,v in D.items() if len(v)>1}
print('targets',len(D),'consistent',len(D)-len(bad),'inconsistent',len(bad))
from collections import Counter
print(Counter((k[0],k[-1]) for k in D),Counter((k[0],k[-1]) for k in bad))
minority=0
for k,v in sorted(bad.items(),key=str):
    c=sorted(((len(s),hex(a),s[:3]) for a,s in v.items()),reverse=True);minority+=sum(x[0] for x in c[1:]);print(k,c[:4])
print('minority sites',minority)
# distinct ext names at same address
print('-----')
sy={}
for l in open('ghidra/game_symbols.txt'):
    q=l.rstrip('\n').split('|')
    if len(q)>2 and re.match(r'[0-9a-f]+:[0-9a-f]+$',q[1]):
        s,o=[int(v,16) for v in q[1].split(':')];sy.setdefault((s-0x1000)*16+o,(q[0],q[2]))
mods=set();fn=set();sites=0
for k,v in bad.items():
    if k[0]!='ext': continue
    vals=sorted(v.items(),key=lambda z:-len(z[1]))
    for a,s in vals[1:]:
        sites+=len(s);mods|={x[0] for x in s};fn|={(x[0],x[1]) for x in s}
    base=0 if k[2]=='far' else 0x4f380
    print(k[1],k[2],[(hex(a),len(s),sy.get(a if k[2]=='far' else a+0x4f380)) for a,s in vals],[ (x[0],x[1]) for a,s in vals[1:] for x in s][:3])
print('ext inconsistent',sum(k[0]=='ext' for k in bad),'minority sites',sites,'functions',len(fn),'modules',len(mods))
print('sections inconsistent',[(k[1:],len(v)) for k,v in bad.items() if k[0]=='seg'])
