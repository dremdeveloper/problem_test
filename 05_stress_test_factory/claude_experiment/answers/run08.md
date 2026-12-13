두 기능을 하나의 C 파일로 정리했습니다. 먼저 어떻게 동작하는지 짧게 설명하고, 이어서 전체 코드와 사용 예를 붙입니다.

## 1. 모든 모양이 같은 확률로 나오는 무작위 이진 트리

### 흔히 쓰는 방법이 균등하지 않은 이유

- **무작위 값을 BST에 차례로 삽입하는 방법**: 균형 잡힌 모양이 훨씬 자주 나옵니다. 노드 3개일 때 모양은 5가지인데, 삽입 순서 6가지(3!) 중 2가지가 같은 "가운데 루트" 모양을 만듭니다. 그래서 그 모양만 확률이 2/6이고 나머지는 1/6입니다.
- **"왼쪽 서브트리 크기를 0..n-1 중 균등하게 고르는" 재귀**: 이것도 균등하지 않습니다. 균등하게 하려면 왼쪽 크기 k를 `C(k)·C(n-1-k) / C(n)` 확률(C는 카탈란 수)로 골라야 하는데, 카탈란 수는 n이 35를 조금 넘으면 64비트 정수를 넘어서므로 큰 N에서는 정확하게 계산하기 어렵습니다.

### 여기서 쓴 방법: 순환 보조정리(cycle lemma)

노드가 n개인 이진 트리는 "내부 노드 n개 + 빈 자리(NULL) n+1개"를 전위 순회한 기호열과 1:1로 대응합니다. 예를 들어 노드 1개짜리 트리는 `노드, NULL, NULL`입니다.

1. 기호 `1`(노드) n개와 `0`(NULL) n+1개를 Fisher-Yates로 균등하게 섞습니다.
2. `1`을 +1, `0`을 -1로 보고 누적합을 구하면 전체 합은 -1입니다. 순환 보조정리에 따르면 이런 수열의 회전 2n+1가지 가운데 **정확히 하나**만 올바른 전위 순회열이 됩니다. 그 회전은 "누적합이 처음으로 최솟값에 닿은 위치 바로 다음"에서 시작하는 회전입니다.
3. 따라서 각 트리 모양에 정확히 2n+1개의 섞인 수열이 대응하므로, 모든 모양이 정확히 같은 확률로 나옵니다. 근사가 아니라 정확한 균등 분포이고 시간은 O(N)입니다.
4. 고른 전위 순회열을 명시적 스택으로 읽어 트리를 만듭니다. 재귀를 쓰지 않으므로 N이 커도 스택이 넘치지 않습니다.

난수는 `rand()` 대신 splitmix64를 쓰고, 범위 난수는 나머지 연산으로 생기는 치우침(modulo bias)을 없애는 방식으로 뽑습니다.

## 2. 반례를 자동으로 줄이기(shrinking)

사용자가 "이 입력에서 같은 오류가 나는가?"를 판정하는 함수(predicate)를 넘기면, 그 판정이 계속 참인 범위 안에서 입력을 탐욕적으로 줄여 나갑니다.

- **정수 배열**: delta debugging(ddmin)과 비슷하게 길이 n/2, n/4, ..., 1짜리 구간을 지워 봅니다. 더 지울 수 없게 되면 각 원소 값을 0 쪽으로 이분 탐색하듯 줄여 봅니다. 하나라도 줄었으면 처음부터 다시 반복합니다.
- **이진 트리**: 전위 순서로 각 노드에 대해 (1) 그 서브트리를 통째로 지우기, (2) 그 노드 자리를 왼쪽 자식 서브트리로 바꾸기, (3) 오른쪽 자식 서브트리로 바꾸기를 시도합니다. 구조를 더 줄일 수 없으면 노드 값을 0 쪽으로 줄입니다.

**"같은 오류"를 판정하는 법**이 중요합니다. 판정 함수가 단순히 "뭔가 틀리다"만 보면 줄이는 도중에 다른 버그로 미끄러질 수 있습니다. 가능하면 증상까지 확인하세요. 예를 들어 "정답보다 작게 나온다", "SIGSEGV로 죽는다", "시간 초과가 난다"처럼 구체적으로 비교하는 것이 좋습니다. 크래시나 무한 루프는 같은 프로세스에서 잡을 수 없으므로 `fork()`로 자식 프로세스에서 돌리는 `run_isolated()` 도우미도 넣었습니다(POSIX 전용).

