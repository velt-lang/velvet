# locks.py <object> <root suffix ...>: functions reached from each root that take the lock of module state, and one way there
import subprocess,sys,re,collections
o=subprocess.run(['objdump','-dr','--no-show-raw-insn',sys.argv[1]],capture_output=True,text=True).stdout
cur=None; C=collections.defaultdict(set)
for l in o.splitlines():
    m=re.match(r'^[0-9a-f]+ <(.+)>:$',l)
    if m: cur=m[1]; continue
    m=re.search(r'R_X86_64_\w+\s+(\S+?)([-+]0x[0-9a-f]+)?$',l)
    if m and cur: C[cur].add(m[1]); continue
    m=re.search(r'\b(?:call|jmp)\s+[0-9a-f]+ <([^+>]+)>',l)
    if m and cur and m[1]!=cur: C[cur].add(m[1])
takes={'_Gmodule_state'}
print('functions that take it themselves:',sum(1 for f in C if '_Gmodule_state' in C[f]))
for r in sys.argv[2:]:
    for root in [f for f in C if f.endswith(r)]:
        way={root:None}; q=collections.deque([root]); hit=[]
        while q:
            f=q.popleft()
            for g in C.get(f,()):
                if g=='_Gmodule_state': hit.append(f); continue
                if g not in way and g in C and 'sched' not in g: way[g]=f; q.append(g)
        print('==',root,'reaches',len(way),'functions; module state in:')
        for f in hit:
            w=[];x=f
            while x: w.append(re.sub(r'^_V','',x)[-46:]); x=way[x]
            print('   ',' <- '.join(w[:5]))
