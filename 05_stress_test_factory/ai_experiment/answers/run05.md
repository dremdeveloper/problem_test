스트레스 테스트에 필요한 두 기능을 하나의 C 파일로 정리했습니다.

1. `random_tree(n, vmin, vmax)`: 노드가 n개인 이진 트리를 만듭니다. 노드 수가 같은 모든 모양(카탈랑 수 C(n)개)이 정확히 같은 확률로 나옵니다.
2. `shrink_array()`, `shrink_tree()`: 반례를 찾았을 때 "같은 오류가 나는지"를 판정하는 함수를 받아, 오류가 계속 재현되는 동안 입력을 자동으로 줄여 줍니다.

---

## 1. 모든 모양이 같은 확률로 나오는 랜덤 이진 트리

### 흔히 쓰지만 균등하지 않은 방법

- **랜덤 값을 BST에 차례로 삽입하기**: 균형 잡힌 모양이 훨씬 자주 나옵니다. 노드 3개일 때 모양은 5가지이므로 각각 1/5이어야 하는데, 이 방법으로는 가운데가 루트인 균형 모양이 1/3 확률로 나옵니다.
- **왼쪽 서브트리 크기를 0..n-1 중에서 균등하게 고르고 재귀하기**: 같은 이유로 치우칩니다. 노드 3개일 때 왼쪽 크기가 1인 경우(균형 모양 하나뿐)가 1/3이 됩니다.
- **카탈랑 수 DP로 왼쪽 크기 k를 C(k)·C(n-1-k)/C(n) 확률로 고르기**: 이 방법은 정확하게 균등합니다. 다만 C(n)이 매우 빨리 커져서 n이 36 정도를 넘으면 64비트 정수에 담기지 않으므로, 큰 n에는 큰 수 연산이 필요합니다.

### 이 코드에서 쓰는 방법: 전위 순회 문자열과 사이클 보조정리

노드가 n개인 이진 트리를 전위 순회로 적으면서 빈 자식 자리(NULL)를 `#`로 적으면, "노드" n개와 `#` n+1개로 된 길이 2n+1의 문자열이 됩니다. 예를 들어 루트 아래에 왼쪽 자식만 하나 있는 트리는 `노드 노드 # # #` 입니다.

노드를 +1, `#`을 -1로 보면, 올바른 트리 문자열은 "마지막 글자 직전까지 누적합이 한 번도 음수가 되지 않고, 마지막에 -1이 되는" 문자열과 정확히 일대일로 대응합니다.

여기서 사이클 보조정리(cycle lemma)를 씁니다. +1이 n개, -1이 n+1개인 아무 배열이든, 그 배열을 회전시킨 2n+1가지 중에서 위 조건을 만족하는 것이 **정확히 하나** 있습니다. 그래서 다음 순서로 만들면 됩니다.

1. +1 n개와 -1 n+1개를 피셔-예이츠 셔플로 균등하게 섞습니다.
2. 누적합이 처음으로 최솟값이 되는 위치 바로 다음부터 시작하도록 회전합니다.
3. 그 문자열을 전위 순회 순서대로 읽어 트리를 만듭니다.

트리 하나마다 그 트리로 바뀌는 배열이 정확히 2n+1개씩 있으므로(전체 배열 수 C(2n+1, n)을 2n+1로 나누면 카탈랑 수 C(n)이 됩니다), 모든 모양이 같은 확률로 나옵니다. 시간은 O(n)이고, 큰 수 연산도 필요 없습니다.

노드 값은 모양과 상관없이 `[vmin, vmax]`에서 독립적으로 뽑습니다.

---

## 2. 반례 자동 축소(shrinking)

반례 축소기는 사용자가 넘겨주는 **판정 함수**를 중심으로 움직입니다.

```c
int fails(const int *a, int n, void *ctx);   /* 배열용 */
int fails(const Node *root, void *ctx);      /* 트리용 */
```

입력이 "그 오류"를 재현하면 1, 아니면 0을 돌려주면 됩니다. 축소기는 입력을 조금씩 작게 바꿔 보고, 여전히 1이 나오면 그 변경을 받아들이고, 0이 나오면 되돌립니다. 더 이상 줄일 수 없을 때까지 반복합니다.

**배열에서 시도하는 변경**

