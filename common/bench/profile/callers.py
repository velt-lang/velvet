# mal.py <callgrind> <unit> [function part]: who calls it, per unit
import re,sys
names={};fn=None;cur=None;tot={}
want=sys.argv[3] if len(sys.argv)>3 else 'mi_malloc'
rows=[]
for l in open(sys.argv[1]):
    m=re.match(r'(c?)fn=\((\d+)\)(?: (.*))?$',l)
    if m:
        if m[3]: names[m[2]]=m[3].strip()
        if m[1]: cur=m[2]
        else: fn=m[2]
        continue
    m=re.match(r'calls=(\d+)',l)
    if m: rows.append((cur,fn,int(m[1])))
for c,f,n in rows:
    if names[c].split("'")[0]==want or (want!='mi_malloc' and want in names[c]): tot[names[f]]=tot.get(names[f],0)+n
u=float(sys.argv[2])
for k,v in sorted(tot.items(),key=lambda x:-x[1])[:18]: print(f'{v/u:8.2f} {k[:170]}')
