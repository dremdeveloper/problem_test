"""Compare GPT artifacts with the book's test data. No network or model calls.

Run from any directory with Python 3.10+, GCC and OpenMP. --full adds N=17
and the 100,000-line diff. All generated files go into a temporary directory.
"""
import argparse
import ast
import json
import math
import re
import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parent.parent


def run(*args, data=None, output=None):
    proc = subprocess.run(args, input=data, stdout=output or subprocess.PIPE,
                          stderr=subprocess.PIPE, text=True, timeout=300)
    if proc.returncode:
        raise RuntimeError(f"{args[0]}: {proc.stdout or ''} {proc.stderr}")
    return proc.stdout or ''


def build(*sources):
    run('gcc', '-O2', '-std=c99', *sources, '-o', './test', '-lm')


def wrap(source, body):
    # Use the original functions. Only replace the demonstration entry point.
    Path('adapter.c').write_text(
        '#define main demo_main\n#include ' + json.dumps(str(source)) +
        '\n#undef main\n' + body + '\n')
    return 'adapter.c'


def check(number, full):
    d, = ROOT.glob(number + '_*')
    c, g = d/'check', d/'gpt_experiment'
    s = g/'solution'
    if number == '01':
        build(s/'fnv1a_multicollision.c')
        result = run('./test')
        assert '32768 strings, length 90' in result
        return 'GPT 자체 해시 검사 32,768개, 길이 90 (파일 형식 미검사)'
    if number == '02b':
        build(wrap(s/'introsort_reference.c', ''), c/'harness02.c')
        return run('./test').strip()
    if number in ('03', '07', '11b'):
        # 03: translate the internal "no counterexample" sentinel -1 to 0.
        adapters = {
            '03': ('coin_answer.c', r"""
int main(void) {
    int n; int64_t a[50];
    while (scanf("%d", &n)==1) {
        assert(n>=1 && n<=50);
        for(int i=0; i<n; ++i) {
            long long x; assert(scanf("%lld",&x)==1); a[i]=x;
        }
        long long r=smallest(a,n);
        printf("%lld\n", r==-1 ? 0 : r);
    }
}"""),
            '07': ('josephus.c', r"""
int main(void) {
    unsigned long long n,k;
    while(scanf("%llu%llu",&n,&k)==2)
        printf("%llu\n",(unsigned long long)j(n,k)+1);
}"""),
            '11b': ('subset_analysis.c', r"""
int main(void) {
    int n,t;
    while(scanf("%d%d",&n,&t)==2) {
        init(n,t); Count a=exact(0,0);
        printf("%d %d %"PRIu64" %"PRIu64"\n",n,t,a.calls,a.sol);
    }
}""")}
        filename, code = adapters[number]
        build(wrap(s/filename, code))
        key = number[:2]
        answers = (c/f'ans{key}.txt').read_text().splitlines()
        assert run('./test', data=(c/f'in{key}.txt').read_text()).splitlines() == answers
        return f'ans{key}.txt 전체 {len(answers)}행 일치'
    if number == '04':
        build(c/'check04.c')
        rows = (g/'check/revision_results.txt').read_text().splitlines()[:10]
        assert len(rows) == 10
        for row in rows:
            meetings = ast.literal_eval(re.search(r'\[.*\]', row)[0])
            assert len(set(meetings)) == len(meetings) == 11
            Path('meet').write_text('11\n' + ''.join(f'{a} {b}\n' for a,b in meetings))
            result = run('./test', 'meet')
            assert '최적해 4개' in result and '3 ~ 3개' in result.splitlines()[1]
        return 'check04 개정 예시 10종 모두 최적 4, 모든 동률 선택 3'
    if number == '05':
        build(c/'harness05.c', wrap(s/'factory.c', r"""
#include "tree_iface.h"
static TNode *copy_shape(Node *n) {
    if (!n) return NULL;
    TNode *r=malloc(sizeof *r); assert(r);
    r->left=copy_shape(n->l); r->right=copy_shape(n->r); return r;
}
TNode *random_tree(int n) {
    if (!C[0]) {
        C[0]=1;
        for(int i=1;i<=MAX;i++)
            for(int k=0;k<i;k++) C[i]+=C[k]*C[i-1-k];
    }
    Node *tree=gen(n); TNode *out=copy_shape(tree); release(tree); return out;
}"""), '-I', c)
        return run('./test').strip()
    if number == '06':
        build(s/'stack_sortable.c')
        pairs = [list(map(int,l.split())) for l in run('./test').splitlines()]
        assert pairs == [[n, math.comb(2*n,n)//(n+1)] for n in [*range(1,9),15]]
        return 'N=1~8, 15 카탈란 수와 일치'
    if number == '08':
        rows = run(sys.executable, s/'exact_average.py').splitlines()
        assert len(rows)==8 and rows[-1]=='8 2369/140 2369/140'
        return 'N=1~8 전수 평균과 식 일치, 마지막 값 2369/140'
    if number == '09':
        source = (s/'heap_compare.c').read_text()
        for n, expected in [(10000,19982), (100000,199978), (1000000,1999974)]:
            Path('size.c').write_text(source.replace('#define N 1000000',f'#define N {n}'))
            build('size.c')
            rows = run('./test').splitlines()
            assert int(rows[2].split()[2]) == sum(i.bit_length()-1 for i in range(1,n+1))
            assert int(rows[3].split()[2]) == expected
        return '오름차순 1만·10만·100만 삽입 비교 합과 상향식 비교 합 일치'
    if number == '10':
        build(c/'check10.c')
        keys = ast.literal_eval(re.search(r'insertion order (\[.*\])',
                                          (g/'record.md').read_text())[1])
        Path('keys').write_text(' '.join(map(str, keys)))
        return run('./test', 'keys').strip()
    if number == '12b':
        rows = run(sys.executable, s/'probe_exact.py').splitlines()
        hits = [float(l.split()[3]) for l in rows if ' multiple100 1 ' in l]
        assert hits == [45.5, 1.0]
        return '100의 배수 성공 평균 45.50 / 1.00 (실패 탐사 표본 비교 제외)'
    if number in ('13','14'):
        build(s/('rank_bfs.c' if number=='13' else 'cube_bfs.c'))
        rows = run('./test').splitlines()
        hist = [l for l in rows if re.fullmatch(r'\d+ \d+',l)]
        truth = [l for f in sorted(c.glob('ans*.txt')) for l in f.read_text().splitlines()]
        assert hist and hist == truth
        return f'거리별 상태 수 {len(hist)}행 전부 일치'
    if number == '15':
        build(wrap(s/'queens_work_count.c', r"""
int main(void) {
    int n;
    while(scanf("%d",&n)==1) {
        Count r=symmetry(n,4);
        if (n>=8 && n<=14) {
            Count b=visit((1u<<n)-1,0,0,0);
            assert(r.sol==b.sol && 100*r.visits<=65*b.visits);
        }
        printf("%d %"PRIu64" %"PRIu64"\n",n,r.sol,r.visits);
    }
}"""), '-fopenmp')
        sizes = list(range(1,15)) + ([17] if full else [])
        rows = run('./test',data=' '.join(map(str,sizes))).splitlines()
        expected = (c/'ans15.txt').read_text().splitlines()
        assert [line.rsplit(' ',1)[0] for line in rows] == [expected[i-1] for i in sizes]
        return 'N=1~14' + (', 17' if full else '') + ' 해 일치. N=8~14 방문 비율 65% 이내. 마지막 N / 해 / 방문 수 ' + rows[-1]
    if number == '16':
        # The stored GPT demo uses seed 2026. Feed its unmodified heap solver
        # the exact road weights from city16.h and emit row/column pairs.
        build(wrap(s/'dijkstra_compare.c', r"""
#include "city16.h"
static void add(int u,int v,int w) { arc(u,v,w); arc(v,u,w); }
int main(void) {
    for(int i=0;i<MAX_N;i++) head[i]=-1;
    build_standard_city(1000,add);
    Result b=solve(MAX_N,0,MAX_N-1,1,10);
    int len=verify_path(MAX_N,0,MAX_N-1,b.d,NULL);
    for(int k=len-1;k>=0;k--) printf("%d %d\n",path[k]/1000,path[k]%1000);
}"""), '-I', c)
        Path('path').write_text(run('./test'))
        build(c/'check16.c')
        return run('./test','path').strip()
    if number == '17':
        reports = []
        for n, length in [(10000,9932)] + ([(100000,99324)] if full else []):
            build(c/'make_test_files.c')
            run('./test',str(n),str(n//100),'old','new')
            build(s/'line_diff.c')
            # The helper has only one child, so gcc/check17 do not affect peak RSS.
            measure = '''
import resource
import subprocess
with open("delta", "w") as f:
    subprocess.run(["./test", "old", "new"], stdout=f, check=True, timeout=270)
print(resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss)
'''
            if sys.platform.startswith('linux'):
                kib = int(run(sys.executable, '-c', measure))
                assert 0 < kib * 1024 <= 100_000_000
                reports.append(f'{n}줄 비교기 최대 RSS {kib} KiB')
            else:
                with open('delta', 'w') as f:
                    run('./test', 'old', 'new', output=f)
            build(c/'check17.c')
            reports.append(run('./test','old','new','delta',str(length)).strip())
        return '\n'.join(reports)
    raise ValueError(number)


if __name__ == '__main__':
    import os
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--full', action='store_true')
    args = parser.parse_args()
    if not __debug__:
        parser.error('Run without -O')
    with TemporaryDirectory() as temp:
        original = Path.cwd()
        try:
            os.chdir(temp)
            for key in '01 02b 03 04 05 06 07 08 09 10 11b 12b 13 14 15 16 17'.split():
                result = check(key, args.full)
                print(f'[{key}]', '\n'.join(line.rstrip() for line in result.splitlines()), flush=True)
        finally:
            os.chdir(original)
