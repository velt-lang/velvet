# alone.py <worktree> <package folder>: each line of its mutations.txt against the test file it names, alone. First with nothing changed.
import subprocess,sys,os,re
root,pkg=sys.argv[1],sys.argv[2]
os.chdir(root)
lines=[l.rstrip('\n') for l in open(os.environ.get('ROWS') or f'{pkg}/mutations.txt') if ' | ' in l and (len(sys.argv)<4 or sys.argv[3] in l)]
def run(test):
    d,t=test.split('/tests/')
    r=subprocess.run(['../../scripts/limit.pl','600','velt','test','tests/'+t],cwd=d,capture_output=True,text=True)
    out=r.stdout+r.stderr
    return r.returncode,re.findall(r'^FAILED (.*)',out,re.M),out
tests=sorted({l.split(' | ')[-1] for l in lines})
for t in tests:
    c,f,o=run(t); print('BEFORE',t,'ok' if c==0 else 'RED '+str(f)+o[-300:],flush=True)
    if c: sys.exit(1)
for l in lines:
    p=l.split(' | '); file,frm,to,test=p[0],p[1],' | '.join(p[2:-1]).strip() if p[2:-1]!=[''] else '',p[-1]
    s=open(file).read()
    if frm not in s: print('STALE',l,flush=True); continue
    open(file,'w').write(s.replace(frm,to,1))
    try: c,f,o=run(test)
    finally: open(file,'w').write(s)
    v='STALE, does not compile' if any('build failed' in x for x in f) else 'ok' if f else ('MISSED' if c==0 else 'NO RESULT '+o[-400:])
    print(v,'|',frm[:80],'->',to[:60],'|',(f or [''])[0][:90],flush=True)
print('end')