## 3. 전체 코드

```c
/* stress_tools.c
 *  - random_tree(): 노드 수 n인 이진 트리를 모든 모양이 같은 확률로 생성
 *  - shrink_array(), shrink_tree(): 실패를 재현하는 더 작은 입력으로 자동 축소
 *  - run_isolated(): 크래시/타임아웃을 잡기 위한 fork 기반 실행 (POSIX)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>

/* ================= 난수 (splitmix64) ================= */
static uint64_t rng_state = 0x123456789ABCDEFULL;

void rng_seed(uint64_t seed) { rng_state = seed; }

static uint64_t rng_next(void)
{
    uint64_t z = (rng_state += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

/* [0, bound) 균등. 나머지 연산의 치우침을 거부 샘플링으로 제거 */
static uint64_t rng_below(uint64_t bound)
{
    uint64_t threshold = (0 - bound) % bound; /* 2^64 mod bound */
    for (;;) {
        uint64_t r = rng_next();
        if (r >= threshold)
            return r % bound;
    }
}

/* [lo, hi] 균등 */
int rng_range(int lo, int hi)
{
    return (int)((int64_t)lo + (int64_t)rng_below((uint64_t)((int64_t)hi - lo + 1)));
}

static void *xmalloc(size_t size)
{
    void *p = malloc(size ? size : 1);
    if (!p) { perror("malloc"); exit(1); }
    return p;
}

/* ================= 이진 트리 기본 ================= */
typedef struct Node {
    int val;
    struct Node *left, *right;
} Node;

static Node *new_node(int val)
{
    Node *p = xmalloc(sizeof *p);
    p->val = val;
    p->left = p->right = NULL;
    return p;
}

/* 재귀 없이 해제: 왼쪽 자식이 있으면 오른쪽으로 회전시켜 펴 가며 free */
void free_tree(Node *r)
{
    while (r) {
        if (r->left) {
            Node *l = r->left;
            r->left = l->right;
            l->right = r;
            r = l;
        } else {
            Node *next = r->right;
            free(r);
            r = next;
        }
    }
}

int tree_size(const Node *r)
{
    return r ? 1 + tree_size(r->left) + tree_size(r->right) : 0;
}

/* LeetCode 형식 레벨 순서 출력: [1,2,null,3] */
void print_tree(const Node *r)
{
    int n = tree_size(r), head = 0, tail = 0;
    const Node **q;

    if (!r) { printf("[]\n"); return; }
    q = xmalloc(sizeof *q * (2 * (size_t)n + 1)); /* 노드 n개 + NULL 자리 n+1개 */
    q[tail++] = r;
    while (head < tail) {
        const Node *p = q[head++];
        if (p) {
            q[tail++] = p->left;
            q[tail++] = p->right;
        }
    }
    while (tail > 0 && q[tail - 1] == NULL) /* 끝의 null 제거 */
        tail--;
    printf("[");
    for (int i = 0; i < tail; i++) {
        if (i) printf(",");
        if (q[i]) printf("%d", q[i]->val);
        else      printf("null");
    }
    printf("]\n");
    free(q);
}

void print_array(const int *a, int n)
{
    printf("[");
    for (int i = 0; i < n; i++)
        printf(i ? ",%d" : "%d", a[i]);
    printf("] (n=%d)\n", n);
}

/* ================= 1. 균등한 무작위 이진 트리 ================= */
/* 노드 수 n, 각 노드 값은 [lo, hi]에서 균등하게.
 * 모양은 C(n)(카탈란 수)가지 모두 정확히 같은 확률로 나온다. */
Node *random_tree(int n, int lo, int hi)
{
    int len, sum, minsum, start, top;
    char *seq;
    Node ***stack; /* 아직 채우지 않은 자리(Node*의 주소)를 쌓는 스택 */
    Node *root = NULL;

    if (n <= 0)
        return NULL;

    len = 2 * n + 1;
    seq = xmalloc((size_t)len);
    for (int i = 0; i < len; i++)
        seq[i] = (i < n); /* 1 = 노드, 0 = NULL 자리 */

    /* Fisher-Yates 셔플 */
    for (int i = len - 1; i > 0; i--) {
        int j = (int)rng_below((uint64_t)i + 1);
        char t = seq[i]; seq[i] = seq[j]; seq[j] = t;
    }

    /* 순환 보조정리: 누적합(노드 +1, NULL -1)이 처음으로 최솟값에 닿은
     * 위치 바로 다음에서 시작하는 회전만이 올바른 전위 순회열이다. */
    sum = 0; minsum = 0; start = 0;
    for (int i = 0; i < len; i++) {
        sum += seq[i] ? 1 : -1;
        if (sum < minsum) {      /* 엄격한 < 로 "처음" 위치를 잡는다 */
            minsum = sum;
            start = i + 1;
        }
    }
    start %= len;

    /* 전위 순회열을 읽어 트리 구성 (재귀 없음) */
    stack = xmalloc(sizeof *stack * ((size_t)n + 1));
    top = 0;
    stack[top++] = &root;
    for (int k = 0; k < len; k++) {
        Node **slot = stack[--top];
        if (seq[(start + k) % len]) {
            Node *p = new_node(rng_range(lo, hi));
            *slot = p;
            stack[top++] = &p->right; /* 왼쪽을 먼저 채우도록 오른쪽을 먼저 push */
            stack[top++] = &p->left;
        } else {
            *slot = NULL;
        }
    }

    free(stack);
    free(seq);
    return root;
}

/* ================= 2. 반례 축소 ================= */

/* *x를 0 쪽으로 줄인다. still_fails(env)가 1이면 현재 값으로도 실패가 재현된다는 뜻.
 * 호출 시점의 값은 실패를 재현한다고 가정한다. 줄었으면 1을 돌려준다. */
static int shrink_int(int *x, int (*still_fails)(void *), void *env)
{
    long long orig = *x, sign, lo, hi;

    if (orig == 0)
        return 0;
    sign = orig < 0 ? -1 : 1;
    lo = 0;
    hi = orig * sign; /* hi: 실패가 확인된 크기 */
    while (lo < hi) {
        long long mid = lo + (hi - lo) / 2;
        *x = (int)(sign * mid);
        if (still_fails(env)) hi = mid;
        else                  lo = mid + 1;
    }
    *x = (int)(sign * hi);
    return hi != orig * sign;
}

/* ---------- 정수 배열 ---------- */
/* 같은 오류가 재현되면 1. n == 0(빈 배열)도 처리할 수 있어야 한다. */
typedef int (*ArrayPred)(const int *a, int n, void *ctx);

struct ArrEnv { int *a; int n; ArrayPred f; void *ctx; };

static int arr_still_fails(void *e)
{
    struct ArrEnv *v = e;
    return v->f(v->a, v->n, v->ctx);
}

/* a[0..n)를 제자리에서 줄이고 새 길이를 돌려준다. */
int shrink_array(int *a, int n, ArrayPred fails, void *ctx)
{
    int *tmp = xmalloc(sizeof *tmp * (size_t)(n > 0 ? n : 1));
    int changed = 1;

    while (changed) {
        changed = 0;

        /* (1) 구간 지우기: 길이 n/2, n/4, ..., 1 */
        for (int chunk = n / 2 > 0 ? n / 2 : 1; n > 0 && chunk >= 1; chunk /= 2) {
            int i = 0;
            while (i < n) {
                int len = chunk < n - i ? chunk : n - i;
                memcpy(tmp, a, sizeof *a * (size_t)i);
                memcpy(tmp + i, a + i + len, sizeof *a * (size_t)(n - i - len));
                if (fails(tmp, n - len, ctx)) {
                    memcpy(a, tmp, sizeof *a * (size_t)(n - len));
                    n -= len;
                    changed = 1;      /* 같은 i에서 다시 시도 */
                } else {
                    i += len;
                }
            }
        }

        /* (2) 값 줄이기: 각 원소를 0 쪽으로 */
        {
            struct ArrEnv env = { a, n, fails, ctx };
            for (int i = 0; i < n; i++)
                if (shrink_int(&a[i], arr_still_fails, &env))
                    changed = 1;
        }
    }
    free(tmp);
    return n;
}

/* ---------- 이진 트리 ---------- */
/* 같은 오류가 재현되면 1. 판정 함수는 트리를 바꾸면 안 되고, NULL(빈 트리)도 처리해야 한다. */
typedef int (*TreePred)(const Node *root, void *ctx);

struct TreeEnv { Node **root; TreePred f; void *ctx; };

static int tree_still_fails(void *e)
{
    struct TreeEnv *v = e;
    return v->f(*v->root, v->ctx);
}

/* 전위 순서로 "노드가 들어 있는 자리"의 주소를 모은다 */
static int collect_slots(Node **slot, Node ***out, int k)
{
    if (!*slot)
        return k;
    out[k++] = slot;
    k = collect_slots(&(*slot)->left, out, k);
    k = collect_slots(&(*slot)->right, out, k);
    return k;
}

/* root의 소유권을 넘겨받아 줄인 트리를 돌려준다. */
Node *shrink_tree(Node *root, TreePred fails, void *ctx)
{
    struct TreeEnv env = { &root, fails, ctx };
    int changed = 1;

    while (changed) {
        int n = tree_size(root);
        Node ***slots = xmalloc(sizeof *slots * (size_t)(n > 0 ? n : 1));

        changed = 0;
        collect_slots(&root, slots, 0);

        /* (1)~(3) 구조 줄이기. 성공하면 자리 목록이 무효가 되므로 바로 처음부터 다시 */
        for (int i = 0; i < n && !changed; i++) {
            Node **s = slots[i];
            Node *old = *s;

            /* (1) 서브트리 통째로 삭제 */
            *s = NULL;
            if (fails(root, ctx)) {
                free_tree(old);
                changed = 1;
                break;
            }
            /* (2) 이 노드 자리를 왼쪽 자식 서브트리로 대체 */
            if (old->left) {
                *s = old->left;
                if (fails(root, ctx)) {
                    old->left = NULL;
                    free_tree(old);      /* old와 old의 오른쪽 서브트리 해제 */
                    changed = 1;
                    break;
                }
            }
            /* (3) 오른쪽 자식 서브트리로 대체 */
            if (old->right) {
                *s = old->right;
                if (fails(root, ctx)) {
                    old->right = NULL;
                    free_tree(old);      /* old와 old의 왼쪽 서브트리 해제 */
                    changed = 1;
                    break;
                }
            }
            *s = old; /* 원상 복구 */
        }

        /* (4) 구조를 더 못 줄이면 값 줄이기 */
        if (!changed) {
            for (int i = 0; i < n; i++)
                if (shrink_int(&(*slots[i])->val, tree_still_fails, &env))
                    changed = 1;
        }
        free(slots);
    }
    return root;
}

/* ---------- 크래시/타임아웃 판정용 (POSIX) ---------- */
/* body(arg)를 자식 프로세스에서 실행한다.
 * 시그널로 죽으면 그 번호(SIGSEGV, SIGABRT, 타임아웃이면 SIGALRM), 정상 종료면 0. */
int run_isolated(void (*body)(void *), void *arg, unsigned timeout_sec)
{
    int status;
    pid_t pid;

    fflush(stdout);
    pid = fork();
    if (pid < 0) { perror("fork"); exit(1); }
    if (pid == 0) {
        alarm(timeout_sec);
        body(arg);
        _exit(0);
    }
    waitpid(pid, &status, 0);
    return WIFSIGNALED(status) ? WTERMSIG(status) : 0;
}

/* ================= 사용 예 ================= */

/* 예 1: 최대 부분 배열 합. 버그 버전은 best를 0으로 시작해서 전부 음수일 때 틀린다. */
static long long max_subarray_brute(const int *a, int n)
{
    long long best;
    if (n == 0) return 0;
    best = a[0];
    for (int i = 0; i < n; i++) {
        long long s = 0;
        for (int j = i; j < n; j++) {
            s += a[j];
            if (s > best) best = s;
        }
    }
    return best;
}

static long long max_subarray_buggy(const int *a, int n)
{
    long long best = 0, cur = 0;           /* 버그: best = a[0]이어야 함 */
    for (int i = 0; i < n; i++) {
        cur = cur + a[i] > a[i] ? cur + a[i] : a[i];
        if (cur > best) best = cur;
    }
    return best;
}

/* "같은 오류" = 버그 버전이 정답보다 크게 나온다 */
static int array_fails(const int *a, int n, void *ctx)
{
    (void)ctx;
    return max_subarray_buggy(a, n) > max_subarray_brute(a, n);
}

/* 예 2: 트리 높이. 버그 버전은 왼쪽만 내려간다. */
static int height_ok(const Node *r)
{
    int l, rr;
    if (!r) return 0;
    l = height_ok(r->left);
    rr = height_ok(r->right);
    return 1 + (l > rr ? l : rr);
}

static int height_buggy(const Node *r)
{
    return r ? 1 + height_buggy(r->left) : 0;
}

/* "같은 오류" = 버그 버전이 정답보다 작게 나온다 */
static int tree_fails(const Node *root, void *ctx)
{
    (void)ctx;
    return height_buggy(root) < height_ok(root);
}

int main(void)
{
    rng_seed(20261211);

    /* --- 배열 스트레스 테스트 --- */
    for (int iter = 0; iter < 100000; iter++) {
        int n = rng_range(0, 20);
        int *a = xmalloc(sizeof *a * (size_t)(n > 0 ? n : 1));
        for (int i = 0; i < n; i++)
            a[i] = rng_range(-100, 100);
        if (array_fails(a, n, NULL)) {
            printf("배열 반례(원본): "); print_array(a, n);
            n = shrink_array(a, n, array_fails, NULL);
            printf("배열 반례(축소): "); print_array(a, n);   /* 기대: [-1] */
            free(a);
            break;
        }
        free(a);
    }

    /* --- 트리 스트레스 테스트 --- */
    for (int iter = 0; iter < 100000; iter++) {
        Node *t = random_tree(rng_range(0, 15), -100, 100);
        if (tree_fails(t, NULL)) {
            printf("트리 반례(원본): "); print_tree(t);
            t = shrink_tree(t, tree_fails, NULL);
            printf("트리 반례(축소): "); print_tree(t);       /* 기대: [0,null,0] */
            free_tree(t);
            break;
        }
        free_tree(t);
    }
    return 0;
}
```

