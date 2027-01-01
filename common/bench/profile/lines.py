# lines.py <callgrind> <function part> <unit>: self + malloc calls per source line in functions that match
import re,sys
names={};files={};fn=None;f=None;line=0;self_={};mal={};nx=None;cur=None
want=sys.argv[2];u=float(sys.argv[3])
for l in open(sys.argv[1]):
    m=re.match(r'(fl|fi|fe)=\((\d+)\)(?: (.*))?$',l)
    if m:
        if m[3]: files[m[2]]=m[3].strip()
        f=m[2]; continue
    m=re.match(r'(c?)fn=\((\d+)\)(?: (.*))?$',l)
    if m:
        if m[3]: names[m[2]]=m[3].strip()
        if m[1]: cur=m[2]
        else: fn=m[2]
        continue
    m=re.match(r'calls=(\d+)',l)
    if m: nx=int(m[1]); continue
    m=re.match(r'([+\-*\d]\S*)(?: (\d+))?$',l)
    if m and m[2] is not None:
        a=m[1]
        line = line if a=='*' else line+int(a) if a[0] in '+-' else int(a)
        if want in names.get(fn,''):
            k=(files.get(f,'?').split('/')[-1],line)
            if nx is not None:
                if True: mal.setdefault(k,{}); n=names[cur].split("'")[0][-40:]; mal[k][n]=mal[k].get(n,0)+nx
            else: self_[k]=self_.get(k,0)+int(m[2])
        nx=None
for k in sorted(set(self_)|set(mal)):
    c={n:round(v/u,2) for n,v in mal.get(k,{}).items() if v/u>=.05}
    if self_.get(k,0)/u>=2 or c: print(f"{k[0]}:{k[1]:<5} {self_.get(k,0)/u:7.1f} {c}")