- 구간 통째로 지우기: 길이 n, n/2, n/4, ..., 1 크기의 덩어리를 차례로 지워 봅니다(delta debugging의 ddmin과 비슷한 방식).
- 값 줄이기: 각 원소를 0으로 바꿔 보고, 음수면 부호를 바꿔 보고, 그다음 0과 현재 값 사이를 이분 탐색해서 오류가 나는 가장 작은 절댓값을 찾습니다.

**트리에서 시도하는 변경**

- 서브트리 통째로 잘라 내기(그 자리를 NULL로)
- 노드를 왼쪽 자식으로 대체하기(노드와 오른쪽 서브트리가 사라짐)
- 노드를 오른쪽 자식으로 대체하기
- 노드 값 줄이기(배열과 같은 방식)

트리는 복사하지 않고 그 자리에서 바꿨다가 실패하면 되돌리는 방식이라 메모리를 거의 더 쓰지 않습니다. 순회와 해제는 모두 명시적 스택으로 구현해서, 한쪽으로 길게 늘어진 트리에서도 재귀 깊이 때문에 터지지 않습니다.

### 판정 함수를 짤 때 꼭 지켜야 할 것

1. **"같은 오류"를 구체적으로 판정하세요.** 단순히 "정답과 다르면 1"로 짜면, 줄이는 도중에 원래와 다른 버그로 넘어가 버릴 수 있습니다. 예를 들어 원래 반례가 "답이 1 작게 나오는" 경우였다면 `fast == brute - 1`처럼 증상까지 맞춰 판정하면 같은 오류를 유지한 채 줄어듭니다.
2. **문제 조건을 벗어난 입력에는 0을 돌려주세요.** 축소기는 빈 배열, 빈 트리, 0이나 음수 값도 시도합니다. 문제에서 n ≥ 1, 값은 1 이상, 값이 서로 달라야 함, BST여야 함 같은 조건이 있다면 판정 함수 맨 앞에서 그런 입력은 "실패 아님"(0)으로 거르세요. 그래야 줄어든 반례가 실제로 유효한 입력으로 남습니다.
3. **결정적이어야 합니다.** 같은 입력에 대해 항상 같은 결과가 나와야 합니다. 테스트 대상 코드 안에서 난수를 쓴다면 시드를 고정하세요.
4. **입력을 수정하면 안 됩니다.** 정렬처럼 입력을 바꾸는 코드를 테스트한다면 판정 함수 안에서 복사본을 만들어 넘기세요.
5. **크래시(세그폴트 등)를 잡으려면 자식 프로세스에서 돌리세요.** 같은 프로세스에서 터지면 축소기도 같이 죽습니다. 리눅스라면 아래처럼 `fork()`로 감싸서 "같은 시그널로 죽었는지"를 판정하면 됩니다.

```c
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

static int crashes_same_way(const int *a, int n, void *ctx)
{
    (void)ctx;
    pid_t pid = fork();
    if (pid == 0) {           /* 자식: 테스트 대상 실행 */
        solve(a, n);          /* 테스트할 함수 */
        _exit(0);
    }
    int st;
    waitpid(pid, &st, 0);
    return WIFSIGNALED(st) && WTERMSIG(st) == SIGSEGV;
}
```

---

## 전체 코드

`gcc -O2 -Wall -o stress stress_kit.c`로 빌드합니다. `main`에는 버그가 있는 함수 두 개(최대 부분합, BST 판정)에 대해 반례를 찾고 줄이는 예시를 넣어 두었습니다. 실제로 쓰실 때는 `main` 아래의 예시 부분만 바꾸시면 됩니다.

