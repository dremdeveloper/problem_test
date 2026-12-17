#!/usr/bin/env python3
"""10 test groups per problem; not independent GPT responses."""
import collections as C, functools as F, itertools as I, math, pathlib as P, random, re, subprocess as S, tempfile, json, traceback, statistics
from fractions import Fraction
ROOT=P.Path(__file__).resolve().parent.parent
TMP=tempfile.TemporaryDirectory(); W=P.Path(TMP.name)
results={}
def note(name,detail):
    rows=results[p.name];rows.append({'case':len(rows)+1,'name':name,'status':'PASS','detail':str(detail)});print(p.name,len(rows),name,detail,flush=True)
def build(name,code=None,flags=()):
    src=p/'gpt_experiment/solution'/name;exe=W/(p.name+src.stem)
    if code:
        w=W/(exe.name+'.c');w.write_text('#define main original_main\n#include '+json.dumps(str(src))+'\n#undef main\n'+code);src=w
    S.run(['gcc','-std=c99','-O2',str(src),'-o',str(exe),'-lm',*flags],check=True);return exe
def run(exe,*args,inp=None):return S.check_output([str(exe),*map(str,args)],input=inp,text=True,cwd=W,stderr=S.STDOUT,timeout=120)
def ns(name,marker):
    d={};exec((p/'gpt_experiment/solution'/name).read_text().split(marker)[0],d);return d
def cat(n):return math.comb(2*n,n)//(n+1)
def stack(a):
    s=[];want=1;h=0
    for x in a:
        s.append(x);h=max(h,len(s))
        while s and s[-1]==want:s.pop();want+=1
    return h if not s else None
def bounded(n,k):
    d={0:1}
    for i in range(2*n):
        e=C.Counter()
        for h,c in d.items():
            if h<k and (i+h)//2<n:e[h+1]+=c
            if h:e[h-1]+=c
        d=e
    return d.get(0,0)
def lcs(a,b):
    d=[0]*(len(b)+1)
    for x in a:
        q=[0]
        for j,y in enumerate(b,1):q.append(d[j-1]+1 if x==y else max(d[j],q[-1]))
        d=q
    return d[-1]
