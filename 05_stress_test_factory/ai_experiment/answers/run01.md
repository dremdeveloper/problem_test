두 기능을 한 파일로 정리해 드립니다. 먼저 설계 포인트를 짧게 설명하고, 그다음 전체 코드를 드리겠습니다.

## 1. 모든 모양이 같은 확률로 나오는 무작위 이진 트리

노드가 N개인 이진 트리의 모양은 카탈란 수 C(N)개입니다(N=3이면 5개, N=4면 14개). 흔히 쓰는 아래 방법들은 **균등하지 않습니다.**

- 왼쪽 서브트리 크기를 0..N-1 중에서 균등하게 뽑고 재귀로 만들기: 한쪽으로 쏠린 사슬 모양이 지나치게 자주 나옵니다.
- 무작위 값을 BST에 차례로 넣기: 반대로 균형 잡힌 모양이 지나치게 자주 나옵니다.

정확히 균등하게 만드는 방법은 두 가지가 대표적입니다.

1. **카탈란 수로 분할하기**: 왼쪽 크기 k를 확률 C(k)·C(N-1-k)/C(N)으로 뽑습니다. 정확하지만 C(N)이 N=36 근처에서 64비트를 넘어서 큰 N에는 못 씁니다.
2. **Rémy 알고리즘**: O(N)이고 오버플로도 없습니다. 아래 코드는 이 방법을 씁니다.

Rémy 알고리즘은 "내부 노드 N개 + 리프 N+1개"인 꽉 찬 이진 트리(full binary tree)를 만듭니다.

- 리프 하나로 시작합니다.
- 매 단계마다 지금 있는 노드 중 하나(x)를 균등하게 고르고, 그 자리에 새 내부 노드 y를 끼워 넣습니다. y의 한쪽 자식은 x, 다른 쪽은 새 리프입니다. 어느 쪽에 x를 둘지도 동전 던지기로 정합니다.
- N번 반복한 뒤 리프를 모두 지우면(= 리프는 NULL 자리로 보면) 노드 N개짜리 이진 트리가 됩니다.

왜 균등한지 감을 잡자면, 가능한 진행 경로의 수는 ∏(2·(2i+1)) = (2N)!/N! 이고, 각 경로는 "트리 모양 + 리프에 0..N 번호를 붙이는 방법"과 1:1로 대응합니다. 모양 하나당 리프 번호 붙이는 방법은 (N+1)!로 모두 같으므로 모든 모양이 정확히 같은 확률 1/C(N)로 나옵니다.

## 2. 반례 자동 축소(shrinking)

사용자가 "이 입력에서 아직 오류가 나는가?"를 판단하는 함수(predicate)를 넘기면, 축소기는 입력을 조금씩 줄여 보면서 여전히 오류가 나는 변형만 받아들입니다. 더 이상 어떤 변형도 통하지 않을 때 멈춥니다.

- **정수 배열**
  1. 구간 삭제: 길이 n, n/2, n/4, ..., 1짜리 덩어리를 지워 봅니다(delta debugging 방식).
  2. 값 줄이기: 각 원소를 0, (음수면) 부호 반전, 그리고 0 쪽으로 절반, 1/4, ..., 1씩 다가간 값으로 바꿔 봅니다.
- **이진 트리**
  1. 끌어올리기: 어떤 서브트리 하나를 통째로 새 루트로 삼습니다.
  2. 서브트리 삭제: 어떤 노드를 서브트리째 NULL로 바꿉니다.
  3. 노드 빼기: 노드 하나를 지우고 그 자리를 왼쪽(또는 오른쪽) 자식으로 잇습니다.
  4. 값 줄이기: 배열과 같은 규칙입니다.

큰 폭으로 줄이는 연산부터 시도하므로 보통 빨리 작아집니다.

## 3. 전체 코드

