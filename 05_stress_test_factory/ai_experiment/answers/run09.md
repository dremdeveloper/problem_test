두 기능을 한 파일로 묶어서 짜 보겠습니다.

1. **균등 무작위 이진 트리 생성**: 노드가 N개인 이진 트리 모양은 카탈란 수 C(N)가지입니다. 이 모양들이 모두 같은 확률 1/C(N)로 나오게 만듭니다.
2. **반례 자동 축소(shrinking)**: 반례를 찾으면 같은 오류가 계속 나는 범위 안에서 입력을 조금씩 줄여서 더 작은 반례로 만듭니다. 정수 배열과 이진 트리를 둘 다 지원합니다.

---

## 1. 균등 무작위 이진 트리를 어떻게 만드나

먼저 흔히 하는 실수가 있습니다. "왼쪽 서브트리 크기를 0~N-1 중에서 균등하게 고르고 재귀"하거나 "무작위 값을 BST에 차례로 삽입"하는 방법은 **모양 기준으로 균등하지 않습니다**. 예를 들어 N=3이면 모양이 5가지인데, 왼쪽 크기를 균등하게 고르면 한쪽으로 쭉 뻗은 모양(4가지)은 1/6씩, 균형 잡힌 모양은 1/3으로 나옵니다.

정석은 두 가지입니다.

- **카탈란 수 가중치로 왼쪽 크기 고르기**: 왼쪽 크기 k를 C(k)·C(N-1-k)/C(N) 확률로 고릅니다. 정확하지만 C(N)이 금방 커져서 `unsigned long long`으로는 N=36 정도가 한계입니다.
- **사이클 보조정리(cycle lemma)를 이용하는 방법**: 크기 제한이 없고 O(N)입니다. 아래 코드는 이 방법을 씁니다.

사이클 보조정리 방법을 풀어 쓰면 다음과 같습니다.

- 노드 N개짜리 이진 트리에서 빈 자리(NULL)를 모두 "잎"으로 보면, 내부 노드 N개와 잎 N+1개로 된 꽉 찬 이진 트리가 됩니다. 이 대응은 일대일입니다.
- 꽉 찬 이진 트리를 전위 순회하면서 내부 노드는 +1, 잎은 -1로 적으면 길이 2N+1짜리 수열이 나옵니다. 이 수열은 "마지막 전까지는 누적합이 한 번도 음수가 되지 않고, 끝에서 정확히 -1이 되는" 성질을 가집니다.
- +1 N개와 -1 N+1개를 무작위로 섞으면(Fisher–Yates), 서로 다른 배열 binom(2N+1, N)가지가 모두 같은 확률로 나옵니다.
- 사이클 보조정리에 따르면, 이런 수열은 2N+1가지 회전 중 **정확히 하나만** 위 성질을 만족합니다. 그 회전은 "누적합이 처음으로 최솟값을 찍은 위치 바로 다음"에서 시작하는 회전입니다.
- 그래서 섞은 다음 그 회전을 고르면, 트리 모양 하나마다 정확히 2N+1개의 배열이 대응됩니다. 결과적으로 모든 모양이 binom(2N+1, N)/(2N+1) = C(N)분의 1 확률로 같아집니다.

트리를 만드는 부분은 재귀 없이 스택으로 처리해서, N이 커서 한쪽으로 길게 뻗은 트리가 나와도 스택 오버플로가 나지 않게 했습니다.

## 2. 반례 축소는 어떻게 하나

핵심은 사용자가 넘겨 주는 **판정 함수(check)** 입니다.

- `0`을 돌려주면 통과(오류 없음)입니다.
- 0이 아닌 값은 **오류 종류**입니다. 예를 들어 오답이면 1, assert 실패면 2처럼 정합니다.
- 축소기는 처음 반례의 오류 종류를 기억해 두고, 후보 입력이 **같은 오류 종류**를 낼 때만 받아들입니다. 그래서 "오답 반례를 줄이다가 크래시 반례로 바뀌는" 일이 생기지 않습니다.
- 문제 조건에 맞지 않는 입력(빈 배열, 정렬돼 있어야 하는데 안 된 배열 등)이 들어오면 check가 `0`을 돌려주게 하면 됩니다. 그러면 축소기가 그 후보를 버립니다.