컴파일은 `gcc -O2 -Wall -std=c11 stress_tools.c -o stress`처럼 하면 됩니다(`fork`, `alarm` 때문에 POSIX 환경이 필요합니다. 윈도우에서는 `run_isolated`만 빼면 나머지는 그대로 씁니다).

## 4. 크래시를 "같은 오류"로 판정하는 예

```c
struct CrashArg { const int *a; int n; };

static void call_solution(void *p)
{
    struct CrashArg *c = p;
    solve(c->a, c->n);           /* 테스트 대상 함수 */
}

/* 원래 반례가 SIGSEGV였다면, 줄인 입력도 SIGSEGV일 때만 "같은 오류"로 본다 */
static int segv_fails(const int *a, int n, void *ctx)
{
    struct CrashArg c = { a, n };
    (void)ctx;
    return run_isolated(call_solution, &c, 2) == SIGSEGV;
}
```

무한 루프를 찾는 경우라면 `== SIGALRM`으로 비교하면 됩니다.

## 5. 참고할 점

- **판정 함수의 전제**: 처음 넘기는 입력은 판정 함수가 1을 돌려주는(실패하는) 입력이어야 합니다. 판정 함수는 빈 배열(n=0)과 빈 트리(NULL)도 처리할 수 있어야 하고, 입력을 수정하면 안 됩니다.
- **결정적이어야 합니다**: 판정 함수 안에서 난수를 쓰거나 전역 상태가 남아 있으면 같은 입력이 실패했다가 통과했다가 해서 축소 결과가 이상해집니다.
- **BST가 필요한 경우**: 모양만 균등하게 뽑은 뒤 중위 순회 순서로 정렬된 값을 채우면 "모양이 균등한 무작위 BST"가 됩니다.
- **축소 결과는 국소 최소입니다**: 탐욕적으로 줄이므로 "이 입력에서 원소 하나나 서브트리 하나를 더 지우면 오류가 사라진다"는 보장까지만 합니다. 전역에서 가장 작은 반례라는 보장은 아닙니다.
- **N이 아주 작을 때**: 노드 수가 8 이하처럼 작으면 무작위로 뽑기보다 모든 모양(카탈란 수 C(8) = 1430개)을 전부 돌려 보는 완전 탐색이 더 확실합니다.
- **축소 비용**: 트리 축소는 한 번 성공할 때마다 처음부터 다시 훑으므로 최악에는 판정 함수를 O(N²)번 부릅니다. 반례는 보통 작은 N에서 먼저 찾고 줄이므로 실제로는 문제가 되지 않습니다.
