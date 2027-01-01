# prof.py <callgrind file> <divisor>: self instructions and calls per unit, by function
import re,sys
names={};fn=None;selfc={};calls={};skip=False
def nm(i,n):
    if n: names[i]=n.strip()
    return i
for l in open(sys.argv[1]):
    m=re.match(r'(c?)fn=\((\d+)\)(?: (.*))?$',l)
    if m:
        i=nm(m[2],m[3])
        if m[1]: c=i
        else: fn=i
        continue
    m=re.match(r'calls=(\d+)',l)
    if m:
        calls[c]=calls.get(c,0)+int(m[1]); skip=True; continue
    m=re.match(r'[+\-*\d]\S* (\d+)$',l)
    if m:
        if skip: skip=False
        else: selfc[fn]=selfc.get(fn,0)+int(m[1])
d=float(sys.argv[2]);agg={}
for i,v in selfc.items():
    n=re.sub(r"'\d+$",'',names[i]);a=agg.setdefault(n,[0,0]);a[0]+=v
for i,v in calls.items():
    n=re.sub(r"'\d+$",'',names[i]);agg.setdefault(n,[0,0])[1]+=v
t=0
for n,(a,b) in sorted(agg.items(),key=lambda x:-x[1][0])[:int(sys.argv[3]) if len(sys.argv)>3 else 28]: print(f'{a/d:9.1f} {b/d:7.2f}  {n[:130]}')
print(sum(selfc.values())/d,'all')
