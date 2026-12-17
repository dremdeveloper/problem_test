import sys
old=open(sys.argv[1],errors='replace').read().split('\n'); new=open(sys.argv[2],errors='replace').read().split('\n')
if old and old[-1]=='': old=old[:-1]
if new and new[-1]=='': new=new[:-1]
out=open(sys.argv[3],errors='replace').read().split('\n')
A=[];B=[];plus=minus=same=0;other=0
for l in out:
    if l.startswith('+'): B.append(l[1:]); plus+=1
    elif l.startswith('-'): A.append(l[1:]); minus+=1
    elif l.startswith(' '): A.append(l[1:]); B.append(l[1:]); same+=1
    else: other+=1
def strip(x): return [s.lstrip(' ') for s in x]
okA = A==old or strip(A)==strip(old); okB = B==new or strip(B)==strip(new)
print(f"plus={plus} minus={minus} same={same} other_lines={other} reconstructA={okA} reconstructB={okB}")