```c
/* stress_kit.c
 *  1) random_tree()  : 노드 n개짜리 이진 트리를 모든 모양이 같은 확률로 생성
 *  2) shrink_array() : 정수 배열 반례를 같은 오류가 유지되는 한 작게 줄임
 *     shrink_tree()  : 이진 트리 반례를 같은 오류가 유지되는 한 작게 줄임
 *
 *  빌드: gcc -O2 -Wall -o stress stress_kit.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <limits.h>

/* ======================= 공통 도우미 ======================= */

static void *xmalloc(size_t sz)
{
    void *p = malloc(sz ? sz : 1);
    if (!p) { perror("malloc"); exit(1); }
    return p;
}

/* 포인터를 담는 가변 크기 스택 (재귀 대신 사용) */
typedef struct {
    void **data;
    size_t size, cap;
} PtrStack;

static void ps_push(PtrStack *s, void *p)
{
    if (s->size == s->cap) {
        s->cap = s->cap ? s->cap * 2 : 64;
        void **nd = realloc(s->data, s->cap * sizeof *nd);
        if (!nd) { perror("realloc"); exit(1); }
        s->data = nd;
    }
    s->data[s->size++] = p;
}

static void *ps_pop(PtrStack *s) { return s->data[--s->size]; }

/* ======================= 난수 ======================= */
/* rand()는 RAND_MAX가 32767인 환경도 있고 품질도 낮아서 splitmix64를 씁니다.
 * 시드를 고정하면 같은 반례를 다시 만들 수 있습니다. */

static uint64_t rng_state = 0x123456789ABCDEFULL;

void rng_seed(uint64_t seed) { rng_state = seed; }

static uint64_t rng_next(void)
{
    uint64_t z = (rng_state += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

/* [0, bound) 균등. 나머지 연산의 치우침을 없애기 위해 거절 샘플링 */
static uint64_t rng_below(uint64_t bound)
{
    uint64_t threshold = (0 - bound) % bound;   /* 2^64 mod bound */
    for (;;) {
        uint64_t r = rng_next();
        if (r >= threshold) return r % bound;
    }
}

/* [lo, hi] 균등 (lo <= hi) */
int rng_range(int lo, int hi)
{
    uint64_t span = (uint64_t)((int64_t)hi - (int64_t)lo) + 1;
    return (int)((int64_t)lo + (int64_t)rng_below(span));
}

void random_array(int *a, int n, int vmin, int vmax)
{
    for (int i = 0; i < n; i++) a[i] = rng_range(vmin, vmax);
}

void print_array(const int *a, int n, FILE *fp)
{
    fputc('[', fp);
    for (int i = 0; i < n; i++) fprintf(fp, i ? ", %d" : "%d", a[i]);
    fputs("]\n", fp);
}

/* ======================= 이진 트리 ======================= */

typedef struct Node {
    int val;
    struct Node *left, *right;
} Node;

static Node *new_node(int val)
{
    Node *x = xmalloc(sizeof *x);
    x->val = val;
    x->left = x->right = NULL;
    return x;
}

void free_tree(Node *root)
{
    PtrStack st = {0};
    if (root) ps_push(&st, root);
    while (st.size) {
        Node *x = ps_pop(&st);
        if (x->left)  ps_push(&st, x->left);
        if (x->right) ps_push(&st, x->right);
        free(x);
    }
    free(st.data);
}

int tree_size(const Node *root)
{
    PtrStack st = {0};
    int cnt = 0;
    if (root) ps_push(&st, (void *)root);
    while (st.size) {
        const Node *x = ps_pop(&st);
        cnt++;
        if (x->left)  ps_push(&st, x->left);
        if (x->right) ps_push(&st, x->right);
    }
    free(st.data);
    return cnt;
}

/* 전위 순회, 빈 자리는 # 으로 출력. 예: "1 2 # # 3 # #" */
void print_tree(const Node *root, FILE *fp)
{
    PtrStack st = {0};
    int first = 1;
    ps_push(&st, (void *)root);              /* NULL도 그대로 넣음 */
    while (st.size) {
        const Node *x = ps_pop(&st);
        if (!first) fputc(' ', fp);
        first = 0;
        if (!x) { fputc('#', fp); continue; }
        fprintf(fp, "%d", x->val);
        ps_push(&st, x->right);
        ps_push(&st, x->left);
    }
    fputc('\n', fp);
    free(st.data);
}

/* 노드 n개짜리 이진 트리를 모든 모양이 같은 확률(1/C(n))로 생성합니다.
 * 각 노드 값은 [vmin, vmax]에서 독립적으로 뽑습니다.
 *
 * 원리: 노드(+1) n개, 빈 자리(-1) n+1개를 균등하게 섞은 뒤,
 * 사이클 보조정리에 따라 유일하게 올바른 회전을 골라
 * 전위 순회 문자열로 읽어 트리를 만듭니다. O(n). */
Node *random_tree(int n, int vmin, int vmax)
{
    if (n <= 0) return NULL;

    int len = 2 * n + 1;
    char *seq = xmalloc((size_t)len);
    for (int i = 0; i < len; i++) seq[i] = (i < n);   /* 1 = 노드, 0 = 빈 자리 */

    /* 피셔-예이츠 셔플 */
    for (int i = len - 1; i > 0; i--) {
        int j = (int)rng_below((uint64_t)i + 1);
        char t = seq[i]; seq[i] = seq[j]; seq[j] = t;
    }

    /* 누적합이 처음으로 최솟값이 되는 지점 바로 다음이 시작점 */
    int sum = 0, minsum = INT_MAX, start = 0;
    for (int k = 0; k < len; k++) {
        sum += seq[k] ? 1 : -1;
        if (sum < minsum) { minsum = sum; start = k + 1; }
    }
    start %= len;

    /* 전위 순회 문자열을 읽어 트리 만들기.
     * 스택에는 "다음에 채울 자식 칸의 주소(Node **)"를 넣습니다. */
    Node *root = NULL;
    PtrStack st = {0};
    ps_push(&st, &root);
    for (int t = 0; t < len; t++) {
        Node **slot = ps_pop(&st);
        if (seq[(start + t) % len]) {
            Node *x = new_node(rng_range(vmin, vmax));
            *slot = x;
            ps_push(&st, &x->right);   /* 왼쪽을 먼저 채우도록 오른쪽을 먼저 넣음 */
            ps_push(&st, &x->left);
        } else {
            *slot = NULL;
        }
    }

    free(st.data);
    free(seq);
    return root;
}

/* ======================= 반례 축소 ======================= */

typedef int (*ArrayPred)(const int *a, int n, void *ctx);
typedef int (*TreePred)(const Node *root, void *ctx);
typedef int (*StillFails)(void *env);

/* *p를 바꾼 상태에서 오류가 여전한지 still_fails(env)로 확인하며
 * 값의 절댓값을 줄입니다. 호출 전후 모두 "오류가 나는 상태"입니다.
 * 값이 바뀌었으면 1을 돌려줍니다. */
static int shrink_value(int *p, StillFails still_fails, void *env)
{
    int orig = *p;
    if (orig == 0) return 0;

    /* 1) 0으로 */
    *p = 0;
    if (still_fails(env)) return 1;

    /* 2) 음수면 양수로 */
    long long cur = orig;
    if (cur < 0 && cur != INT_MIN) {
        *p = (int)-cur;
        if (still_fails(env)) cur = -cur;
    }

    /* 3) 0(오류 안 남)과 cur(오류 남) 사이를 이분 탐색 */
    long long lo = 0, hi = cur;
    while (llabs(hi - lo) > 1) {
        long long mid = lo + (hi - lo) / 2;
        *p = (int)mid;
        if (still_fails(env)) hi = mid;
        else                  lo = mid;
    }
    *p = (int)hi;
    return hi != orig;
}

/* ---------- 배열 ---------- */

struct ArrEnv { int *a; int *n; ArrayPred fails; void *ctx; };

static int arr_still_fails(void *e)
{
    struct ArrEnv *v = e;
    return v->fails(v->a, *v->n, v->ctx);
}

/* a[0..n)이 fails에서 1이 나오는 반례일 때, 오류가 유지되는 한 작게 줄입니다.
 * a를 그 자리에서 고치고 새 길이를 돌려줍니다. */
int shrink_array(int *a, int n, ArrayPred fails, void *ctx)
{
    if (!fails(a, n, ctx)) {
        fprintf(stderr, "shrink_array: 처음 입력에서 오류가 재현되지 않습니다\n");
        return n;
    }

    int *tmp = xmalloc(sizeof(int) * (size_t)n);
    struct ArrEnv env = { a, &n, fails, ctx };
    int changed = 1;

    while (changed) {
        changed = 0;

        /* 1) 구간 삭제: 큰 덩어리부터 작은 덩어리 순서로 */
        for (int chunk = n; chunk >= 1; chunk /= 2) {
            int i = 0;
            while (i < n) {
                int len = (chunk < n - i) ? chunk : n - i;
                memcpy(tmp, a, sizeof(int) * (size_t)i);
                memcpy(tmp + i, a + i + len, sizeof(int) * (size_t)(n - i - len));
                if (fails(tmp, n - len, ctx)) {
                    memcpy(a, tmp, sizeof(int) * (size_t)(n - len));
                    n -= len;
                    changed = 1;          /* i는 그대로: 당겨진 다음 구간을 시도 */
                } else {
                    i += len;
                }
            }
        }

        /* 2) 값 줄이기 */
        for (int i = 0; i < n; i++)
            if (shrink_value(&a[i], arr_still_fails, &env)) changed = 1;
    }

    free(tmp);
    return n;
}

/* ---------- 트리 ---------- */

struct TreeEnv { Node **rootp; TreePred fails; void *ctx; };

static int tree_still_fails(void *e)
{
    struct TreeEnv *v = e;
    return v->fails(*v->rootp, v->ctx);
}

/* 비어 있지 않은 노드를 가리키는 "칸"(루트 변수 또는 부모의 left/right)의
 * 주소를 전위 순서로 모읍니다. */
static void collect_slots(Node **rootp, PtrStack *out)
{
    PtrStack st = {0};
    out->size = 0;
    if (*rootp) ps_push(&st, rootp);
    while (st.size) {
        Node **slot = ps_pop(&st);
        Node *x = *slot;
        ps_push(out, slot);
        if (x->right) ps_push(&st, &x->right);
        if (x->left)  ps_push(&st, &x->left);
    }
    free(st.data);
}

/* *rootp가 fails에서 1이 나오는 반례일 때, 오류가 유지되는 한 작게 줄입니다.
 * 트리를 그 자리에서 고칩니다(루트가 바뀔 수 있어 Node **를 받음). */
void shrink_tree(Node **rootp, TreePred fails, void *ctx)
{
    if (!fails(*rootp, ctx)) {
        fprintf(stderr, "shrink_tree: 처음 입력에서 오류가 재현되지 않습니다\n");
        return;
    }

    PtrStack slots = {0};
    struct TreeEnv env = { rootp, fails, ctx };
    int changed = 1;

    while (changed) {
        changed = 0;

        /* 1) 모양 줄이기 */
        collect_slots(rootp, &slots);
        size_t i = 0;
        while (i < slots.size) {
            Node **slot = slots.data[i];
            Node *x = *slot;

            /* (a) 서브트리 통째로 잘라 내기 */
            *slot = NULL;
            if (fails(*rootp, ctx)) {
                free_tree(x);
                changed = 1;
                collect_slots(rootp, &slots);   /* i 앞쪽 칸은 그대로 유효 */
                continue;
            }

            /* (b) x를 왼쪽 자식으로 대체 */
            if (x->left) {
                *slot = x->left;
                if (fails(*rootp, ctx)) {
                    x->left = NULL;
                    free_tree(x);               /* x와 오른쪽 서브트리 삭제 */
                    changed = 1;
                    collect_slots(rootp, &slots);
                    continue;
                }
            }

            /* (c) x를 오른쪽 자식으로 대체 */
            if (x->right) {
                *slot = x->right;
                if (fails(*rootp, ctx)) {
                    x->right = NULL;
                    free_tree(x);               /* x와 왼쪽 서브트리 삭제 */
                    changed = 1;
                    collect_slots(rootp, &slots);
                    continue;
                }
            }

            *slot = x;                          /* 원래대로 되돌림 */
            i++;
        }

        /* 2) 값 줄이기 */
        collect_slots(rootp, &slots);
        for (size_t k = 0; k < slots.size; k++) {
            Node *x = *(Node **)slots.data[k];
            if (shrink_value(&x->val, tree_still_fails, &env)) changed = 1;
        }
    }

    free(slots.data);
}

/* ======================= 사용 예시 ======================= */

/* --- 배열 예시: 최대 부분 배열 합 --- */

/* 정답(브루트포스) */
static long long max_sub_brute(const int *a, int n)
{
    long long best = LLONG_MIN;
    for (int i = 0; i < n; i++) {
        long long s = 0;
        for (int j = i; j < n; j++) {
            s += a[j];
            if (s > best) best = s;
        }
    }
    return best;
}

/* 테스트 대상(버그: 원소가 전부 음수면 0을 돌려줌) */
static long long max_sub_fast(const int *a, int n)
{
    long long best = 0, cur = 0;
    for (int i = 0; i < n; i++) {
        cur = (cur + a[i] > 0) ? cur + a[i] : 0;
        if (cur > best) best = cur;
    }
    return best;
}

static int array_fails(const int *a, int n, void *ctx)
{
    (void)ctx;
    if (n < 1) return 0;                 /* 문제 조건(n >= 1) 밖이면 실패 아님 */
    return max_sub_fast(a, n) != max_sub_brute(a, n);
}

/* --- 트리 예시: BST 판정 --- */

/* 테스트 대상(버그: 부모-자식만 비교하고 조상과는 비교하지 않음) */
static int is_bst_wrong(const Node *x)
{
    if (!x) return 1;
    if (x->left  && x->left->val  >= x->val) return 0;
    if (x->right && x->right->val <= x->val) return 0;
    return is_bst_wrong(x->left) && is_bst_wrong(x->right);
}

/* 정답 */
static int is_bst_ok(const Node *x, long long lo, long long hi)
{
    if (!x) return 1;
    if (x->val <= lo || x->val >= hi) return 0;
    return is_bst_ok(x->left, lo, x->val) && is_bst_ok(x->right, x->val, hi);
}

static int tree_fails(const Node *root, void *ctx)
{
    (void)ctx;
    return is_bst_wrong(root) != is_bst_ok(root, LLONG_MIN, LLONG_MAX);
}

#define MAXN 12

int main(void)
{
    uint64_t seed = 20261211;
    rng_seed(seed);
    printf("seed = %llu\n", (unsigned long long)seed);

    /* 배열 스트레스 테스트 */
    int a[MAXN];
    for (long iter = 1; iter <= 1000000; iter++) {
        int n = rng_range(1, MAXN);
        random_array(a, n, -50, 50);
        if (array_fails(a, n, NULL)) {
            printf("[배열] %ld번째 시도에서 반례: ", iter);
            print_array(a, n, stdout);
            n = shrink_array(a, n, array_fails, NULL);
            printf("[배열] 줄인 반례: ");
            print_array(a, n, stdout);
            break;
        }
    }

    /* 트리 스트레스 테스트 */
    for (long iter = 1; iter <= 1000000; iter++) {
        int n = rng_range(1, 8);
        Node *t = random_tree(n, 0, 9);
        if (tree_fails(t, NULL)) {
            printf("[트리] %ld번째 시도에서 반례 (노드 %d개): ", iter, tree_size(t));
            print_tree(t, stdout);
            shrink_tree(&t, tree_fails, NULL);
            printf("[트리] 줄인 반례 (노드 %d개): ", tree_size(t));
            print_tree(t, stdout);
            free_tree(t);
            break;
        }
        free_tree(t);
    }
    return 0;
}
```