def test():
    n=p.name.split('_')[0]
    if n=='01':
        e=build('fnv1a_multicollision.c',r'''int main(void){for(unsigned i=0;i<10;i++){char s[32];snprintf(s,sizeof s,"test%u",i);printf("%u %u %u %u\n",i,h31(i,s),fn(2166136261u,s),h31(i,"Aa")==h31(i,"BB"));}}''')
        for line in run(e).splitlines():
            i,a,b,c=map(int,line.split());h=i;f=2166136261
            for x in f'test{i}'.encode():h=(31*h+x)&0xffffffff;f=((f^x)*16777619)&0xffffffff
            assert(a,b,c)==(h,f,1);note('해시 독립 계산·초깃값 검증',line)
    elif n=='02':
        e=build('med3_attack.c',r'''int main(void){adv=0;for(int k=0;k<10;k++){int n=2+k*7,a[100],b[100];srand(k+42);for(int i=0;i<n;i++)a[i]=b[i]=rand()%((k+1)*3);count=0;sort(a,0,n-1);long long c=count;qsort(b,n,sizeof(int),qcmp);for(int i=0;i<n;i++)assert(a[i]==b[i]);printf("n=%d comparisons=%lld\n",n,c);}}''')
        for l in run(e).splitlines():note('소형 정렬·중복 키 qsort 대조',l)
    elif n=='02b':
        e=build('introsort_reference.c',r'''static int ref(const void*a,const void*b){int x=*(const int*)a,y=*(const int*)b;return(x>y)-(x<y);}static int desc(int a,int b){calls++;return(b>a)-(b<a);}int main(void){static int a[N],b[N];for(int k=0;k<10;k++){int n=k==0?0:k==1?1:N;adv=0;srand(123+k);for(int i=0;i<n;i++){int x=k==2?i:k==3?n-i:k==4?7:k==5?i%2:k==6?(i<n/2?i:n-i):k==7?rand()%9:k==8?(i%2?2147483647:-2147483647-1):rand();a[i]=b[i]=x;}calls=0;introSort(a,n,k==9?desc:cmp);qsort(b,n,sizeof(int),ref);for(int i=0;i<n;i++)assert(a[i]==b[k==9?n-1-i:i]);assert(n<2||calls<=4*n*log2(n));printf("case=%d n=%d comparisons=%lld\n",k,n,calls);}}''')
        for l in run(e).splitlines():note('비교자·다중집합·경계',l)
    elif n=='03':
        d=ns('coin_check.py',"if __name__"); e=build('coin_answer.c',r'''#include <inttypes.h>
int main(void){int n;while(scanf("%d",&n)==1){int64_t c[50];for(int i=0;i<n;i++)assert(scanf("%"SCNd64,&c[i])==1);printf("%lld\n",(long long)smallest(c,n));}}''')
        for seed in range(10):
            r=random.Random(seed);cs=[[1]+r.sample(range(2,100),r.randrange(1,12)) for _ in range(100)];inp=''.join(str(len(c))+' '+' '.join(map(str,sorted(c,reverse=True)))+'\n' for c in cs);a=[d['pearson'](c) for c in cs];assert a==[d['dp'](c) for c in cs];assert list(map(int,run(e,inp=inp).split()))==[x if x!=None else -1 for x in a];note('C/Python Pearson/DP 대조',f'seed={seed}, 100 systems')
    elif n=='04':
        A=[(0,20),(30,50),(60,80),(90,110),(10,40),(11,39),(12,38),(40,70),(70,100),(71,101),(72,102)]
        for seed in range(10):
            r=random.Random(seed);coords=sorted({x for ab in A for x in ab});m=dict(zip(coords,sorted(r.sample(range(1000),len(coords)))));a=[(m[x],m[y]) for x,y in A];r.shuffle(a);B=[sum(1<<j for j,(c,d) in enumerate(a) if i!=j and s<d and c<t) for i,(s,t) in enumerate(a)]
            @F.lru_cache(None)
            def rec(mask):
                if not mask:return {0}
                v=[i for i in range(len(a)) if mask>>i&1];k=min((mask&B[i]).bit_count() for i in v);return {1+x for i in v if (mask&B[i]).bit_count()==k for x in rec(mask&~((1<<i)|B[i]))}
            opt=max(mask.bit_count() for mask in range(1<<len(a)) if all(not(mask>>i&1) or not(mask&B[i]) for i in range(len(a))));g=rec((1<<len(a))-1);assert opt==4 and g=={3};note('동률 전수·순서 및 시각 변환',f'{a} optimal={opt} greedy={g}')
    elif n=='05':
        e=build('factory.c',r'''int main(void){C[0]=1;for(int n=1;n<=MAX;n++)for(int k=0;k<n;k++)C[n]+=C[k]*C[n-1-k];for(int seed=1;seed<=10;seed++){state=seed;int hist[512]={0},n=seed%2+3,shapes=0;double chi=0;for(int i=0;i<20000;i++){Node*t=gen(n);assert(size(t)==n);hist[shape(t)]++;release(t);}double exp=20000.0/C[n];for(int i=0;i<512;i++)if(hist[i]){shapes++;double d=hist[i]-exp;chi+=d*d/exp;}assert(shapes==C[n]);int a[100]={0};a[seed*3]=42;assert(ddmin(a,100,badarr)==1&&a[0]==42);Node*t=node(10,node(5,node(2,0,0),node(10+seed,0,0)),node(30,0,0));assert(badtree(t));t=shrink(t,badtree);assert(badtree(t)&&size(t)==3&&!prune(&t,&t,badtree));release(t);printf("seed=%d n=%d shapes=%d chi2=%.3f minimal=array1/tree3\n",seed,n,shapes,chi);}}''')
        for l in run(e).splitlines():note('균등 표본·1-minimal 축소',l+'; chi2는 기술통계')
    elif n in ('06','06b'):
        for k in range(1,11):
            v=[bounded(k,j) for j in range(1,k+1)];assert v[-1]==cat(k) and v[0]==1 and v==sorted(v)
            if k<=8:
                h=C.Counter(stack(a) for a in I.permutations(range(1,k+1)));assert v==[sum(h[t] for t in range(1,j+1)) for j in range(1,k+1)]
            if n=='06' and k<=7:assert all((stack(a)!=None)==(not any(a[z]<a[x]<a[y] for x,y,z in I.combinations(range(k),3))) for a in I.permutations(range(1,k+1)))
            note('경로 DP·카탈란'+('·순열 전수' if k<=8 else ''),f'N={k}, '+str(v if n=='06b' else v[-1]))
    elif n=='07':
        e=build('josephus.c',r'''int main(void){for(int k=1;k<=10;k++)for(uint64_t n=1;n<=1000;n++)printf("%d %llu %llu\n",k,(unsigned long long)n,(unsigned long long)j(n,k));}''');g=C.defaultdict(list)
        for l in run(e).splitlines():k,a,b=map(int,l.split());g[k].append((a,b))
        for k,arr in g.items():
            q=0
            for a,b in arr:q=(q+k)%a;assert q==b
            for a in (1,2,7,31,99):
                x=list(range(a));i=0
                while len(x)>1:i=(i+k-1)%len(x);x.pop(i)
                assert x[0]==arr[a-1][1]
            note('축소식/O(N)/제거 시뮬레이션',f'K={k}, 1000 cases + 5 direct')
    elif n=='08':
        sort=ns('exact_average.py','for n in range(1,9):')['sort'];a=[Fraction(0)]
        for k in range(1,11):
            a.append(k-1+2*sum(a[:k])/k);b=2*(k+1)*sum(Fraction(1,i) for i in range(1,k+1))-4*k;assert a[k]==b
            if k<=8:assert Fraction(sum(sort(list(x),0,k-1) for x in I.permutations(range(k))),math.factorial(k))==b
            note('정확한 평균·점화식'+('·전수' if k<=8 else ''),f'N={k}, mean={b}')
    elif n=='09':
        e=build('heap_compare.c',r'''int main(void){for(int k=0;k<10;k++){int n=k<3?1000000:100000;srand(100+k);for(int i=1;i<=n;i++)a[i]=i;if(k==1)for(int i=1;i<=n;i++)a[i]=n+1-i;else if(k>1)for(int i=n;i>1;i--)sw(a+i,a+1+rand()%i);long long c[2];for(int mode=0;mode<2;mode++){ct=0;if(mode){for(int i=1;i<=n;i++)b[i]=a[i];for(int i=n/2;i>=1;i--)down(i,n);}else for(int i=1;i<=n;i++){b[i]=a[i];int j=i;while(j>1&&gt(b[j],b[j/2])){sw(b+j,b+j/2);j/=2;}}c[mode]=ct;for(int i=2;i<=n;i++)assert(b[i/2]>=b[i]);static unsigned char seen[N+1];for(int i=1;i<=n;i++)seen[i]=0;for(int i=1;i<=n;i++){assert(b[i]>=1&&b[i]<=n&&!seen[b[i]]);seen[b[i]]=1;}}assert(c[1]<2LL*n);printf("case=%d n=%d insert=%lld build=%lld\n",k,n,c[0],c[1]);}}''')
        for l in run(e).splitlines():note('동일 입력·힙 성질·다중집합',l)
    elif n=='10':
        d=ns('tallest_avl.py','for k in range(1,11):');h,shape,label,bfs,insert=[d[x] for x in ('h','shape','label','bfs','insert')]
        def chk(t,lo,hi):
            if not t:return 0
            assert lo<t.x<hi;l=chk(t.l,lo,t.x);r=chk(t.r,t.x,hi);assert abs(l-r)<=1;return max(l,r)+1
        m=[0,1]
        for k in range(1,11):
            if k>1:m.append(1+m[-1]+m[-2])
            t=shape(k);label(t);a=bfs(t);s=None;d['rot']=0
            for x in a:s=insert(s,x);chk(s,-1,10**9);assert d['rot']==0
            assert h(s)==k and len(a)==m[k];note('최소 AVL·매 삽입 균형',f'h={k}, nodes={len(a)}, rotations=0')
    elif n=='11':
        rows={int(a):int(b) for a,b in (l.split() for l in run(build('nqueen_count.c')).splitlines() if l[0].isdigit())}
        def dfs(k,row,c,l,r):
            if row==k:return 1
            return sum(dfs(k,row+1,c|{x},l|{row+x},r|{row-x}) for x in range(k) if x not in c and row+x not in l and row-x not in r)
        for k in range(1,11):
            a=dfs(k,0,set(),set(),set());assert a==rows[k];note('비트마스크/집합 백트래킹',f'N={k}, solutions={a}')
    elif n=='11b':
        e=build('subset_analysis.c',r'''int main(void){int n,t;while(scanf("%d%d",&n,&t)==2){init(n,t);Count c=exact(0,0);printf("%"PRIu64" %"PRIu64"\n",c.calls,c.sol);}}''');cases=[(4,5),(10,20),(20,60),(25,100),(30,150),(30,200),(36,250),(40,300),(50,500),(60,800)]
        out=run(e,inp=''.join(f'{a} {b}\n' for a,b in cases)).splitlines()
        for (k,t),l in zip(cases,out):
            d=[C.Counter() for _ in range(k+1)];d[0][0]=1;c=s=0
            for last in range(k+1):
                for x,v in d[last].items():
                    c+=v
                    if x==t:s+=v;continue
                    if x+sum(range(last+1,k+1))<t:continue
                    for j in range(last+1,min(k,t-x)+1):d[j][x+j]+=v
            assert(c,s)==tuple(map(int,l.split()));note('전방 DP/메모이제이션',f'N={k}, target={t}, calls={c}, solutions={s}')
    elif n=='12':
        src=W/'probe_seed.c';src.write_text((p/'gpt_experiment/solution/probe_count.c').read_text().replace('int main(void){','int main(int argc,char**argv){seed=argc>1?strtoul(argv[1],0,10):42;').replace('if(k<2)assert(fabs((double)s/n-f)<.05);',''));e=W/'probe_seed';S.run(['gcc','-O2',src,'-o',e,'-lm'],check=True);v=[]
        for seed in range(1,11):
            lines=run(e,seed).splitlines();a=[float(l.split()[2]) for l in lines];v.append(a);assert len(a)==4 and all(x>=1 for x in a);note('적재율 4종·독립 시드',f'seed={seed}: '+' | '.join(lines))
        avg=list(map(statistics.mean,zip(*v)));assert abs(avg[0]-1.5)<.05 and abs(avg[1]-(1+1/.3)/2)<.05
    elif n=='12b':
        stats=ns('probe_exact.py','for m in (100000,100003):')['stats']
        for seed in range(10):
            m=11+seed;keys=random.Random(seed).sample(range(2**32),9*m//10);s,f,u=stats(m,keys);a=[None]*m
            for x in keys:
                j=x%m
                while a[j]!=None:j=(j+1)%m
                a[j]=x
            def count(x,success):
                j=x%m;k=1
                while a[j]!=None and (not success or a[j]!=x):j=(j+1)%m;k+=1
                return k
            q,r=divmod(2**32,m);weights=[q+(i<r)-sum(x%m==i for x in keys) for i in range(m)];ss=sum(count(x,True) for x in keys)/len(keys);ff=sum(weights[i]*count(i,False) for i in range(m))/(2**32-len(keys));uu=sum(count(i,False) for i in range(m))/m;assert all(abs(x-y)<1e-9 for x,y in zip((s,f,u),(ss,ff,uu)));note('군집 스캔/직접 탐사 대조',f'm={m}, hit={s:.8f}, miss={f:.8f}, uniform={u:.8f}')
    elif n=='13':
        goal=(1,2,3,4,5,6,7,8,0);d={goal:0};q=C.deque([goal]);adj=[[j for j in range(9) if abs(i//3-j//3)+abs(i%3-j%3)==1] for i in range(9)]
        while q:
            a=q.popleft();z=a.index(0)
            for j in adj[z]:
                b=list(a);b[z],b[j]=b[j],b[z];b=tuple(b)
                if b not in d:d[b]=d[a]+1;q.append(b)
        expected=C.Counter(d.values());assert len(d)==181440 and max(expected)==31
        src=W/'puzzle.c';src.write_text('#include <stdlib.h>\n'+(p/'gpt_experiment/solution/rank_bfs.c').read_text().replace('int main(void){','int main(int argc,char**argv){').replace('st=rank(goal),t=1','st=0,t=1').replace('for(int i=0;i<S;i++){unrank(i,a);','if(argc==10)for(int i=0;i<9;i++)goal[i]=atoi(argv[i+1]);st=rank(goal);for(int i=0;i<S;i++){unrank(i,a);'));e=W/'puzzle';S.run(['gcc','-O2',src,'-o',e],check=True)
        for seed in range(10):
            a=list(range(1,9));random.Random(seed).shuffle(a);a.append(0);out=run(e,*a);hist={int(l.split()[0]):int(l.split()[1]) for l in out.splitlines()[1:33]};assert hist==expected;note('독립 BFS 전체 히스토그램·목표 재라벨',f'goal={a}, states={sum(hist.values())}, max={max(hist)}, bytes=362880')
    elif n=='14':
        faces=['URF','UFL','ULB','UBR','DFR','DLF','DBL','DRB'];vec={'U':(0,1,0),'D':(0,-1,0),'R':(1,0,0),'L':(-1,0,0),'F':(0,0,1),'B':(0,0,-1)};pos=[tuple(sum(vec[x][j] for x in f) for j in range(3)) for f in faces]
        def rot(v,k):
            x,y,z=v;return [(-z,y,x),(x,z,-y),(y,-x,z)][k]
        axes=[1,0,2];cp=[];co=[]
        for k in range(3):
            pm=[0]*8;om=[0]*8
            for j,f in enumerate(faces):
                move=pos[j][axes[k]]==1;i=pos.index(rot(pos[j],k)) if move else j;pm[i]=j;v=rot(vec[f[0]],k) if move else vec[f[0]];om[i]=[vec[x] for x in faces[i]].index(v)
            cp.append(pm);co.append(om)
        src=(p/'gpt_experiment/solution/cube_bfs.c').read_text();m=re.search(r'cp\[3\]\[8\]=\{(.*?)\},co\[3\]\[8\]=\{(.*?)\};',src);assert sum(cp,[])==list(map(int,re.findall(r'\d+',m[1]))),(cp,m[1]);assert sum(co,[])==list(map(int,re.findall(r'\d+',m[2]))),(co,m[2])
        for seed in range(10):
            rng=random.Random(seed);perm=list(range(8));ori=[0]*8;stickers={(pos[j],vec[x]):x for j,f in enumerate(faces) for x in f}
            for k in [rng.randrange(3) for _ in range(1000)]:
                perm=[perm[cp[k][j]] for j in range(8)];ori=[(ori[cp[k][j]]+co[k][j])%3 for j in range(8)];stickers={(rot(a,k),rot(v,k)) if a[axes[k]]==1 else (a,v):color for (a,v),color in stickers.items()}
                for j,f in enumerate(faces):
                    colors=[stickers[(pos[j],vec[x])] for x in f];assert set(colors)==set(faces[perm[j]]) and colors[ori[j]]==faces[perm[j]][0]
            note('독립 3D 스티커 모델',f'seed={seed}, 1000 face turns exact')
        out=run(build('cube_bfs.c'));(W/'v3_histogram.txt').write_text(out)
    elif n=='15':
        e=build('queens_work_count.c',r'''int main(void){for(int n=5;n<=14;n++){Count a=visit((1u<<n)-1,0,0,0),b=symmetry(n,1),c=symmetry(n,2),d=symmetry(n,4);assert(a.sol==b.sol&&b.sol==c.sol&&c.sol==d.sol&&b.visits==c.visits&&c.visits==d.visits);if(n>=8)assert(b.visits*100<=a.visits*65);printf("N=%d solutions=%"PRIu64" baseline=%"PRIu64" symmetry=%"PRIu64" ratio=%.5f\n",n,a.sol,a.visits,b.visits,(double)b.visits/a.visits);}}''',('-fopenmp',))
        for l in run(e).splitlines():note('대칭·스레드 1/2/4 일치',l)
    elif n=='16':
        e=build('dijkstra_compare.c',r'''int main(void){for(int k=0;k<10;k++){int h=1+k,w=2+k,n=h*w;build(h,w,k+1);int src=k%n,dst=k==0?src:n-1;Result a=solve(n,src,dst,0,10),b=solve(n,src,dst,1,10);assert(a.complete&&b.complete&&a.d==b.d);int len=verify_path(n,src,dst,b.d,NULL);printf("grid=%dx%d src=%d dst=%d distance=%"PRIu64" len=%d stale=%"PRIu64"\n",h,w,src,dst,b.d,len,b.stale);}free(heap);}''')
        for l in run(e).splitlines():note('배열/힙/거리 레이블 증명',l)
    elif n=='17':
        e=build('line_diff.c');cases=[([],[]),([],['x']),(['x'],[]),(['Aa'],['BB']),(['','a','a'],['a','','a']),(['+','-',' '],['-','+',' ']),(['x'*255],['x'*254]),(['가','나','가'],['나','가','가'])]
        for seed in range(2):
            r=random.Random(seed);cases.append(([r.choice('abc') for _ in range(100)],[r.choice('abc') for _ in range(110)]))
        for a,b in cases:
            x=W/'old.txt';y=W/'new.txt';x.write_text(''.join(l+'\n' for l in a));y.write_text(''.join(l+'\n' for l in b));z=S.run([e,x,y],check=True,capture_output=True,text=True);rows=z.stdout.splitlines();assert [l[1:] for l in rows if l[0] in ' -']==a and [l[1:] for l in rows if l[0] in ' +']==b and sum(l[0]==' ' for l in rows)==lcs(a,b);note('양방향 복원·독립 LCS DP',f'old={len(a)}, new={len(b)}, {z.stderr.strip()}')
if __name__ == '__main__':
    import sys
    if not __debug__:
        sys.exit("Assertions required. Run without -O.")
    folders = {p.name: p for p in ROOT.glob('[0-9][0-9]*/') if (p/'gpt_experiment/solution').is_dir()}
    names = set(sys.argv[1:]) or set(folders)
    if not names or names - folders.keys():
        sys.exit(f"Check folder names: {sorted(names - folders.keys())}")
    # Replays go to stdout. Never replace the archived run.
    for name in sorted(names):
        p = folders[name]
        results[name] = []
        try:
            test()
            assert len(results[name]) == 10
        except Exception as e:
            traceback.print_exc()
            results[name].append(dict(case=len(results[name])+1, name='verification interrupted', status='FAIL', detail=repr(e)))
    total = sum(len(v) for v in results.values())
    passed = sum(x['status']=='PASS' for v in results.values() for x in v)
    print('TOTAL', total, 'PASS', passed, flush=True)
    sys.exit(int(total != passed))
