from pathlib import Path
import subprocess,random,tempfile,sys
EXE=sys.argv[1] if len(sys.argv)>1 else "/tmp/diff_gpt"
from collections import Counter

def lcs(a,b):
    p=[0]*(len(b)+1)
    for x in a:
        q=[0]
        for j,y in enumerate(b,1):q.append(p[j-1]+1 if x==y else max(p[j],q[-1]))
        p=q
    return p[-1]
def check(a,b,expect,label,folder):
    for name,ls in [('old',a),('new',b)]: (folder/name).write_text(''.join(x+'\n' for x in ls))
    run=subprocess.run([EXE,str(folder/'old'),str(folder/'new')],text=True,capture_output=True,check=True)
    out=run.stdout.splitlines();assert all(x and x[0] in ' -+' for x in out);assert [x[1:] for x in out if x[0]!='+']==a;assert [x[1:] for x in out if x[0]!='-']==b;assert sum(x[0]==' ' for x in out)==expect,(label,run.stderr,expect);print(label,run.stderr.strip(),flush=True)
with tempfile.TemporaryDirectory() as p:
    p=Path(p);fixed=[([],[]),([],['x']),(['x'],[]),(['collision Aa'],['collision BB']),(['a','b','a'],['b','a','b']),([''],['']),(['+a','-b',' '],['-b','+a',' ']),(['x'*255],['x'*254+'y'])]
    for seed in range(10):
        r=random.Random(seed)
        for j in range(100):
            a=[r.choice(['','a','b','collision Aa','collision BB','+','-']) for i in range(r.randrange(40))];b=[r.choice(['','a','b','collision Aa','collision BB','+','-']) for i in range(r.randrange(40))];check(a,b,lcs(a,b),f'seed={seed} case={j}',p)
    for i,(a,b) in enumerate(fixed):check(a,b,lcs(a,b),f'edge={i}',p)
    a=[f'original-{i:06d}' for i in range(100000)];b=a.copy()
    for i in range(49000,51000):b[i]=f'changed-{i:06d}'
    check(a,b,98000,'large clustered',p)
    # Widely scattered edits: no easy single prefix/suffix reduction. Known LCS because all lines are unique and replacements disjoint.
    b=a.copy()
    for i in range(0,100000,10000):b[i]=f'changed-{i:06d}'
    check(a,b,99990,'large scattered',p)
