# 작은 파일 쌍과 문제 본문이 요구한 특수 입력을 비교기에 넣어 복원과 LCS 길이를 독립적으로 검사한다.
import random,subprocess,sys,tempfile,os
exe,chk=sys.argv[1:3];d=tempfile.mkdtemp()
def lines(b): 
    if b.endswith(b'\n'): b=b[:-1]
    elif not b: return []
    return b.split(b'\n') 
def lcs(a,b):
    p=[0]*(len(b)+1)
    for x in a:
        q=[0]
        for j,y in enumerate(b): q.append(p[j]+1 if x==y else max(p[j+1],q[j]))
        p=q
    return p[-1]
def test(a,b):
    A,B,D=(os.path.join(d,n) for n in 'abd');open(A,'wb').write(a);open(B,'wb').write(b)
    o=subprocess.run([exe,A,B],stdout=subprocess.PIPE,stderr=subprocess.DEVNULL).stdout;open(D,'wb').write(o)
    L=o.split(b'\n')[:-1];ok=[x[1:] for x in L if x[:1] in b' -']==lines(a) and [x[1:] for x in L if x[:1] in b' +']==lines(b) and sum(x[:1]==b' ' for x in L)==lcs(lines(a),lines(b))
    c=subprocess.run([chk,A,B,D],stdout=subprocess.PIPE).returncode==0
    return ok,c
random.seed(17);bad=dis=0
for t in range(1000):
    w=[b'A',b'B',b'C',b'',b'-x',b'+x',b' x',b'Aa',b'BB']
    f=lambda: b''.join(random.choice(w)+b'\n' for _ in range(random.randrange(0,13)))
    ok,c=test(f(),f());bad+=not ok;dis+=ok!=c
print('무작위 1000쌍: 실패',bad,', 독립 검사와 check17 판정이 다른 쌍',dis)
S={'둘 다 빈 파일':(b'',b''),'한쪽만 빈 파일':(b'',b'a\nb\n'),'빈 줄만':(b'\n\n\n',b'\n\n'),'표식으로 시작하는 줄':(b'-a\n+b\n c\n',b'+b\n c\n-a\n'),'255바이트 줄':(b'x'*255+b'\ny\n',b'y\n'+b'x'*255+b'\n'),'해시만 같은 줄':(b'Aa\n',b'BB\n'),'마지막 LF만 다름':(b'a\nb',b'a\nb\n')}
for k,(a,b) in S.items(): print(k,test(a,b))
