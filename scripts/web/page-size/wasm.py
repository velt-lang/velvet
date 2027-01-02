# web: page-size/reads a WebAssembly file or object: its sections, functions, names, data. By itself: wasm.py <file>, the sections raw and with gzip.
# program.o lies beside program.wasm after `velt build --release --host velvet/wasm`, in target/velt/<app>-web: it has the names that the program lacks.
import sys,gzip
K={0:'custom',1:'type',2:'import',3:'function',4:'table',5:'memory',6:'global',7:'export',8:'start',9:'element',10:'code',11:'data',12:'datacount',13:'tag'}
def leb(b,i):
    r=s=0
    while True:
        x=b[i]; i+=1; r|=(x&127)<<s; s+=7
        if x<128: return r,i
def sections(b):
    i=8; out=[]
    while i<len(b):
        k=b[i]; n,j=leb(b,i+1); name=K[k]; c=j
        if k==0:
            l,q=leb(b,j); name='custom:'+b[q:q+l].decode(); c=q+l
        out.append((name,c,j+n,i)); i=j+n
    return out
def sec(b,name): return next(((c,e) for n,c,e,_ in sections(b) if n==name),None)
def imports(b):
    s=sec(b,'import'); 
    if not s: return []
    n,i=leb(b,s[0]); out=[]
    for _ in range(n):
        l,i=leb(b,i); m=b[i:i+l].decode(); i+=l
        l,i=leb(b,i); f=b[i:i+l].decode(); i+=l
        k=b[i]; i+=1
        if k==0: _,i=leb(b,i); out.append((m,f))
        elif k==1:
            i+=1; fl,i=leb(b,i); _,i=leb(b,i)
            if fl&1: _,i=leb(b,i)
        elif k==2:
            fl,i=leb(b,i); _,i=leb(b,i)
            if fl&1: _,i=leb(b,i)
        elif k==3: i+=2
        elif k==4: i+=1; _,i=leb(b,i)
    return out
def bodies(b):
    s=sec(b,'code'); n,i=leb(b,s[0]); out=[]
    for _ in range(n):
        l,j=leb(b,i); out.append((i,j,j+l)); i=j+l
    return out
def names(b):
    """function index -> name, from the name section"""
    s=sec(b,'custom:name'); r={}
    if not s: return r
    i,e=s
    while i<e:
        k=b[i]; n,j=leb(b,i+1)
        if k==1:
            c,q=leb(b,j)
            for _ in range(c):
                x,q=leb(b,q); l,q=leb(b,q); r[x]=b[q:q+l].decode(errors='replace'); q+=l
        i=j+n
    return r
def symbols(b):
    """from an object's linking section: functions' index->name; data symbols (name, segment, offset, size)"""
    i,e=sec(b,'custom:linking'); _,i=leb(b,i); F={};D=[];seg=[]
    while i<e:
        k=b[i]; n,j=leb(b,i+1); q=j
        if k==5:
            c,q=leb(b,q)
            for _ in range(c):
                l,q=leb(b,q); nm=b[q:q+l].decode(errors='replace'); q+=l; _,q=leb(b,q); _,q=leb(b,q); seg.append(nm)
        if k==8:
            c,q=leb(b,q); im=[f for _,f in imports(b)]
            for _ in range(c):
                kind=b[q]; fl,q=leb(b,q+1)
                if kind in(0,2,4,5):
                    x,q=leb(b,q)
                    if not(fl&0x10) or fl&0x40:
                        l,q=leb(b,q); nm=b[q:q+l].decode(errors='replace'); q+=l
                    else: nm=im[x] if kind==0 and x<len(im) else '?'
                    if kind==0: F[x]=nm
                elif kind==1:
                    l,q=leb(b,q); nm=b[q:q+l].decode(errors='replace'); q+=l
                    if not fl&0x10: a,q=leb(b,q); o,q=leb(b,q); z,q=leb(b,q); D.append((nm,a,o,z))
                elif kind==3: _,q=leb(b,q)
        i=j+n
    return F,D,seg
def segments(b):
    s=sec(b,'data'); n,i=leb(b,s[0]); out=[]
    for _ in range(n):
        f,i=leb(b,i)
        if f==2: _,i=leb(b,i)
        at=None
        if f!=1:
            op=b[i]; i+=1; r=sh=0
            while True:
                x=b[i]; i+=1; r|=(x&127)<<sh; sh+=7
                if x<128: break
            i+=1; at=r
        l,i=leb(b,i); out.append((at,i,i+l)); i+=l
    return out
if __name__=='__main__':
    b=open(sys.argv[1],'rb').read(); print(len(b),len(gzip.compress(b,9)))
    for n,c,e,st in sections(b): print(f"{n:28}{e-st:11,} gz {len(gzip.compress(b[st:e],9)):10,}")
    print('functions',len(bodies(b)),'imports',len(imports(b)),'names',len(names(b)),'segments',len(segments(b)))