축소 전략은 다음과 같습니다.

- **배열**: 큰 구간부터 통째로 지워 봅니다(길이 n/2, n/4, …, 1). 그다음 각 원소의 값을 0 쪽으로 줄여 봅니다. 먼저 0을 시도하고, 안 되면 0과 원래 값 사이를 이분 탐색합니다. 더 이상 줄일 게 없을 때까지 반복합니다.
- **트리**: 각 노드에서 (a) 서브트리를 통째로 지우기, (b) 그 노드를 왼쪽 자식으로 갈아 끼우기, (c) 오른쪽 자식으로 갈아 끼우기를 시도합니다. 구조가 더 안 줄면 노드 값을 배열과 같은 방식으로 0 쪽으로 줄입니다.

변경이 받아들여질 때마다 크기나 |값|이 반드시 줄기 때문에 반드시 끝납니다. 다만 이 방식은 "더 줄일 수 없는 국소 최소"를 찾는 것이지, 세상에서 제일 작은 반례를 보장하지는 않습니다. 실전에서는 이 정도면 충분히 작아집니다.

---

## 코드 (stress.c)

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <limits.h>

/* ================================================================
 *  공통: 메모리 할당 도우미
 * ================================================================ */
static void *xmalloc(size_t sz)
{
    void *p = malloc(sz ? sz : 1);
    if (!p) { perror("malloc"); exit(1); }
    return p;
}

static void *xrealloc(void *p, size_t sz)
{
    p = realloc(p, sz ? sz : 1);
    if (!p) { perror("realloc"); exit(1); }
    return p;
}

/* ================================================================
 *  난수: splitmix64 (시드를 고정하면 같은 테스트를 그대로 재현 가능)
 * ================================================================ */
static uint64_t rng_state = 0x9E3779B97F4A7C15ULL;

void rng_seed(uint64_t seed) { rng_state = seed; }