```c
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <limits.h>
#include <time.h>

/* ================= 난수 (재현 가능하도록 시드 고정 가능) ================= */

static uint64_t rng_state = 88172645463325252ULL;

void rng_seed(uint64_t s) { rng_state = s; }

static uint64_t rng_next(void)            /* splitmix64 */
{
    uint64_t z = (rng_state += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

/* [0, bound) 균등. rand() % n 같은 치우침이 없도록 거절 샘플링 */
static uint64_t rng_below(uint64_t bound)
{
    uint64_t limit = UINT64_MAX - UINT64_MAX % bound;
    uint64_t x;
    do { x = rng_next(); } while (x >= limit);
    return x % bound;
}

static int rng_range(int lo, int hi)      /* [lo, hi] 균등 */
{
    return (int)((long long)lo + (long long)rng_below((uint64_t)((long long)hi - lo + 1)));
}

/* ================= 트리 기본 함수 ================= */

typedef struct Node {
    int val;
    struct Node *left, *right;
} Node;

static Node *new_node(int val)
{
    Node *t = malloc(sizeof(Node));
    t->val = val;
    t->left = t->right = NULL;
    return t;
}

void tree_free(Node *t)
{
    if (!t) return;
    tree_free(t->left);
    tree_free(t->right);
    free(t);
}

Node *tree_clone(const Node *t)
{
    if (!t) return NULL;
    Node *c = new_node(t->val);
    c->left = tree_clone(t->left);
    c->right = tree_clone(t->right);
    return c;
}

int tree_size(const Node *t)
{
    return t ? 1 + tree_size(t->left) + tree_size(t->right) : 0;
}

/* 출력 형식: 값(왼쪽,오른쪽), 빈 자리는 . */
void tree_print(const Node *t)
{
    if (!t) { printf("."); return; }
    printf("%d", t->val);
    if (t->left || t->right) {
        printf("(");
        tree_print(t->left);
        printf(",");
        tree_print(t->right);
        printf(")");
    }
}

/* ================= 1. 균등 무작위 이진 트리 (Rémy 알고리즘) ================= */

static Node *build_from_full(int v, const int *L, const int *R, int lo, int hi)
{
    if (L[v] == -1) return NULL;              /* 리프 = 빈 자리(NULL) */
    Node *t = new_node(rng_range(lo, hi));
    t->left = build_from_full(L[v], L, R, lo, hi);
    t->right = build_from_full(R[v], L, R, lo, hi);
    return t;
}

/* 노드 n개, 값은 [lo, hi]에서 무작위. 모든 모양이 확률 1/C(n)으로 나온다. */
Node *random_tree(int n, int lo, int hi)
{
    if (n <= 0) return NULL;

    int total = 2 * n + 1;                    /* 내부 n개 + 리프 n+1개 */
    int *L = malloc(sizeof(int) * total);
    int *R = malloc(sizeof(int) * total);
    int *P = malloc(sizeof(int) * total);

    int cnt = 1, root = 0;
    L[0] = R[0] = P[0] = -1;                  /* 리프 하나로 시작 */

    for (int i = 0; i < n; i++) {
        int x = (int)rng_below((uint64_t)cnt);  /* 지금 있는 노드 중 하나를 균등하게 */
        int y = cnt++;                          /* 새 내부 노드 */
        int z = cnt++;                          /* 새 리프 */

        /* y가 x의 자리를 차지한다 */
        int p = P[x];
        P[y] = p;
        if (p == -1)        root = y;
        else if (L[p] == x) L[p] = y;
        else                R[p] = y;

        L[z] = R[z] = -1;
        if (rng_next() & 1) { L[y] = x; R[y] = z; }
        else                { L[y] = z; R[y] = x; }
        P[x] = y;
        P[z] = y;
    }

    Node *t = build_from_full(root, L, R, lo, hi);
    free(L); free(R); free(P);
    return t;
}

/* ================= 2. 반례 축소 ================= */

/* "이 입력에서 아직 오류가 나면 1" 을 돌려주는 함수 */
typedef int (*ArrayPred)(const int *a, int n);
typedef int (*TreePred)(const Node *t);

/* v를 더 단순한 값으로 바꿔 볼 후보들 (0에 가까운 순서가 아니라 큰 폭부터) */
static int value_candidates(int v, int out[])
{
    int k = 0;
    if (v == 0) return 0;
    out[k++] = 0;
    if (v < 0 && v != INT_MIN) out[k++] = -v;          /* 음수보다 양수를 단순하다고 본다 */
    long long mag = v > 0 ? (long long)v : -(long long)v;
    for (long long d = mag / 2; d >= 1; d /= 2)        /* 0 쪽으로 절반, 1/4, ..., 1 */
        out[k++] = (int)(v > 0 ? v - d : v + d);
    return k;                                          /* 많아야 2 + 31개 */
}

/* 배열 a(길이 n)를 제자리에서 줄이고, 줄어든 길이를 돌려준다. */
int shrink_array(int *a, int n, ArrayPred fails)
{
    if (!fails(a, n)) {
        fprintf(stderr, "shrink_array: 처음 입력에서 오류가 재현되지 않습니다\n");
        return n;
    }

    int *buf = malloc(sizeof(int) * (n > 0 ? n : 1));
    int progress = 1;

    while (progress) {
        progress = 0;

        /* (1) 구간 삭제: 큰 덩어리부터 */
        for (int chunk = n; chunk >= 1; chunk /= 2) {
            int i = 0;
            while (i < n) {
                int len = chunk < n - i ? chunk : n - i;
                int m = 0;
                for (int j = 0; j < i; j++)       buf[m++] = a[j];
                for (int j = i + len; j < n; j++) buf[m++] = a[j];
                if (fails(buf, m)) {
                    memcpy(a, buf, sizeof(int) * m);
                    n = m;
                    progress = 1;                 /* 같은 i에서 다시 시도 */
                } else {
                    i += len;
                }
            }
        }

        /* (2) 값 줄이기 */
        for (int i = 0; i < n; i++) {
            int again = 1;
            while (again) {
                again = 0;
                int c[40];
                int k = value_candidates(a[i], c);
                int old = a[i];
                for (int j = 0; j < k; j++) {
                    a[i] = c[j];
                    if (fails(a, n)) { again = 1; progress = 1; break; }
                    a[i] = old;
                }
            }
        }
    }

    free(buf);
    return n;
}

/* 전위 순회 k번째 노드를 가리키는 포인터의 주소(slot)를 찾는다 */
static Node **nth_slot(Node **slot, int *k)
{
    if (*slot == NULL) return NULL;
    if (*k == 0) return slot;
    (*k)--;
    Node **r = nth_slot(&(*slot)->left, k);
    if (r) return r;
    return nth_slot(&(*slot)->right, k);
}

/* 구조를 줄이는 변형을 하나 찾아 적용하면 1 */
static int shrink_tree_structure(Node **cur, TreePred fails)
{
    int n = tree_size(*cur);

    for (int op = 0; op < 4; op++) {
        for (int k = 0; k < n; k++) {
            if (op == 0 && k == 0) continue;      /* 루트를 루트로 끌어올리기는 의미 없음 */

            Node *c = tree_clone(*cur);
            int idx = k;
            Node **s = nth_slot(&c, &idx);
            Node *t = *s;
            Node *cand = NULL;
            int ok = 1;

            switch (op) {
            case 0:                               /* 서브트리를 새 루트로 끌어올리기 */
                *s = NULL;
                tree_free(c);
                cand = t;
                break;
            case 1:                               /* 서브트리 통째로 삭제 */
                *s = NULL;
                tree_free(t);
                cand = c;
                break;
            case 2:                               /* 노드를 빼고 왼쪽 자식으로 잇기 */
                if (!t->left) { ok = 0; break; }
                *s = t->left;
                t->left = NULL;
                tree_free(t);
                cand = c;
                break;
            case 3:                               /* 노드를 빼고 오른쪽 자식으로 잇기 */
                if (!t->right) { ok = 0; break; }
                *s = t->right;
                t->right = NULL;
                tree_free(t);
                cand = c;
                break;
            }

            if (!ok) { tree_free(c); continue; }

            if (fails(cand)) {
                tree_free(*cur);
                *cur = cand;
                return 1;
            }
            tree_free(cand);
        }
    }
    return 0;
}

/* 값을 줄이는 변형을 하나라도 적용하면 1 */
static int shrink_tree_values(Node *cur, TreePred fails)
{
    int progress = 0;
    int n = tree_size(cur);

    for (int k = 0; k < n; k++) {
        int idx = k;
        Node *t = *nth_slot(&cur, &idx);
        int again = 1;
        while (again) {
            again = 0;
            int c[40];
            int cnt = value_candidates(t->val, c);
            int old = t->val;
            for (int j = 0; j < cnt; j++) {
                t->val = c[j];
                if (fails(cur)) { again = 1; progress = 1; break; }
                t->val = old;
            }
        }
    }
    return progress;
}

/* 원본은 건드리지 않고, 줄어든 새 트리를 돌려준다(호출한 쪽에서 tree_free). */
Node *shrink_tree(const Node *root, TreePred fails)
{
    Node *cur = tree_clone(root);
    if (!fails(cur)) {
        fprintf(stderr, "shrink_tree: 처음 입력에서 오류가 재현되지 않습니다\n");
        return cur;
    }
    for (;;) {
        if (shrink_tree_structure(&cur, fails)) continue;
        if (shrink_tree_values(cur, fails))     continue;
        break;
    }
    return cur;
}

/* ================= 사용 예 ================= */

/* --- 배열: 일부러 틀린 최대 부분합 (전부 음수일 때 0을 돌려주는 버그) --- */
static long long max_subarray_wrong(const int *a, int n)
{
    long long best = 0, cur = 0;
    for (int i = 0; i < n; i++) {
        cur += a[i];
        if (cur < 0) cur = 0;
        if (cur > best) best = cur;
    }
    return best;
}

static long long max_subarray_brute(const int *a, int n)
{
    long long best = a[0];
    for (int i = 0; i < n; i++) {
        long long s = 0;
        for (int j = i; j < n; j++) {
            s += a[j];
            if (s > best) best = s;
        }
    }
    return best;
}

static int array_fails(const int *a, int n)
{
    if (n == 0) return 0;   /* 문제 조건(n >= 1)을 어기는 입력은 '오류 아님'으로 처리 */
    return max_subarray_wrong(a, n) != max_subarray_brute(a, n);
}

/* --- 트리: 일부러 틀린 BST 판별 (바로 아래 자식만 비교하는 버그) --- */
static int is_bst_wrong(const Node *t)
{
    if (!t) return 1;
    if (t->left && t->left->val >= t->val) return 0;
    if (t->right && t->right->val <= t->val) return 0;
    return is_bst_wrong(t->left) && is_bst_wrong(t->right);
}

static int is_bst_range(const Node *t, long long lo, long long hi)
{
    if (!t) return 1;
    if (t->val <= lo || t->val >= hi) return 0;
    return is_bst_range(t->left, lo, t->val) && is_bst_range(t->right, t->val, hi);
}

static int tree_fails(const Node *t)
{
    return is_bst_wrong(t) != is_bst_range(t, LLONG_MIN, LLONG_MAX);
}

/* --- 균등성 확인: n개짜리 모양별 등장 횟수를 센다 --- */
static void encode_shape(const Node *t, unsigned *code)
{
    if (!t) { *code <<= 1; return; }
    *code = (*code << 1) | 1u;
    encode_shape(t->left, code);
    encode_shape(t->right, code);
}

static void check_uniform(int n, int trials)      /* n <= 10 */
{
    int size = 1 << (2 * n + 1);
    int *count = calloc((size_t)size, sizeof(int));
    for (int i = 0; i < trials; i++) {
        Node *t = random_tree(n, 0, 0);
        unsigned code = 0;
        encode_shape(t, &code);
        count[code]++;
        tree_free(t);
    }
    int shapes = 0, mn = INT_MAX, mx = 0;
    for (int i = 0; i < size; i++) {
        if (!count[i]) continue;
        shapes++;
        if (count[i] < mn) mn = count[i];
        if (count[i] > mx) mx = count[i];
    }
    printf("n=%d: 모양 %d종, 최소 %d회, 최대 %d회\n", n, shapes, mn, mx);
    free(count);
}

int main(void)
{
    uint64_t seed = (uint64_t)time(NULL);
    rng_seed(seed);
    printf("seed = %llu\n", (unsigned long long)seed);  /* 재현하려면 이 시드를 고정 */

    check_uniform(4, 140000);   /* 14종이 각각 약 10000회 나오면 정상 */

    /* 배열 스트레스 테스트 */
    for (int iter = 0; iter < 100000; iter++) {
        int a[10];
        int n = 1 + (int)rng_below(10);
        for (int i = 0; i < n; i++) a[i] = rng_range(-100, 100);
        if (array_fails(a, n)) {
            printf("배열 반례 발견: ");
            for (int i = 0; i < n; i++) printf("%d ", a[i]);
            int m = shrink_array(a, n, array_fails);
            printf("\n축소 결과: ");
            for (int i = 0; i < m; i++) printf("%d ", a[i]);
            printf("\n");
            break;
        }
    }

    /* 트리 스트레스 테스트 */
    for (int iter = 0; iter < 100000; iter++) {
        Node *t = random_tree(1 + (int)rng_below(8), -50, 50);
        if (tree_fails(t)) {
            printf("트리 반례 발견: ");
            tree_print(t);
            Node *s = shrink_tree(t, tree_fails);
            printf("\n축소 결과: ");
            tree_print(s);
            printf("\n");
            tree_free(s);
            tree_free(t);
            break;
        }
        tree_free(t);
    }
    return 0;
}
```

