두 기능을 한 파일로 묶어서 드리겠습니다. 먼저 핵심 아이디어를 설명하고, 그다음에 전체 코드를 붙이겠습니다.

## 1. 모든 모양이 같은 확률로 나오는 무작위 이진 트리

노드가 N개인 이진 트리 모양의 개수는 카탈랑 수 C(N)입니다. 예를 들어 N = 3이면 5가지, N = 4면 14가지입니다. "모든 모양이 같은 확률"이라는 말은 이 C(N)가지가 각각 1/C(N) 확률로 나와야 한다는 뜻입니다.

흔히 쓰는 아래 두 방법은 이 조건을 만족하지 못합니다.

- **무작위 값을 BST에 차례로 삽입하기**: 균형 잡힌 모양이 훨씬 자주 나옵니다. N = 3이면 가운데가 루트인 모양이 1/3 확률로 나오고, 나머지 네 모양은 각각 1/6입니다.
- **왼쪽 서브트리 크기를 0..N-1 중에서 균등하게 고르고 재귀하기**: 이것도 크기별 모양 개수를 반영하지 않으므로 균등하지 않습니다.

그래서 여기서는 **사이클 보조정리(cycle lemma)** 를 쓰는 방법을 골랐습니다. 큰 수 계산이 필요 없고 O(N)에 끝나며 정확히 균등합니다.

1. 트리를 전위 순회하면서 노드는 `1`, 비어 있는 자리(NULL)는 `0`으로 적으면 길이 2N+1짜리 수열이 됩니다. 노드가 N개면 NULL 자리는 항상 N+1개입니다.
2. `1`을 +1, `0`을 -1로 보면, 올바른 트리에서 나온 수열은 "마지막 직전까지 누적합이 0 이상이고 마지막에 -1이 되는" 수열입니다.
3. 사이클 보조정리에 따르면, `1`이 N개이고 `0`이 N+1개인 **아무 수열**이든 2N+1가지 회전 중 이 조건을 만족하는 회전이 **정확히 하나** 있습니다. 누적합이 처음으로 최솟값이 되는 위치 바로 다음부터 읽으면 그 회전이 됩니다.
4. 따라서 `1` N개와 `0` N+1개를 균등하게 섞고(Fisher-Yates), 올바른 회전을 찾아 트리로 복원하면 됩니다. 트리 하나에 대응하는 섞인 수열이 정확히 2N+1개씩이므로 모든 모양이 같은 확률로 나옵니다.

검증하고 싶으시면 N = 3으로 수십만 번 만들어서 다섯 가지 모양이 각각 약 20%씩 나오는지, N = 4로 14가지가 각각 약 7.1%씩 나오는지 세어 보시면 됩니다.

참고로 노드 값은 모양과 별개로 범위 안에서 무작위로 넣었습니다. BST가 필요하면 같은 방식으로 모양을 만든 뒤 정렬된 값을 중위 순회 순서로 채워 넣으시면 됩니다.

## 2. 반례 자동 축소(shrinking)

방식은 delta debugging과 QuickCheck류 도구의 shrinking을 단순화한 것입니다. 사용자가 "이 입력에서 같은 오류가 재현되면 1을 반환하는 함수"(predicate)를 넘겨주면, 입력을 조금씩 줄여 보다가 오류가 계속 재현되는 후보만 받아들이고, 더 이상 줄일 수 없을 때 멈춥니다.

**배열**

1. 덩어리 지우기: 처음에는 배열 전체, 그다음 절반, 1/4 ... 마지막에는 원소 하나 크기로 연속 구간을 지워 봅니다.
2. 값 줄이기: 각 원소를 먼저 0으로 바꿔 보고, 안 되면 0 쪽으로 절반, 1/4 ... 1씩 이동해 봅니다. 값이 10억이어도 수십 번 정도 시도로 끝납니다.
3. 두 단계 중 하나라도 변화가 있었으면 처음부터 다시 돕니다.

**이진 트리**

