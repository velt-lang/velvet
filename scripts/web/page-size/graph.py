# web: page-size/graph.py <program.o> <where to keep it>: who needs whom, by the relocations, and what each thing alone keeps in the program.
# program.o lies beside program.wasm after `velt build --release --host velvet/wasm`, in target/velt/<app>-web: it has the names that the program lacks.
import sys,re,bisect,collections,pickle
from wasm import *
def sleb(b,i):
    r=s=0
    while True:
        x=b[i]; i+=1; r|=(x&127)<<s; s+=7
        if x<128:
            if x&64: r-=1<<s
            return r,i
def symtab(b):
    i,e=sec(b,'custom:linking'); _,i=leb(b,i); im=[f for _,f in imports(b)]; out=[]
    while i<e:
        k=b[i]; n,j=leb(b,i+1); q=j
        if k==8:
            c,q=leb(b,q)
            for _ in range(c):
                kind=b[q]; fl,q=leb(b,q+1); rec=None
                if kind in(0,2,4,5):
                    x,q=leb(b,q)
                    if not(fl&0x10) or fl&0x40: l,q=leb(b,q); nm=b[q:q+l].decode(errors='replace'); q+=l
                    else: nm=im[x] if kind==0 and x<len(im) else '?'
                    rec=(kind,nm,x,fl)
                elif kind==1:
                    l,q=leb(b,q); nm=b[q:q+l].decode(errors='replace'); q+=l
                    if fl&0x10: rec=(1,nm,None,fl)
                    else: a,q=leb(b,q); o,q=leb(b,q); z,q=leb(b,q); rec=(1,nm,(a,o,z),fl)
                else: _,q=leb(b,q); rec=(3,'sec',None,fl)
                out.append(rec)
        i=j+n
    return out
def load(p):
    b=open(p,'rb').read(); T=symtab(b); im=len(imports(b)); B=bodies(b); sg=segments(b)
    name={};size=[];node={}   # node ids
    def add(nm,z): size.append(z); node_names.append(nm); return len(size)-1
    node_names=[]; fn={}; dt={}
    for i,(s,_,e) in enumerate(B): fn[im+i]=add(None,e-s)
    for k,nm,x,fl in T:
        if k==0 and x in fn and node_names[fn[x]] is None: node_names[fn[x]]=nm
    dsym=[]
    for si,(k,nm,x,fl) in enumerate(T):
        if k==1 and x: 
            key=x
            if key not in dt: dt[key]=add('D:'+nm,x[2]); dsym.append((sg[x[0]][1]+x[1],sg[x[0]][1]+x[1]+x[2],dt[key]))
    dsym.sort()
    def target(si):
        k,nm,x,fl=T[si]
        if k==0: return fn.get(x)
        if k==1 and x: return dt[x]
    edges=collections.defaultdict(set)
    cs=sec(b,'code')[0]; ds=sec(b,'data')[0]; st=[s for s,_,e in B]; dst=[d[0] for d in dsym]
    import wasm
    for nm in('CODE','DATA'):
        r=sec(b,'custom:reloc.'+nm)
        if not r: continue
        i,e=r; sx,i=leb(b,i); n,i=leb(b,i)
        for _ in range(n):
            ty=b[i]; off,i=leb(b,i+1); idx,i=leb(b,i)
            if ty in(3,4,5,8,9,11,14,15,16,17,21,22,23): _,i=sleb(b,i)
            if ty==6: continue
            t=target(idx)
            if t is None: continue
            if nm=='CODE': o=cs+off; f=bisect.bisect_right(st,o)-1; src=f
            else:
                o=ds+off; f=bisect.bisect_right(dst,o)-1; src=dsym[f][2]
            if src!=t: edges[src].add(t)
    roots=[fn[x] for k,nm,x,fl in T if k==0 and x in fn and (fl&0x80 or fl&0x20 or nm in('main','_start','velt_main','__main_void'))]
    return b,node_names,size,edges,roots,len(B)
def dominators(n,edges,roots):
    R=n; succ=lambda v: roots if v==R else edges.get(v,())
    order=[];num={};st=[(R,iter(succ(R)))];num[R]=-1;seen={R}
    while st:
        v,it=st[-1]
        for w in it:
            if w not in seen: seen.add(w); st.append((w,iter(succ(w)))); break
        else: order.append(v); st.pop()
    order.reverse(); pos={v:i for i,v in enumerate(order)}
    pred=collections.defaultdict(list)
    for v in order:
        for w in succ(v): pred[w].append(v)
    idom={R:R}; ch=True
    while ch:
        ch=False
        for v in order[1:]:
            new=None
            for p in pred[v]:
                if p in idom:
                    if new is None: new=p
                    else:
                        a,c=p,new
                        while a!=c:
                            while pos[a]>pos[c]: a=idom[a]
                            while pos[c]>pos[a]: c=idom[c]
                        new=a
            if idom.get(v)!=new: idom[v]=new; ch=True
    return idom,order,R
if __name__=='__main__':
    b,N,Z,E,roots,nf=load(sys.argv[1]); n=len(N)
    print('nodes',n,'functions',nf,'edges',sum(map(len,E.values())),'roots',[N[r] for r in roots][:20],len(roots))
    idom,order,R=dominators(n,E,roots)
    ret=collections.Counter()
    for v in reversed(order):
        ret[v]+=Z[v] if v!=R else 0
        if v!=R: ret[idom[v]]+=ret[v]
    print('reached',len(order)-1,ret[R],'of',sum(Z))
    un=[v for v in range(n) if v not in idom]; print('unreached',len(un),sum(Z[v] for v in un),[N[v] for v in un[:5]])
    for v,z in ret.most_common(90):
        if v!=R: print(f'{z:10,} own {Z[v]:8,} {N[v][:110]}   <- {N[idom[v]][:60] if idom[v]!=R else "ROOT"}')
    pickle.dump((N,Z,E,roots,idom,dict(ret)),open(sys.argv[2],'wb'))
