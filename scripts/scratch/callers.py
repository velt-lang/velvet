import subprocess,re,sys,collections
o=subprocess.run(['objdump','-dr','--no-show-raw-insn',sys.argv[1]],capture_output=True,text=True).stdout
cur=None; C=collections.Counter()
for l in o.splitlines():
    m=re.match(r'^[0-9a-f]+ <(.*)>:',l)
    if m: cur=m[1]; continue
    if 'R_X86' in l and re.search(sys.argv[2],l.split()[-1]): C[(cur,l.split()[-1].split('-0x')[0])]+=1
for k,v in C.most_common(60): print(v,k[0][:110],'->',k[1][-60:])
