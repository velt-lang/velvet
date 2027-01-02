# web: page-size/who.py <program.o>: who outside of it calls into regular expressions, JSON, Proxy; who(title, pattern) for others.
# program.o lies beside program.wasm after `velt build --release --host velvet/wasm`, in target/velt/<app>-web: it has the names that the program lacks.
from whatif import *
def short(n): return re.sub(r'_([0-9a-f]{2})(?![0-9a-f]*~)',lambda q:chr(int(q.group(1),16)) if 32<=int(q.group(1),16)<127 else q.group(0),n)[:140]
def who(t,rx,skip=None):
    r=re.compile(rx); s=collections.Counter()
    for v in ALL:
        if r.search(N[v]): continue
        for w in E.get(v,()):
            if r.search(N[w]): s[(N[v],N[w])]+=1
    print('\n##',t,len(s))
    for (a,c),_ in sorted(s.items())[:45]: print('  ',short(a)[:95],' -> ',short(c)[:70])
who('regex','^_V3stdP4textP5regex')
who('json','^_V3stdP8encodingP4json')
who('proxy','^_V3stdP4langP5proxy')
