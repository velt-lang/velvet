import sys; sys.path.insert(0,sys.argv[1]); import re,subprocess
from names import names
def read(d,p,f):
    o=subprocess.run(['callgrind_annotate','--threshold=99.99','--auto=no','--inclusive='+sys.argv[7],f'{d}/{f}'],capture_output=True,text=True).stdout
    A,N={},{}
    for l in o.splitlines():
        m=re.match(r'\s*([\d,]+)\s+\([^)]*\)\s+(?:\?\?\?:)?(\S+)',l)
        if not m or 'PROGRAM' in l: continue
        v=int(m[1].replace(',',''))
        if m[2].startswith('0x'): q=int(m[2].split("'")[0],16); A[q]=A.get(q,0)+v
        else: N[m[2]]=N.get(m[2],0)+v
    r,b,h=names(d,p,list(A)); print(d,'base',hex(b),'named',sum(1 for v in r.values() if v),'of',len(A))
    for a,v in A.items(): k=r[a] or 'other (wgpu, libc)'; N[k]=N.get(k,0)+v
    return N
a,b,p,f,n=sys.argv[2:7]
A,B=read(a,p,f),read(b,p,f); ta,tb=sum(A.values()),sum(B.values())
if sys.argv[7]=='no': print(f'total {ta/1e6:.0f} -> {tb/1e6:.0f} M ({100*(tb/ta-1):+.1f} %)')
for k in sorted(set(A)|set(B),key=lambda k:-abs(B.get(k,0)-A.get(k,0)))[:int(n)]:
    x,y=A.get(k,0)/1e6,B.get(k,0)/1e6; print(f'{y-x:+9.0f}  {x:8.0f} -> {y:8.0f}  {k[:110]}')