1. 모양 줄이기: 전위 순서로 각 노드에 대해 (a) 서브트리 통째로 지우기, (b) 그 노드를 왼쪽 자식으로 대체하기, (c) 오른쪽 자식으로 대체하기를 시도합니다.
2. 값 줄이기: 배열과 같은 방식으로 노드 값을 0 쪽으로 줄입니다.
3. 변화가 없을 때까지 반복합니다.

사용할 때 주의할 점이 두 가지 있습니다.

- **predicate에서 문제 제약을 확인하세요.** 예를 들어 문제 조건이 "N ≥ 1"인데 빈 배열을 반례로 받아들이면 쓸모없는 결과가 나옵니다. 제약을 벗어난 후보에는 0을 반환하게 하면 됩니다.
- **"같은 오류"인지 predicate가 판단합니다.** 정답 코드와 출력이 다르기만 하면 되는지, 특정 종류의 오답이어야 하는지를 predicate 안에서 정하세요. 너무 느슨하게 잡으면 다른 버그로 옮겨 가며 줄어들 수 있습니다.

결과는 "어느 한 단계를 더 적용해도 더 이상 줄어들지 않는" 지역 최소이고, 이론상 가장 작은 반례라는 보장은 없습니다. 실전에서는 이 정도로도 대부분 손으로 따라가 볼 만한 크기가 됩니다.

## 3. 전체 코드

`main`에는 일부러 버그를 넣은 두 함수로 스트레스 테스트를 돌리고 반례를 축소하는 예시를 넣었습니다.

- 배열: 최대 부분합(Kadane)에서 `best`를 0으로 초기화하는 버그(모든 원소가 음수일 때 틀림)
- 트리: BST 판정에서 부모와 자식만 비교하는 버그(조상과의 관계를 놓침)

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <limits.h>

/* =========================================================
 *  난수 (splitmix64) : rand()보다 품질이 좋고 시드 재현이 쉽다
 * ========================================================= */
static uint64_t rng_state = 0;

void rng_seed(uint64_t seed) { rng_state = seed; }

