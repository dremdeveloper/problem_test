import itertools,math

def ok(p):
    s=[];want=1
    for x in p:
        s.append(x)
        while s and s[-1]==want:s.pop();want+=1
    return not s
C=[1]
for n in range(1,16):C.append(sum(C[k]*C[n-1-k] for k in range(n)))
for n in range(1,9):
    brute=sum(map(ok,itertools.permutations(range(1,n+1))));assert brute==C[n];print(n,brute)
print(15,C[15],math.comb(30,15)//16)
