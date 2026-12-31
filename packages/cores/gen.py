# cores (trial): writes src/ranges.velt, the loops of packages/liquid's step over a range, on addresses that several workers may share.
import re
s=open('../liquid/src/step.velt').read(); f=open('../liquid/src/field.velt').read()
def fun(src,name):
    m=re.search(r'export function '+name+r'\((.*?)\): void \{\n(.*?)\n\}\n',src,re.S); return m.group(1),m.group(2)
def conv(name,src):
    params,body=fun(src,name)
    ps=[p.strip() for p in params.replace('\n',' ').split(',') if p.strip()]
    arr={}; out=[]
    for p in ps:
        n,t=p.split(': ')
        t2=t.replace('readonly ','')
        if t2.endswith('[]'): arr[n]=t2[:-2]; out.append(f'{n}: Ptr<{t2[:-2]}>')
        else: out.append(p)
    i=0;res=''
    while i<len(body):
        m=re.compile(r'\b('+'|'.join(arr)+r')\[').match(body,i) if (i==0 or not (body[i-1].isalnum() or body[i-1] in '_.')) else None
        if not m: res+=body[i]; i+=1; continue
        d=1;j=m.end()
        while d: d+={'[':1,']':-1}.get(body[j],0); j+=1
        idx=body[m.end():j-1]; n=m.group(1); t=arr[n]
        idx=re.sub(r'\b('+'|'.join(arr)+r')\[([^\[\]]*)\]',lambda k:f'r{arr[k.group(1)]}({k.group(1)}, {k.group(2)})',idx)
        w=re.compile(r' = (.*?);\n',re.S).match(body,j)
        if w:
            v=w.group(1); v=re.sub(r'\b('+'|'.join(arr)+r')\[([^\[\]]*)\]',lambda k:f'r{arr[k.group(1)]}({k.group(1)}, {k.group(2)})',v)
            res+=f'w{t}({n}, {idx}, {v});\n'; i=w.end()
        else: res+=f'r{t}({n}, {idx})'; i=j
    # the outer loop over a range
    res,k=re.subn(r'for \(let (\w+): u32 = 0; \1 < (count|cells)(.*?); \1\+\+\)',r'for (let \1: u32 = from; \1 < to; \1++)',res,1)
    if not k: print('NO LOOP',name,res[:300])
    return f'export function {name}({", ".join(out)}, from: u32, to: u32): void {{\n{res}\n}}\n'
consts=re.findall(r'^(?:export )?const \w+: \w+ = .*?;',s,re.M)
helpers=[re.search(r'(?:export )?function '+n+r'\(.*?\n\}\n',s,re.S).group(0) for n in('within','back','cellOf')]
o='''// cores (trial): the loops of packages/liquid's step, each over a range, on addresses that several workers may share. Written by gen.py.
import { Ptr } from "velt/ffi";

function rf32(p: Ptr<f32>, i: u32): f32 {
  // SAFETY: the caller's ranges lie in the lists.
  return unsafe { Ptr.read<f32>(p, i as usize) };
}
function ru32(p: Ptr<u32>, i: u32): u32 {
  // SAFETY: as above.
  return unsafe { Ptr.read<u32>(p, i as usize) };
}
function wf32(p: Ptr<f32>, i: u32, v: f32): void {
  // SAFETY: as above, and nobody else has this place in this turn.
  unsafe {
    Ptr.write<f32>(p, i as usize, v);
  }
}
function wu32(p: Ptr<u32>, i: u32, v: u32): void {
  // SAFETY: as above.
  unsafe {
    Ptr.write<u32>(p, i as usize, v);
  }
}

'''+'\n'.join(c if c.startswith('export') else c for c in consts)+'\n\n'+'\n'.join(h if h.startswith('export') else h for h in helpers)+'\n'
for n in('carry','gather','crowd','shove','settle'): o+=conv(n,s)+'\n'
for n in('fill','smooth'): o+=conv(n,f)+'\n'
open('src/ranges.velt','w').write(o)
