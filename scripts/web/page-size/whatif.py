# web: page-size/whatif.py <program.o>: how much smaller the program is without some functions (by a pattern of their names) and all that only they need.
# program.o lies beside program.wasm after `velt build --release --host velvet/wasm`, in target/velt/<app>-web: it has the names that the program lacks.
import sys,re,zlib
from graph import *
p=sys.argv[1]; b,N,Z,E,roots,nf=load(p); B=bodies(b); T=symtab(b); sg=segments(b)
dpos={}
for k,nm,x,fl in T:
    if k==1 and x: dpos['D:'+nm]=b[sg[x[0]][1]+x[1]:sg[x[0]][1]+x[1]+x[2]]
def reach(cut=lambda n:False, cutedge=None):
    bad=[cut(x) for x in N]; seen=set(r for r in roots if not bad[r]); st=list(seen)
    while st:
        v=st.pop()
        for w in E.get(v,()):
            if w not in seen and not bad[w] and not(cutedge and cutedge(N[v],N[w])): seen.add(w); st.append(w)
    return seen
def gz(s): return len(zlib.compress(b''.join(b[B[v][1]:B[v][2]] for v in range(nf) if v in s)+b''.join(dpos[N[v]] for v in sorted(s) if v>=nf),9))
ALL=reach(); base=sum(Z[v] for v in ALL); bg=gz(ALL); print('base',base,bg,len(ALL))
def try_(t,rx,ce=None):
    r=re.compile(rx) if rx else None
    s=reach((lambda n:bool(r.search(n))) if r else (lambda n:False),ce)
    print(f'{t:58}{base-sum(Z[v] for v in s):11,} gz {bg-gz(s):9,}  functions {sum(1 for v in ALL if v<nf)-sum(1 for v in s if v<nf):6}',flush=True); return s
if __name__=='__main__':
    V=lambda *m:'|'.join('^_V6velvetP6nativeP\\d+'+x+'(?:N|P)' for x in m)
    L=[('regular expressions','^_V3stdP4textP5regex'),
    ('JSON','^_V3stdP8encodingP4json'),
    ('dates, Intl, numbers by language','^_V3stdP\\d+(?:prelude|time|lang)P\\d+(?:date|intl|locale)'),
    ('inspect: values printed for console','^_V3stdP4langP5hooksP\\d+inspect|^_Gany(?:format|inspect)|inspectLayout'),
    ('hand over to other threads (transfer)','transfer|xfer'),
    ('module_drop: what the end of the program frees','^_Gmodule_drop$'),
    ('Proxy and Reflect','^_V3stdP4langP5proxy|^_Gproxy'),
    ('tables of each type held as any (all _Gany*)','^_Gany'),
    ('  of it: set','^_Gany(?:set|tryset|setindex|delete|deleteindex)'),
    ('  of it: call, apply','^_Gany(?:call|apply)_'),
    ('  of it: reflect, keys, member, has','^_Gany(?:reflect|keys|member|has)_'),
    ('array views (typed array seen as any array)','^_V3stdP4langP5hooksP11array__view'),
    ('settings that are kept (persist)',V('settings_2dfile','persist','keeper')),
    ('text fields',V('field','editor','editing','text_2dinput','text_2dclient','editmenu','input_2dkind')),
    ('screen readers',V('heard','telling','says')+'|^_V6velvetP4a11y'),
    ('movement',V('motions','motion','spring','path','slidein','glide','going')),
    ('list, rows, data grid',V('list','rows','data_2dgrid')),
    ('layout of a grid','^_V6velvetP6layoutP\\d+(?:grid|tracks)'),
    ('pictures, files',V('files','image','picture','choose')+'|^_V6velvetP5media'),
    ('swapped while it runs (velt dev)','swap|hung'),
    ('errors of a shader in words','^_V6velvetP3gpuP6shaderN6SourceM5error'),
    ('server side of a component (wire)','^_V6velvetP4coreP4wire'),
    ]
    for t,r in L: try_(t,r)
    try_('transfer + module_drop + any tables + inspect','transfer|xfer|^_Gmodule_drop$|^_Gany|inspect')