예시를 돌리면 배열 쪽은 `[-1]`처럼 원소 하나짜리 음수 배열로 줄어들고, 트리 쪽은 노드 3개짜리 반례로 줄어듭니다. 예를 들어 `1 0 # 1 # # #`(루트 1, 왼쪽 자식 0, 그 오른쪽 자식 1)처럼 "부모와 자식끼리는 맞지만 조상과 비교하면 BST가 아닌" 가장 작은 모양이 나옵니다. 정확히 어떤 모양이 나오는지는 시드와 처음 찾은 반례에 따라 달라집니다.

---

## 균등한지 직접 확인하는 방법

`random_tree(3, 0, 0)`을 100만 번 만들고 `print_tree`로 찍은 문자열(값이 모두 0이라 모양만 남습니다)별로 개수를 세 보시면, 5가지 모양이 각각 20% 근처로 나와야 합니다. n = 4면 14가지가 각각 약 7.1%입니다. BST 삽입 방식으로 같은 실험을 해 보면 균형 모양이 확연히 많이 나와서 차이가 바로 보입니다.

## 알아 두실 점

- **축소 결과는 "더 줄일 수 없는 국소 최소"입니다.** 전역적으로 가장 작은 반례라는 보장은 없지만, 실제로는 손으로 디버깅하기 충분한 크기까지 줄어듭니다.
- **판정 함수 호출 횟수는 최악의 경우 입력 크기의 제곱 정도입니다.** 반례가 수천 개 원소 수준이면 금방 끝나지만, 판정 한 번이 무겁다면 처음부터 작은 N으로 스트레스 테스트를 돌리는 편이 낫습니다. 작은 입력에서 먼저 반례를 찾는 것이 스트레스 테스트의 기본이기도 합니다.
- **시드를 출력해 두세요.** 예시처럼 시드를 찍어 두면 같은 반례를 언제든 다시 만들 수 있습니다.
- **트리 축소는 "노드 하나만 빼고 두 자식을 모두 살리는" 변경은 하지 않습니다.** 자식이 둘인 노드를 지우면 두 서브트리를 어디에 붙일지가 문제마다 다르기 때문입니다. 필요하면 `shrink_tree`의 (a)~(c) 뒤에 "오른쪽 서브트리를 왼쪽 서브트리의 가장 오른쪽 끝에 붙이기" 같은 변경을 같은 방식(바꿔 보고, 실패가 유지되면 채택, 아니면 되돌리기)으로 추가하시면 됩니다.
