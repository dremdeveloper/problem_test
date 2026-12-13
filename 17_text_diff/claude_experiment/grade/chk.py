import sys,subprocess,resource,time
def lines(f):
    x=open(f,'rb').read().split(b'\n')
    return x[:-1] if x and x[-1]==b'' else x
old=lines('old.txt'); new=lines('new.txt')
def subseq(sub,full):
    j=0
    for s in sub:
        while j<len(full) and full[j]!=s: j+=1
        if j==len(full): return False
        j+=1
    return True
b=sys.argv[1]
t=time.time()
p=subprocess.run(['./'+b,'old.txt','new.txt'],capture_output=True,timeout=600)
el=time.time()-t
ru=resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss
out=p.stdout.split(b'\n')
mi=[l[1:] for l in out if l.startswith(b'-') and not l.startswith(b'---')]
pl=[l[1:] for l in out if l.startswith(b'+') and not l.startswith(b'+++')]
sp=[l for l in out if l.startswith(b' ')]
print(f"{b}: rc={p.returncode} time={el:.1f}s maxrss={ru/1024:.1f}MB minus={len(mi)} plus={len(pl)} ctx={len(sp)} minus_subseq={subseq(mi,old)} plus_subseq={subseq(pl,new)} stderr={p.stderr[:120]!r}")