예상 출력은 대략 이런 모양입니다(시드마다 원래 반례는 다릅니다).

```
n=4: 모양 14종, 최소 9xxx회, 최대 10xxx회
배열 반례 발견: -37 -82 -5
축소 결과: -1
트리 반례 발견: 12(-3(.,40),.)
축소 결과: 1(0(.,1),.)
```

## 4. 쓸 때 주의할 점

- **predicate는 결정적이어야 합니다.** 같은 입력에 대해 매번 같은 결과를 내야 합니다. 안에서 난수를 쓰거나 전역 상태를 바꾸면 축소가 엉뚱한 곳으로 갑니다.
- **문제 조건을 어기는 입력은 predicate에서 0(오류 아님)을 돌려주세요.** 예를 들어 "N ≥ 1", "값은 1 이상" 같은 조건이 있으면, 축소기가 그 조건을 깬 입력을 반례로 받아들이지 않도록 predicate 첫 줄에서 걸러야 합니다. 위 예의 `if (n == 0) return 0;`이 그 역할입니다. 반대로 정답 코드가 터지는(segfault) 경우는 predicate가 잡을 수 없으니, 그런 버그는 별도 프로세스로 실행해서 종료 코드를 보는 식으로 감싸야 합니다.
- **결과는 "더 줄일 수 없는" 입력이지 "가장 작은" 입력은 아닙니다.** 한 번에 하나씩 바꾸는 탐욕 방식이라 국소 최소에서 멈춥니다. 실무에서는 이 정도로 충분히 작아지는 경우가 대부분입니다.
- **시간 복잡도**: 트리 축소는 한 바퀴에 후보가 O(n)개이고 후보마다 복제가 O(n)이라, 처음 반례가 수천 노드면 느릴 수 있습니다. 애초에 스트레스 테스트를 작은 N부터 돌리는 편이 축소도 빠르고 반례도 읽기 쉽습니다.
- **랜덤 트리의 깊이**: 균등 무작위 트리의 평균 높이는 약 2√(πN)이라 N=100만이어도 수천 수준이고, 재귀로 만들어도 보통 문제없습니다. 다만 아주 드물게 깊은 모양이 나올 수 있으니 N이 매우 크면 스택 크기를 늘려 두는 것이 안전합니다.
- **값 범위를 좁게 잡으면** 중복 값 처리 같은 경계 버그가 더 잘 걸립니다. `random_tree(n, 0, 2)`처럼 범위를 작게 해서도 돌려 보세요.
- 반례를 찾으면 시드를 같이 출력해 두면, 나중에 같은 입력을 그대로 다시 만들 수 있습니다.
