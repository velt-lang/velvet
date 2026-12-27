# names.py <dir> <program>: address -> name, from the object file's symbols and one offset that fits
import subprocess,collections,sys,re
def names(d,p,addrs):
    o=subprocess.run(['nm',f'{d}/{p}.o'],capture_output=True,text=True).stdout
    S={int(l.split()[0],16):l.split()[2] for l in o.splitlines() if len(l.split())==3 and l.split()[1] in 'tT'}
    V=list(S); 
    c=collections.Counter()
    for a in list(addrs)[:60]:
        for v in V: c[a-v]+=1
    base,hits=c.most_common(1)[0]
    return {a:S.get(a-base) for a in addrs},base,hits
if __name__=='__main__':
    ad=[int(x,16) for x in sys.argv[3:]]
    r,b,h=names(sys.argv[1],sys.argv[2],ad); print(hex(b),h,{hex(k):v for k,v in r.items()})
