# web: page-size/split.py <program.o>: what is in a page's program, by kind, package, module and generic function, and its data.
# program.o lies beside program.wasm after `velt build --release --host velvet/wasm`, in target/velt/<app>-web: it has the names that the program lacks.
import sys,re,zlib
from collections import defaultdict
from wasm import *
p=sys.argv[1]; b=open(p,'rb').read(); F,D,S=symbols(b); im=len(imports(b)); B=bodies(b)
gz=lambda x: len(zlib.compress(x,9))
def dem(n):
    """package path of a _V name"""
    i=1; parts=[]
    if not n.startswith('_V'): return None
    while i<len(n):
        k=n[i]
        m=re.match(r'[A-Z](\d+)',n[i:])
        if not m: break
        l=int(m.group(1)); i+=len(m.group(0)); parts.append((k,n[i:i+l])); i+=l
    return parts
def kind(n):
    if n.startswith('_G'): return 'G:'+re.match(r'_G([a-z_]*?)(?:_|\d|$)',n).group(1)
    q=dem(n)
    if not q: return 'other:'+re.split(r'[_.$]',n.strip('_'))[0]
    return q[0][1]+'/'+(q[1][1] if len(q)>1 else '')
fs=[(F.get(im+i,'?'),b[s:e]) for i,(s,_,e) in enumerate(B)]
# (relocations are padded to 5 bytes in both files)
tot=sum(len(x) for _,x in fs); allz=gz(b''.join(x for _,x in fs)); print('code',tot,'gz',allz,'functions',len(fs))
g=defaultdict(list)
for i,(n,x) in enumerate(fs): g[kind(n)].append(i)
def without(ix):
    ix=set(ix); return allz-gz(b''.join(x for i,(_,x) in enumerate(fs) if i not in ix))
def table(g,top,title):
    print('\n##',title); r=sorted(g.items(),key=lambda kv:-sum(len(fs[i][1]) for i in kv[1]))
    for k,ix in r[:top]:
        s=sum(len(fs[i][1]) for i in ix); print(f'{k[:60]:60}{len(ix):6}{s:11,}{100*s/tot:6.1f}% gz {without(ix):9,}')
table(g,45,'kinds and packages')
G=[i for i,(n,_) in enumerate(fs) if n.startswith('_G')]; V=[i for i in range(len(fs)) if i not in set(G)]
anys=[i for i in G if re.match(r'_Gany',fs[i][0])]
tr=[i for i in range(len(fs)) if 'transfer' in fs[i][0] or 'xfer' in fs[i][0]]
for t,ix in(('all compiler-made (_G)',G),('_Gany*',anys),('transfer anything',tr)): print(t,len(ix),sum(len(fs[i][1]) for i in ix),'gz',without(ix))
print('\n## largest 40'); 
for n,x in sorted(fs,key=lambda f:-len(f[1]))[:40]: print(f'{len(x):8,} {n[:150]}')
m=defaultdict(list)
for i,(n,_) in enumerate(fs):
    q=dem(n)
    if q and q[0][1] in('velvet','velt','std','hello'): m['/'.join(x for k,x in q if k in 'VP')].append(i)
table(m,60,'modules')

# the same generic function written out for several types
h=defaultdict(list)
for i,(n,_) in enumerate(fs):
    if '_T' in n and n.startswith('_V'): h[re.split(r'_T(?=\d|[a-z])',n)[0]].append(i)
h={k:v for k,v in h.items() if len(v)>1}
print('\n## generic functions written out more than once:',sum(map(len,h.values())),'copies of',len(h),'bytes',sum(len(fs[i][1]) for v in h.values() for i in v),'gz',without([i for v in h.values() for i in v]))
table(h,25,'generic, by function')
e=defaultdict(list)
for i,(_,x) in enumerate(fs): e[x].append(i)
dup=[i for v in e.values() for i in v[1:]]; print('\nexactly the same body as another:',len(dup),sum(len(fs[i][1]) for i in dup),'gz',without(dup))
sg=segments(b); n=defaultdict(int); allb=b''
big=[]
for nm,a,o,z in D:
    if a<len(sg): at,st,en=sg[a]; x=b[st+o:st+o+z]; big.append((z,x)); allb+=x
print('data',len(allb),'gz',gz(allb))
def cls(x):
    t=x
    if b'@vertex' in t or b'@fragment' in t or b'@compute' in t or b'fn ' in t and b'vec' in t: return 'shader text'
    pr=sum(32<=c<127 for c in t)/max(len(t),1)
    if len(t)>400: return 'table or long binary' if pr<.8 else 'long text'
    return 'short text' if pr>.6 else 'short binary'
q=defaultdict(list)
for z,x in big: q[cls(x)].append(x)
for k,v in sorted(q.items(),key=lambda kv:-sum(map(len,kv[1]))): print(f'{k:24}{len(v):7}{sum(map(len,v)):11,} gz {gz(b"".join(v)):9,}')
print('## long')
for z,x in sorted(big,key=lambda t:-t[0])[:26]: print(z,x[:90])