static uint64_t rng_next(void)
{
    uint64_t z = (rng_state += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

/* [0, bound) 균등 난수 (나머지 편향 제거) */
static uint64_t rng_below(uint64_t bound)
{
    uint64_t limit = UINT64_MAX - UINT64_MAX % bound;
    uint64_t x;
    do { x = rng_next(); } while (x >= limit);
    return x % bound;
}

/* [lo, hi] 균등 정수 */
int rng_range(int lo, int hi)
{
    uint64_t width = (uint64_t)((long long)hi - lo + 1);
    return (int)((long long)lo + (long long)rng_below(width));
}

/* =========================================================
 *  이진 트리 기본 함수
 * ========================================================= */
typedef struct Node {
    int val;
    struct Node *left, *right;
} Node;

static Node *new_node(int val)
{
    Node *p = malloc(sizeof *p);
    if (!p) { perror("malloc"); exit(1); }
    p->val = val;
    p->left = p->right = NULL;
    return p;
}

void free_tree(Node *r)
{
    if (!r) return;
    free_tree(r->left);
    free_tree(r->right);
    free(r);
}

int count_nodes(const Node *r)
{
    return r ? 1 + count_nodes(r->left) + count_nodes(r->right) : 0;
}

/* 출력 형식: (값 왼쪽 오른쪽), 빈 자리는 '.' */
static void print_tree_rec(const Node *r)
{
    if (!r) { printf("."); return; }
    printf("(%d ", r->val);
    print_tree_rec(r->left);
    printf(" ");
    print_tree_rec(r->right);
    printf(")");
}

void print_tree(const Node *r) { print_tree_rec(r); printf("\n"); }

void print_array(const int *a, int n)
{
    printf("[");
    for (int i = 0; i < n; i++) printf(i ? ", %d" : "%d", a[i]);
    printf("] (n=%d)\n", n);
}

/* =========================================================
 *  1. 노드 수 n인 이진 트리를 모양 기준으로 균등하게 생성
 *     노드 값은 [vmin, vmax]에서 무작위
 * ========================================================= */
Node *random_tree(int n, int vmin, int vmax)
{
    if (n <= 0) return NULL;

    int m = 2 * n + 1;                       /* 노드 n개 + 빈 자리 n+1개 */
    char *seq = malloc((size_t)m);
    Node ***stack = malloc(sizeof(Node **) * (size_t)(n + 2));
    if (!seq || !stack) { perror("malloc"); exit(1); }

    for (int i = 0; i < m; i++) seq[i] = (i < n);   /* 1 = 노드, 0 = NULL */

    /* Fisher-Yates 셔플 */
    for (int i = m - 1; i > 0; i--) {
        int j = (int)rng_below((uint64_t)i + 1);
        char t = seq[i]; seq[i] = seq[j]; seq[j] = t;
    }

    /* 사이클 보조정리: 누적합이 처음으로 최솟값이 되는 위치 다음에서 시작 */
    int sum = 0, minsum = 1, start = 0;
    for (int i = 0; i < m; i++) {
        sum += seq[i] ? 1 : -1;
        if (sum < minsum) { minsum = sum; start = i + 1; }
    }
    start %= m;

    /* 전위 순회 코드를 트리로 복원 (재귀 없이 '채울 자리' 스택 사용) */
    Node *root = NULL;
    int top = 0;
    stack[top++] = &root;
    for (int k = 0; k < m; k++) {
        Node **slot = stack[--top];
        if (seq[(start + k) % m]) {
            Node *p = new_node(rng_range(vmin, vmax));
            *slot = p;
            stack[top++] = &p->right;        /* 왼쪽을 먼저 채우도록 오른쪽을 먼저 push */
            stack[top++] = &p->left;
        } else {
            *slot = NULL;
        }
    }

    free(seq);
    free(stack);
    return root;
}

/* =========================================================
 *  2. 반례 축소
 * ========================================================= */

/* 오류가 재현되면 1, 아니면 0을 반환하는 함수 */
typedef int (*ArrayPred)(const int *a, int n, void *ctx);
typedef int (*TreePred)(const Node *root, void *ctx);

/* 현재 입력 전체로 오류가 재현되는지 확인하는 콜백 */
typedef int (*TestFn)(void *env);

/* *v를 0 쪽으로 줄여 본다. 줄였으면 1 반환 */
static int shrink_value(int *v, TestFn test, void *env)
{
    long long cur = *v;
    if (cur == 0) return 0;

    *v = 0;                                  /* 0이 되면 가장 좋다 */
    if (test(env)) return 1;
    *v = (int)cur;

    int changed = 0;
    int sgn = cur > 0 ? 1 : -1;
    long long d = llabs(cur) / 2;
    while (d > 0) {
        long long cand = cur - sgn * d;      /* 0 쪽으로 d만큼 이동 */
        *v = (int)cand;
        if (test(env)) {
            cur = cand;
            changed = 1;
            if (d > llabs(cur)) d = llabs(cur);
        } else {
            *v = (int)cur;
            d /= 2;
        }
    }
    *v = (int)cur;
    return changed;
}

/* ---------- 배열 ---------- */
typedef struct { const int *a; int n; ArrayPred fails; void *ctx; } ArrayEnv;

static int array_test(void *e)
{
    ArrayEnv *t = e;
    return t->fails(t->a, t->n, t->ctx);
}

/* a를 제자리에서 줄이고 새 길이를 반환한다. 원본이 필요하면 복사본을 넘길 것 */
int shrink_array(int *a, int n, ArrayPred fails, void *ctx)
{
    int *tmp = malloc(sizeof(int) * (size_t)(n > 0 ? n : 1));
    if (!tmp) { perror("malloc"); exit(1); }

    int progress = 1;
    while (progress) {
        progress = 0;

        /* 1단계: 연속 구간 지우기 (전체 -> 절반 -> ... -> 1개) */
        int chunk = n;
        while (chunk >= 1) {
            int removed = 0;
            for (int s = 0; s < n; ) {
                int len = chunk < n - s ? chunk : n - s;
                memcpy(tmp, a, sizeof(int) * (size_t)s);
                memcpy(tmp + s, a + s + len, sizeof(int) * (size_t)(n - s - len));
                if (fails(tmp, n - len, ctx)) {
                    memcpy(a, tmp, sizeof(int) * (size_t)(n - len));
                    n -= len;
                    removed = progress = 1;   /* 같은 위치에서 다시 시도 */
                } else {
                    s += chunk;
                }
            }
            if (!removed) chunk /= 2;
        }

        /* 2단계: 각 원소 값을 0 쪽으로 줄이기 */
        ArrayEnv env = { a, n, fails, ctx };
        for (int i = 0; i < n; i++)
            if (shrink_value(&a[i], array_test, &env)) progress = 1;
    }

    free(tmp);
    return n;
}

/* ---------- 이진 트리 ---------- */
typedef struct { Node **rootp; TreePred fails; void *ctx; } TreeEnv;

static int tree_test(void *e)
{
    TreeEnv *t = e;
    return t->fails(*t->rootp, t->ctx);
}

/* 전위 순서로 k번째 노드를 가리키는 '자리(포인터의 주소)'를 찾는다 */
static Node **slot_at(Node **slot, int *k)
{
    if (!*slot) return NULL;
    if ((*k)-- == 0) return slot;
    Node **res = slot_at(&(*slot)->left, k);
    return res ? res : slot_at(&(*slot)->right, k);
}

static void collect(Node *r, Node **out, int *cnt)
{
    if (!r) return;
    out[(*cnt)++] = r;
    collect(r->left, out, cnt);
    collect(r->right, out, cnt);
}

/* 트리를 제자리에서 줄이고 새 루트를 반환한다 */
Node *shrink_tree(Node *root, TreePred fails, void *ctx)
{
    int progress = 1;
    while (progress) {
        progress = 0;

        /* 1단계: 모양 줄이기 */
        for (int k = 0; k < count_nodes(root); ) {
            int idx = k;
            Node **slot = slot_at(&root, &idx);
            Node *t = *slot;

            /* (a) 서브트리 통째로 지우기 */
            *slot = NULL;
            if (fails(root, ctx)) { free_tree(t); progress = 1; continue; }

            /* (b) 왼쪽 자식으로 대체 */
            if (t->left) {
                *slot = t->left;
                if (fails(root, ctx)) {
                    t->left = NULL; free_tree(t); progress = 1; continue;
                }
            }

            /* (c) 오른쪽 자식으로 대체 */
            if (t->right) {
                *slot = t->right;
                if (fails(root, ctx)) {
                    t->right = NULL; free_tree(t); progress = 1; continue;
                }
            }

            *slot = t;   /* 모두 실패하면 원래대로 */
            k++;
        }

        /* 2단계: 노드 값 줄이기 */
        int cnt = count_nodes(root), c = 0;
        Node **nodes = malloc(sizeof(Node *) * (size_t)(cnt > 0 ? cnt : 1));
        if (!nodes) { perror("malloc"); exit(1); }
        collect(root, nodes, &c);

        TreeEnv env = { &root, fails, ctx };
        for (int i = 0; i < cnt; i++)
            if (shrink_value(&nodes[i]->val, tree_test, &env)) progress = 1;
        free(nodes);
    }
    return root;
}

/* =========================================================
 *  사용 예시: 일부러 버그를 넣은 코드로 스트레스 테스트
 * ========================================================= */

/* --- 배열: 최대 부분합 --- */
static int max_sub_ok(const int *a, int n)
{
    int best = a[0], cur = a[0];
    for (int i = 1; i < n; i++) {
        cur = cur + a[i] > a[i] ? cur + a[i] : a[i];
        if (cur > best) best = cur;
    }
    return best;
}

static int max_sub_buggy(const int *a, int n)   /* 버그: best를 0으로 시작 */
{
    int best = 0, cur = 0;
    for (int i = 0; i < n; i++) {
        cur = cur + a[i] > a[i] ? cur + a[i] : a[i];
        if (cur > best) best = cur;
    }
    return best;
}

static int array_fails(const int *a, int n, void *ctx)
{
    (void)ctx;
    if (n < 1) return 0;                 /* 문제 제약(n >= 1) 밖의 입력은 반례로 치지 않음 */
    return max_sub_ok(a, n) != max_sub_buggy(a, n);
}

/* --- 트리: BST 판정 --- */
static int bst_range(const Node *r, long long lo, long long hi)
{
    if (!r) return 1;
    if (r->val <= lo || r->val >= hi) return 0;
    return bst_range(r->left, lo, r->val) && bst_range(r->right, r->val, hi);
}

static int is_bst_ok(const Node *r) { return bst_range(r, LLONG_MIN, LLONG_MAX); }

static int is_bst_buggy(const Node *r)   /* 버그: 부모-자식만 비교 */
{
    if (!r) return 1;
    if (r->left && r->left->val >= r->val) return 0;
    if (r->right && r->right->val <= r->val) return 0;
    return is_bst_buggy(r->left) && is_bst_buggy(r->right);
}

static int tree_fails(const Node *root, void *ctx)
{
    (void)ctx;
    return is_bst_ok(root) != is_bst_buggy(root);
}

int main(void)
{
    rng_seed(20261211);

    /* 배열 스트레스 테스트 */
    for (int iter = 0; iter < 100000; iter++) {
        int a[10];
        int n = rng_range(1, 10);
        for (int i = 0; i < n; i++) a[i] = rng_range(-100, 100);

        if (array_fails(a, n, NULL)) {
            printf("[배열] 원본 반례: ");  print_array(a, n);
            n = shrink_array(a, n, array_fails, NULL);
            printf("[배열] 축소 반례: ");  print_array(a, n);
            break;
        }
    }

    /* 트리 스트레스 테스트 */
    for (int iter = 0; iter < 100000; iter++) {
        Node *root = random_tree(rng_range(0, 15), -5, 5);

        if (tree_fails(root, NULL)) {
            printf("[트리] 원본 반례 (노드 %d개): ", count_nodes(root));
            print_tree(root);
            root = shrink_tree(root, tree_fails, NULL);
            printf("[트리] 축소 반례 (노드 %d개): ", count_nodes(root));
            print_tree(root);
            free_tree(root);
            break;
        }
        free_tree(root);
    }
    return 0;
}
```

컴파일은 `gcc -O2 -std=c11 -Wall stress.c -o stress` 정도면 됩니다.

예시대로라면 배열 쪽은 `[-1]` 같은 원소 하나짜리 음수 배열로, 트리 쪽은 `(0 (-1 . 0) .)`처럼 노드 3개짜리 반례로 줄어들 것으로 예상합니다. 마지막 예는 왼쪽 자식의 오른쪽 자식(0)이 루트(0)보다 작지 않아서 BST가 아닌데, 부모와 자식만 비교하면 통과해 버리는 경우입니다. 정확한 값은 시드와 predicate에 따라 달라질 수 있습니다.

## 4. 덧붙이는 팁

- **버그가 오답이 아니라 크래시(segfault)나 무한 루프라면** predicate 안에서 테스트 대상을 그냥 호출하면 축소 도중에 프로그램이 같이 죽습니다. 이럴 때는 POSIX 환경에서 `fork()`로 자식 프로세스를 만들어 그 안에서 실행하고, `alarm()`으로 시간 제한을 걸고, 부모가 `waitpid()`로 받은 종료 상태(`WIFSIGNALED`, 시그널 번호)를 보고 "같은 오류인지" 판단하면 됩니다. 같은 시그널(예: SIGSEGV)일 때만 1을 반환하게 하면 다른 오류로 바뀌는 것도 막을 수 있습니다.
- **트리 깊이**: 이 방식으로 만든 무작위 트리의 높이는 평균적으로 √N 정도라서, 노드 수가 수십만 개 정도까지는 재귀로 짠 `free_tree`, `count_nodes`도 문제없습니다. 다만 축소 과정은 노드 수 n에 대해 predicate를 O(n²)번 안팎으로 부르므로, 스트레스 테스트 입력은 작게(노드 10~20개 정도) 잡는 것이 반례를 찾기에도, 줄이기에도 유리합니다.
- **재현성**: 반례가 나오면 시드와 반복 횟수(iter)를 같이 출력해 두면 나중에 같은 입력을 다시 만들 수 있습니다.