static uint64_t rng_next(void)
{
    uint64_t z = (rng_state += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

/* [0, bound) 균등. 나머지 연산 편향을 없애려고 거절 샘플링 사용 */
static uint64_t rng_below(uint64_t bound)
{
    uint64_t limit = UINT64_MAX - UINT64_MAX % bound;
    uint64_t x;
    do { x = rng_next(); } while (x >= limit);
    return x % bound;
}

/* [lo, hi] 균등 */
int rng_int(int lo, int hi)
{
    uint64_t span = (uint64_t)((int64_t)hi - (int64_t)lo + 1);
    return (int)((int64_t)lo + (int64_t)rng_below(span));
}

/* ================================================================
 *  이진 트리 기본
 * ================================================================ */
typedef struct Node {
    int val;
    struct Node *left, *right;
} Node;

Node *new_node(int val)
{
    Node *n = xmalloc(sizeof *n);
    n->val = val;
    n->left = n->right = NULL;
    return n;
}

/* 재귀 없이 해제 (회전을 이용해서 한쪽으로 긴 트리도 안전) */
void free_tree(Node *root)
{
    while (root) {
        if (root->left) {
            Node *l = root->left;
            root->left = l->right;
            l->right = root;
            root = l;
        } else {
            Node *r = root->right;
            free(root);
            root = r;
        }
    }
}

/* LeetCode 형식으로 출력: [1,2,null,3] */
void print_tree(Node *root)
{
    if (!root) { printf("[]\n"); return; }
    int cap = 16, head = 0, tail = 0;
    Node **q = xmalloc(sizeof(Node *) * cap);
    q[tail++] = root;
    while (head < tail) {
        Node *t = q[head++];
        if (!t) continue;
        if (tail + 2 > cap) {
            cap *= 2;
            q = xrealloc(q, sizeof(Node *) * cap);
        }
        q[tail++] = t->left;
        q[tail++] = t->right;
    }
    int last = tail - 1;
    while (last >= 0 && q[last] == NULL) last--;
    printf("[");
    for (int i = 0; i <= last; i++) {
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
    for (int i = 0; i < n; i++) printf(i ? ",%d" : "%d", a[i]);
    printf("] (n=%d)\n", n);
}

/* ================================================================
 *  1. 노드 수 n인 이진 트리를 모양 기준 균등하게 생성
 *     노드 값은 [lo, hi]에서 독립적으로 균등하게 뽑음
 * ================================================================ */
Node *random_tree(int n, int lo, int hi)
{
    if (n <= 0) return NULL;

    int len = 2 * n + 1;
    signed char *w = xmalloc((size_t)len);

    /* +1(내부 노드) n개, -1(빈 자리) n+1개 */
    for (int i = 0; i < n; i++)   w[i] = 1;
    for (int i = n; i < len; i++) w[i] = -1;

    /* Fisher-Yates 셔플 */
    for (int i = len - 1; i > 0; i--) {
        int j = (int)rng_below((uint64_t)i + 1);
        signed char t = w[i]; w[i] = w[j]; w[j] = t;
    }

    /* 사이클 보조정리: 누적합이 '처음으로' 최솟값이 되는 위치 다음에서 시작 */
    int sum = 0, minsum = len + 1, start = 0;
    for (int i = 0; i < len; i++) {
        sum += w[i];
        if (sum < minsum) { minsum = sum; start = i + 1; }
    }
    start %= len;

    /* 전위 순서로 읽으며 트리 구성. 스택에는 '채워야 할 자리(Node**)'를 넣는다 */
    Node ***st = xmalloc(sizeof(Node **) * (size_t)(n + 2));
    Node *root = NULL;
    int top = 0;
    st[top++] = &root;
    for (int k = 0; k < len; k++) {
        int c = w[(start + k) % len];
        Node **slot = st[--top];
        if (c == 1) {
            Node *nd = new_node(rng_int(lo, hi));
            *slot = nd;
            st[top++] = &nd->right;   /* 왼쪽을 먼저 채우도록 오른쪽을 먼저 push */
            st[top++] = &nd->left;
        } else {
            *slot = NULL;
        }
    }

    free(st);
    free(w);
    return root;
}

/* ================================================================
 *  2. 반례 축소 (shrinking)
 *
 *  check 함수 약속
 *    - 반환값 0      : 통과 (오류 없음, 또는 문제 조건에 안 맞는 입력)
 *    - 반환값 0 아님 : 오류 종류 (예: 1 = 오답, 2 = assert 실패 ...)
 *  축소기는 '처음 반례와 같은 오류 종류'가 나는 후보만 받아들인다.
 *  check는 입력을 수정하면 안 된다.
 * ================================================================ */
typedef int (*ArrayCheck)(const int *a, int n, void *ctx);
typedef int (*TreeCheck)(Node *root, void *ctx);

typedef int (*Retest)(void *env);

/* 값 하나를 0 쪽으로 줄여 본다. 줄였으면 1 */
static int shrink_int_value(int *x, int target, Retest retest, void *env)
{
    int keep = *x;
    if (keep == 0) return 0;

    *x = 0;
    if (retest(env) == target) return 1;

    /* lo: 재현 안 되는 값, hi: 재현되는 값. 그 사이를 이분 탐색 */
    long long lo = 0, hi = keep;
    while (llabs(hi - lo) > 1) {
        long long mid = lo + (hi - lo) / 2;
        *x = (int)mid;
        if (retest(env) == target) hi = mid;
        else                       lo = mid;
    }
    *x = (int)hi;
    return hi != keep;
}

/* ---------- 배열 축소 ---------- */
typedef struct { const int *a; int n; ArrayCheck check; void *ctx; } ArrEnv;

static int arr_retest(void *e)
{
    ArrEnv *v = e;
    return v->check(v->a, v->n, v->ctx);
}

/* a를 제자리에서 줄이고, 줄어든 길이를 돌려준다 */
int shrink_array(int *a, int n, ArrayCheck check, void *ctx)
{
    int target = check(a, n, ctx);
    if (target == 0) {
        fprintf(stderr, "shrink_array: 처음 입력이 반례가 아닙니다\n");
        return n;
    }

    int *buf = xmalloc(sizeof(int) * (size_t)(n > 0 ? n : 1));
    int changed = 1;
    while (changed) {
        changed = 0;

        /* (1) 구간 지우기: 큰 덩어리부터 */
        for (int chunk = (n / 2 > 0 ? n / 2 : 1); chunk >= 1; chunk /= 2) {
            int i = 0;
            while (i < n) {
                int len = (i + chunk <= n) ? chunk : n - i;
                int m = 0;
                for (int j = 0; j < i; j++)       buf[m++] = a[j];
                for (int j = i + len; j < n; j++) buf[m++] = a[j];
                if (check(buf, m, ctx) == target) {
                    memcpy(a, buf, sizeof(int) * (size_t)m);
                    n = m;
                    changed = 1;          /* 같은 i에서 다시 시도 */
                } else {
                    i += len;
                }
            }
        }

        /* (2) 값 줄이기 */
        ArrEnv env = { a, n, check, ctx };
        for (int i = 0; i < n; i++)
            if (shrink_int_value(&a[i], target, arr_retest, &env))
                changed = 1;
    }

    free(buf);
    return n;
}

/* ---------- 트리 축소 ---------- */
typedef struct { Node ***v; int n, cap; } SlotVec;

static void sv_push(SlotVec *s, Node **p)
{
    if (s->n == s->cap) {
        s->cap = s->cap ? s->cap * 2 : 16;
        s->v = xrealloc(s->v, sizeof(Node **) * (size_t)s->cap);
    }
    s->v[s->n++] = p;
}

/* 모든 노드를 가리키는 '자리(부모의 left/right 필드 또는 root 변수)'를 전위 순서로 수집 */
static void collect_slots(Node **rootp, SlotVec *out)
{
    out->n = 0;
    if (!*rootp) return;
    SlotVec st = { 0 };
    sv_push(&st, rootp);
    while (st.n > 0) {
        Node **slot = st.v[--st.n];
        Node *nd = *slot;
        sv_push(out, slot);
        if (nd->right) sv_push(&st, &nd->right);
        if (nd->left)  sv_push(&st, &nd->left);
    }
    free(st.v);
}

typedef struct { Node *root; TreeCheck check; void *ctx; } TreeEnv;

static int tree_retest(void *e)
{
    TreeEnv *v = e;
    return v->check(v->root, v->ctx);
}

/* 트리를 제자리에서 줄이고 새 루트를 돌려준다 (루트가 바뀔 수 있음) */
Node *shrink_tree(Node *root, TreeCheck check, void *ctx)
{
    int target = check(root, ctx);
    if (target == 0) {
        fprintf(stderr, "shrink_tree: 처음 입력이 반례가 아닙니다\n");
        return root;
    }

    SlotVec slots = { 0 };
    int changed = 1;
    while (changed) {
        changed = 0;
        collect_slots(&root, &slots);

        /* (1) 구조 줄이기: 하나라도 성공하면 자리 목록을 새로 모아서 처음부터 */
        for (int i = 0; i < slots.n; i++) {
            Node **slot = slots.v[i];
            Node *nd = *slot;

            /* (a) 서브트리 통째로 삭제 */
            *slot = NULL;
            if (check(root, ctx) == target) {
                free_tree(nd);
                changed = 1;
                break;
            }
            /* (b) 이 노드를 왼쪽 자식으로 대체 (노드와 오른쪽 서브트리 제거) */
            if (nd->left) {
                *slot = nd->left;
                if (check(root, ctx) == target) {
                    nd->left = NULL;
                    free_tree(nd);
                    changed = 1;
                    break;
                }
            }
            /* (c) 이 노드를 오른쪽 자식으로 대체 (노드와 왼쪽 서브트리 제거) */
            if (nd->right) {
                *slot = nd->right;
                if (check(root, ctx) == target) {
                    nd->right = NULL;
                    free_tree(nd);
                    changed = 1;
                    break;
                }
            }
            *slot = nd;   /* 원상 복구 */
        }
        if (changed) continue;

        /* (2) 값 줄이기 (구조가 안 바뀌었으므로 slots 그대로 사용 가능) */
        TreeEnv env = { root, check, ctx };
        for (int i = 0; i < slots.n; i++) {
            Node *nd = *slots.v[i];
            if (shrink_int_value(&nd->val, target, tree_retest, &env))
                changed = 1;
        }
    }

    free(slots.v);
    return root;
}

/* ================================================================
 *  사용 예시
 * ================================================================ */

/* ---- 배열 예: 최대 부분 배열 합 ---- */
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

/* 버그: best를 0으로 시작해서 전부 음수인 배열에서 틀림 */
static long long max_sub_buggy(const int *a, int n)
{
    long long best = 0, cur = 0;
    for (int i = 0; i < n; i++) {
        cur = (cur + a[i] > a[i]) ? cur + a[i] : a[i];
        if (cur > best) best = cur;
    }
    return best;
}

static int check_array(const int *a, int n, void *ctx)
{
    (void)ctx;
    if (n == 0) return 0;                    /* 문제 조건: n >= 1 */
    return max_sub_brute(a, n) != max_sub_buggy(a, n) ? 1 : 0;
}

/* ---- 트리 예: BST 판별 ---- */
static int is_bst_range(Node *t, long long lo, long long hi)
{
    if (!t) return 1;
    if (t->val <= lo || t->val >= hi) return 0;
    return is_bst_range(t->left, lo, t->val) && is_bst_range(t->right, t->val, hi);
}

/* 버그: 바로 아래 자식하고만 비교 */
static int is_bst_buggy(Node *t)
{
    if (!t) return 1;
    if (t->left && t->left->val >= t->val) return 0;
    if (t->right && t->right->val <= t->val) return 0;
    return is_bst_buggy(t->left) && is_bst_buggy(t->right);
}

static int check_tree(Node *root, void *ctx)
{
    (void)ctx;
    return is_bst_range(root, LLONG_MIN, LLONG_MAX) != is_bst_buggy(root) ? 1 : 0;
}

/* ---- 균등성 확인용: 트리 모양을 비트열로 ---- */
static void shape_code(Node *t, unsigned *code)
{
    if (!t) { *code <<= 1; return; }
    *code = (*code << 1) | 1u;
    shape_code(t->left, code);
    shape_code(t->right, code);
}

int main(void)
{
    rng_seed(12345);

    /* 0) 균등성 확인: N=4이면 모양이 14가지, 각각 약 10000번씩 나와야 함 */
    {
        int N = 4, T = 140000;
        static int cnt[1 << 9];             /* 2N+1 = 9비트 */
        for (int t = 0; t < T; t++) {
            Node *r = random_tree(N, 0, 0);
            unsigned c = 0;
            shape_code(r, &c);
            cnt[c]++;
            free_tree(r);
        }
        int kinds = 0;
        for (int i = 0; i < (1 << 9); i++)
            if (cnt[i]) { kinds++; printf("모양 %3d: %d\n", i, cnt[i]); }
        printf("모양 종류: %d (기대값 14)\n\n", kinds);
    }

    /* 1) 배열 스트레스 테스트 + 축소 */
    {
        int a[16];
        for (int iter = 0; iter < 100000; iter++) {
            int n = rng_int(1, 10);
            for (int i = 0; i < n; i++) a[i] = rng_int(-20, 20);
            if (check_array(a, n, NULL)) {
                printf("배열 반례 발견: "); print_array(a, n);
                n = shrink_array(a, n, check_array, NULL);
                printf("줄인 반례     : "); print_array(a, n);
                break;
            }
        }
        printf("\n");
    }

    /* 2) 트리 스트레스 테스트 + 축소 */
    {
        for (int iter = 0; iter < 100000; iter++) {
            Node *root = random_tree(rng_int(1, 8), 1, 9);
            if (check_tree(root, NULL)) {
                printf("트리 반례 발견: "); print_tree(root);
                root = shrink_tree(root, check_tree, NULL);
                printf("줄인 반례     : "); print_tree(root);
                free_tree(root);
                break;
            }
            free_tree(root);
        }
    }
    return 0;
}
```

컴파일은 이렇게 하면 됩니다.

```
gcc -O2 -Wall -o stress stress.c
./stress
```

예시대로라면 배열 쪽은 전부 음수인 배열이 반례로 잡히고, 축소하면 `[-1]` 하나로 줄어듭니다. 트리 쪽은 BST 버그를 재현하려면 노드가 최소 3개(루트, 자식, 그 자식의 반대쪽 손자) 필요하므로, 보통 노드 3개짜리 트리까지 줄어들 겁니다.

---

## 3. 크래시나 무한 루프도 "같은 오류"로 잡고 싶다면 (리눅스/macOS)

위 축소기는 check를 같은 프로세스에서 부르기 때문에, 테스트 대상 코드가 세그폴트를 내면 축소기도 같이 죽습니다. 크래시나 시간 초과도 오류 종류로 다루고 싶다면 `fork()`로 자식 프로세스에서 돌리면 됩니다. check 안에서 실제 풀이를 이 함수로 감싸 부르면 됩니다.

```c
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>

/* fn(env)를 자식 프로세스에서 실행.
 * 정상 종료면 fn의 반환값(0~127), 시그널로 죽으면 128+시그널 번호를 돌려준다.
 * 예: 세그폴트 → 139, 시간 초과(SIGALRM) → 142 */
int run_isolated(int (*fn)(void *), void *env, unsigned timeout_sec)
{
    fflush(stdout);
    fflush(stderr);
    pid_t pid = fork();
    if (pid < 0) { perror("fork"); exit(1); }
    if (pid == 0) {
        alarm(timeout_sec);
        int r = fn(env);
        _exit(r & 0x7f);
    }
    int status;
    waitpid(pid, &status, 0);
    if (WIFEXITED(status))   return WEXITSTATUS(status);
    if (WIFSIGNALED(status)) return 128 + WTERMSIG(status);
    return 255;
}
```

이렇게 하면 처음 반례가 세그폴트(139)였을 때 축소 중에도 세그폴트가 나는 후보만 받아들이니까, 말 그대로 "같은 오류가 나는 더 작은 입력"이 남습니다. 윈도우에는 `fork()`가 없으니 이 부분은 WSL에서 쓰시는 걸 권합니다.

---

## 실제로 쓸 때 참고할 점

- **check 함수가 핵심입니다.** 보통은 "내 풀이 결과 != 브루트포스 결과이면 1"처럼 씁니다. 문제 조건(값 범위, 정렬 여부, 중복 금지 등)에 안 맞는 입력이 들어오면 반드시 0을 돌려주게 하세요. 안 그러면 축소기가 문제 조건 밖의 이상한 입력을 반례라고 내놓을 수 있습니다.
- **값은 0 쪽으로 줄입니다.** 문제 조건이 "1 이상"이라면 check에서 0 이하를 걸러 주면 됩니다. 그러면 이분 탐색이 알아서 1 근처에서 멈춥니다.
- **시드를 고정하세요.** `rng_seed()`에 고정 값을 넣으면 같은 반례를 언제든 다시 만들 수 있습니다. 반례를 찾았을 때 시드와 반복 번호를 같이 출력해 두면 디버깅이 편합니다.
- **노드 값이 서로 달라야 하는 문제**(예: 순열로 BST를 만드는 문제)라면, `random_tree`로 모양만 만든 뒤 1..N 순열을 섞어서 전위 순서대로 값을 덮어쓰면 됩니다. 모양의 균등성은 그대로 유지됩니다.
- **축소 비용**: check 호출 횟수가 입력 크기의 제곱 정도까지 늘 수 있습니다. 스트레스 테스트 입력은 보통 작으니 문제는 없지만, 입력이 수천 개 이상이면 처음부터 작은 크기로 스트레스 테스트를 돌리는 편이 낫습니다.
