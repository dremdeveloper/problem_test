두 기능을 하나의 C 파일로 정리했습니다. 먼저 설계 포인트를 짧게 설명하고, 바로 컴파일해서 쓸 수 있는 전체 코드를 드리겠습니다.

## 1. 모든 모양이 같은 확률로 나오는 무작위 이진 트리

흔히 쓰는 "왼쪽 서브트리 크기를 0~N-1 중에서 균등하게 고르고 재귀"하는 방식은 균등하지 않습니다. 노드 3개짜리 트리는 모양이 5가지(카탈랑 수 C3 = 5)인데, 이 방식으로 만들면 한쪽으로 쭉 치우친 모양과 균형 잡힌 모양의 확률이 서로 다르게 나옵니다.

제대로 하려면 두 가지 방법이 있습니다.

- **카탈랑 수 가중치 방식**: 왼쪽 크기 k를 `C(k) * C(N-1-k) / C(N)` 확률로 고릅니다. 정확하지만 카탈랑 수가 N = 37 근처에서 64비트 정수를 넘어가서, 큰 N에는 큰 수 연산이 필요합니다.
- **Rémy 알고리즘**: 오버플로 걱정이 없고 O(N)으로 끝납니다. 아래 코드는 이 방식을 씁니다.

Rémy 알고리즘은 "내부 노드 + 빈 자리(리프)"로 이루어진 완전 이진 트리를 한 단계씩 키웁니다.

1. 리프 1개에서 시작합니다.
2. 현재 노드(2i+1개) 중 하나 x를 균등하게 고르고, 왼쪽/오른쪽도 1/2 확률로 고릅니다.
3. x 자리에 새 내부 노드 y를 끼워 넣고, x를 y의 (고른 방향) 자식으로, 새 리프를 반대쪽 자식으로 붙입니다.
4. N번 반복한 뒤 리프를 NULL로 바꾸면, 내부 노드 N개가 이루는 모양이 정확히 균등 분포를 따릅니다.

난수도 중요합니다. `rand() % k`는 편향이 있어서, 균등성을 보장하려면 편향 없는 범위 난수가 필요합니다. 코드에서는 splitmix64와 거절 샘플링(rejection sampling)을 씁니다.

## 2. 반례 자동 축소(shrinking)

방식은 "실패 여부를 알려 주는 함수(predicate)"를 받아서, 입력을 조금씩 줄여 보고 여전히 실패하면 그 작은 입력을 채택하는 탐욕적 반복입니다. 더 이상 줄일 수 없을 때 멈춥니다.

- **정수 배열**: 큰 덩어리부터 잘라 내 보고(길이 n/2, n/4, ..., 1), 그다음 각 값을 0 쪽으로 줄입니다. 값 줄이기는 1씩 빼면 값이 클 때 호출이 수억 번까지 늘 수 있어서, 0을 먼저 시도한 뒤 이분 탐색으로 0에 가장 가까운 실패 값을 찾습니다.
- **이진 트리**: 세 가지 구조 변경을 시도합니다. (a) 트리 전체를 어떤 서브트리 하나로 바꾸기, (b) 어떤 노드를 그 왼쪽 서브트리로 바꾸기, (c) 오른쪽 서브트리로 바꾸기. 리프 삭제는 (b)에 포함됩니다(리프를 NULL인 왼쪽 자식으로 바꾸는 것). 구조가 더 줄지 않으면 각 노드 값을 배열과 같은 방식으로 0 쪽으로 줄입니다.

"같은 오류"인지 판단하는 건 predicate의 몫입니다. 그냥 "정답과 다르면 실패"로 두면 축소 도중에 다른 버그로 미끄러질(slippage) 수 있습니다. 예를 들어 원래는 오답이었는데 줄이다 보니 빈 입력에서 크래시가 나는 버그로 바뀌는 식입니다. 정확히 같은 오류만 원하면 predicate 안에서 "오답의 종류"나 "크래시 시그널 번호"까지 비교하세요.

## 전체 코드

```c
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

/* ============================================================
 * 난수: splitmix64 + 편향 없는 범위 난수
 * ============================================================ */
static uint64_t rng_state = 0x9E3779B97F4A7C15ULL;

void rng_seed(uint64_t seed) { rng_state = seed; }

uint64_t rng_next(void) {
    uint64_t z = (rng_state += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

/* [0, bound) 균등. 2^64 mod bound 보다 작은 값은 버려서 편향 제거 */
uint64_t rng_below(uint64_t bound) {
    uint64_t threshold = ((uint64_t)0 - bound) % bound;
    uint64_t r;
    do { r = rng_next(); } while (r < threshold);
    return r % bound;
}

/* [lo, hi] 균등 */
int rng_range(int lo, int hi) {
    return lo + (int)rng_below((uint64_t)((int64_t)hi - lo + 1));
}

/* ============================================================
 * 이진 트리 기본 함수
 * ============================================================ */
typedef struct Node {
    int val;
    struct Node *left, *right;
} Node;

Node *new_node(int val) {
    Node *p = malloc(sizeof *p);
    if (!p) { perror("malloc"); exit(1); }
    p->val = val;
    p->left = p->right = NULL;
    return p;
}

void free_tree(Node *t) {
    if (!t) return;
    free_tree(t->left);
    free_tree(t->right);
    free(t);
}

Node *clone_tree(const Node *t) {
    if (!t) return NULL;
    Node *c = new_node(t->val);
    c->left = clone_tree(t->left);
    c->right = clone_tree(t->right);
    return c;
}

int count_nodes(const Node *t) {
    return t ? 1 + count_nodes(t->left) + count_nodes(t->right) : 0;
}

/* 출력 형식: 값(왼쪽,오른쪽), 빈 자리는 '.' */
void print_tree(const Node *t) {
    if (!t) { printf("."); return; }
    printf("%d", t->val);
    if (t->left || t->right) {
        printf("(");
        print_tree(t->left);
        printf(",");
        print_tree(t->right);
        printf(")");
    }
}

/* ============================================================
 * 기능 1: 노드 수 n인 균등 무작위 이진 트리 (Rémy 알고리즘)
 *   값은 [lo, hi]에서 무작위로 채움
 * ============================================================ */
Node *random_tree(int n, int lo, int hi) {
    if (n <= 0) return NULL;

    int total = 2 * n + 1;               /* 내부 노드 n개 + 리프 n+1개 */
    int *par = malloc(sizeof(int) * total);
    int *lc  = malloc(sizeof(int) * total);
    int *rc  = malloc(sizeof(int) * total);
    if (!par || !lc || !rc) { perror("malloc"); exit(1); }

    par[0] = -1; lc[0] = rc[0] = -1;     /* 리프 하나로 시작 */
    int root = 0;

    for (int i = 0; i < n; i++) {
        int cnt = 2 * i + 1;             /* 현재 노드 수 */
        int x = (int)rng_below((uint64_t)cnt);
        int y = cnt;                     /* 새 내부 노드 (홀수 번호) */
        int z = cnt + 1;                 /* 새 리프 (짝수 번호) */

        int p = par[x];                  /* y를 x 자리에 끼워 넣기 */
        if (p == -1)          root = y;
        else if (lc[p] == x)  lc[p] = y;
        else                  rc[p] = y;
        par[y] = p;

        if (rng_below(2)) { lc[y] = x; rc[y] = z; }
        else              { lc[y] = z; rc[y] = x; }
        par[x] = y;
        par[z] = y;
        lc[z] = rc[z] = -1;
    }

    /* 홀수 번호 = 실제 노드, 짝수 번호 = 빈 자리(NULL) */
    Node **map = malloc(sizeof(Node *) * total);
    if (!map) { perror("malloc"); exit(1); }
    for (int v = 0; v < total; v++)
        map[v] = (v % 2 == 1) ? new_node(rng_range(lo, hi)) : NULL;
    for (int v = 1; v < total; v += 2) {
        map[v]->left  = map[lc[v]];
        map[v]->right = map[rc[v]];
    }

    Node *t = map[root];
    free(par); free(lc); free(rc); free(map);
    return t;
}

/* BST가 필요하면: 모양만 random_tree로 만들고 중위 순회 순서로 1..n을 채움 */
void assign_inorder(Node *t, int *next) {
    if (!t) return;
    assign_inorder(t->left, next);
    t->val = (*next)++;
    assign_inorder(t->right, next);
}

/* ============================================================
 * 공통: 값 하나를 0 쪽으로 줄이기
 *   *slot은 현재 실패하는 값. 0을 먼저 시도하고, 안 되면 이분 탐색.
 *   (실패가 값에 단조적이면 0에 가장 가까운 실패 값을 찾고,
 *    아니더라도 결과는 항상 실패하는 입력임)
 * ============================================================ */
static int shrink_int(int *slot, int (*still_fails)(void *), void *ctx) {
    int orig = *slot;
    if (orig == 0) return 0;

    *slot = 0;
    if (still_fails(ctx)) return 1;

    long long lo = 0, hi = orig;         /* lo: 통과, hi: 실패 */
    while (llabs(hi - lo) > 1) {
        long long mid = lo + (hi - lo) / 2;
        *slot = (int)mid;
        if (still_fails(ctx)) hi = mid;
        else                  lo = mid;
    }
    *slot = (int)hi;
    return hi != orig;
}

/* ============================================================
 * 기능 2-1: 정수 배열 축소
 *   fails(a, n)이 1이면 "그 오류가 재현됨".
 *   a를 제자리에서 줄이고 새 길이를 반환.
 * ============================================================ */
typedef int (*ArrayPred)(const int *a, int n);

typedef struct { int *a; int n; ArrayPred fails; } ArrayCtx;
static int array_still_fails(void *p) {
    ArrayCtx *c = p;
    return c->fails(c->a, c->n);
}

int shrink_array(int *a, int n, ArrayPred fails) {
    int *buf = malloc(sizeof(int) * (n > 0 ? n : 1));
    if (!buf) { perror("malloc"); exit(1); }

    int progress = 1;
    while (progress) {
        progress = 0;

        /* (1) 덩어리 삭제: 큰 덩어리부터 */
        for (int len = (n / 2 > 0 ? n / 2 : 1); len >= 1; len /= 2) {
            for (int start = 0; start + len <= n; ) {
                int m = 0;
                for (int i = 0; i < n; i++)
                    if (i < start || i >= start + len) buf[m++] = a[i];
                if (fails(buf, m)) {
                    memcpy(a, buf, sizeof(int) * m);
                    n = m;
                    progress = 1;        /* 같은 start에서 다시 시도 */
                } else {
                    start += len;
                }
            }
        }

        /* (2) 값 줄이기 */
        ArrayCtx ctx = { a, n, fails };
        for (int i = 0; i < n; i++)
            if (shrink_int(&a[i], array_still_fails, &ctx)) progress = 1;
    }

    free(buf);
    return n;
}

/* ============================================================
 * 기능 2-2: 이진 트리 축소
 *   fails(root)가 1이면 "그 오류가 재현됨". 축소된 트리를 반환.
 *   원래 root의 소유권은 이 함수로 넘어옴.
 * ============================================================ */
typedef int (*TreePred)(const Node *root);

/* 전위 순회 k번째 노드를 가리키는 링크(부모의 left/right 또는 root 변수) */
static Node **find_link(Node **link, int *k) {
    if (*link == NULL) return NULL;
    if ((*k)-- == 0) return link;
    Node **r = find_link(&(*link)->left, k);
    if (r) return r;
    return find_link(&(*link)->right, k);
}

/* op 0: 트리 전체를 k번 노드의 서브트리로 교체
 * op 1: k번 노드를 그 왼쪽 서브트리로 교체 (리프면 삭제)
 * op 2: k번 노드를 그 오른쪽 서브트리로 교체 */
static Node *make_candidate(const Node *root, int k, int op) {
    Node *c = clone_tree(root);
    int kk = k;
    Node **L = find_link(&c, &kk);
    Node *nd = *L;

    if (op == 0) {
        *L = NULL;
        free_tree(c);
        return nd;
    } else if (op == 1) {
        *L = nd->left;
        nd->left = NULL;
        free_tree(nd);
    } else {
        *L = nd->right;
        nd->right = NULL;
        free_tree(nd);
    }
    return c;
}

typedef struct { Node *root; TreePred fails; } TreeCtx;
static int tree_still_fails(void *p) {
    TreeCtx *c = p;
    return c->fails(c->root);
}

Node *shrink_tree(Node *root, TreePred fails) {
    int progress = 1;
    while (progress) {
        progress = 0;
        int n = count_nodes(root);

        /* (1) 구조 줄이기: 성공하면 처음부터 다시 */
        for (int op = 0; op < 3 && !progress; op++) {
            for (int k = (op == 0 ? 1 : 0); k < n && !progress; k++) {
                Node *c = make_candidate(root, k, op);
                if (fails(c)) {
                    free_tree(root);
                    root = c;
                    progress = 1;
                } else {
                    free_tree(c);
                }
            }
        }
        if (progress) continue;

        /* (2) 값 줄이기 */
        TreeCtx ctx = { root, fails };
        for (int k = 0; k < n; k++) {
            int kk = k;
            Node *nd = *find_link(&root, &kk);
            if (shrink_int(&nd->val, tree_still_fails, &ctx)) progress = 1;
        }
    }
    return root;
}

/* ============================================================
 * 사용 예: 일부러 틀린 풀이를 브루트포스와 비교
 * ============================================================ */

/* 배열 최댓값: 틀린 풀이는 최댓값을 0으로 초기화함 (전부 음수면 틀림) */
static int bad_max(const int *a, int n) {
    int m = 0;
    for (int i = 0; i < n; i++) if (a[i] > m) m = a[i];
    return m;
}
static int brute_max(const int *a, int n) {
    int m = a[0];
    for (int i = 1; i < n; i++) if (a[i] > m) m = a[i];
    return m;
}
static int array_fails(const int *a, int n) {
    if (n == 0) return 0;               /* 문제 조건상 빈 배열은 무효 입력 */
    return bad_max(a, n) != brute_max(a, n);
}

/* 트리 높이: 틀린 풀이는 왼쪽만 봄 */
static int bad_height(const Node *t) {
    return t ? 1 + bad_height(t->left) : 0;
}
static int brute_height(const Node *t) {
    if (!t) return 0;
    int l = brute_height(t->left), r = brute_height(t->right);
    return 1 + (l > r ? l : r);
}
static int tree_fails(const Node *t) {
    if (!t) return 0;
    return bad_height(t) != brute_height(t);
}

static void print_array(const int *a, int n) {
    printf("[");
    for (int i = 0; i < n; i++) printf(i ? ", %d" : "%d", a[i]);
    printf("]\n");
}

int main(void) {
    rng_seed(20261211);

    /* 배열 스트레스 테스트 */
    for (int it = 0; it < 100000; it++) {
        int a[10];
        int n = rng_range(1, 10);
        for (int i = 0; i < n; i++) a[i] = rng_range(-50, 50);
        if (array_fails(a, n)) {
            printf("배열 반례:   "); print_array(a, n);
            n = shrink_array(a, n, array_fails);
            printf("축소 결과:   "); print_array(a, n);
            break;
        }
    }

    /* 트리 스트레스 테스트 */
    for (int it = 0; it < 100000; it++) {
        Node *t = random_tree(rng_range(1, 15), -50, 50);
        if (tree_fails(t)) {
            printf("트리 반례:   "); print_tree(t); printf("\n");
            t = shrink_tree(t, tree_fails);
            printf("축소 결과:   "); print_tree(t); printf("\n");
            free_tree(t);
            break;
        }
        free_tree(t);
    }
    return 0;
}
```

컴파일은 `gcc -O2 -Wall stress.c -o stress` 로 하면 됩니다. 위 예제라면 배열은 `[-1]`, 트리는 `0(.,0)`(루트와 오른쪽 자식 하나)처럼 "버그가 나는 가장 작은 모양"으로 줄어듭니다.

## 쓸 때 주의할 점

1. **predicate는 결정적이어야 합니다.** 같은 입력에 대해 매번 같은 결과를 내야 축소가 제대로 동작합니다. 풀이 안에서 난수나 전역 상태를 쓴다면 호출마다 초기화하세요.
2. **predicate는 입력을 수정하면 안 됩니다.** 트리 축소에서 값 줄이기 단계는 원본 트리를 제자리에서 바꾸면서 predicate를 부르기 때문입니다.
3. **빈 입력과 무효 입력 처리.** 축소 과정에서 빈 배열(n = 0)이나 NULL 트리가 들어갈 수 있습니다. 문제 조건상 허용되지 않는 입력이면 predicate에서 0(재현 안 됨)을 반환하세요. BST처럼 불변 조건이 있는 문제도 마찬가지로, 조건을 깨는 후보는 predicate가 0을 반환하게 하면 축소가 그 방향으로 가지 않습니다.
4. **크래시(세그폴트) 버그를 잡으려면** 같은 프로세스에서 풀이를 부르면 축소기까지 같이 죽습니다. `fork`로 자식 프로세스에서 실행하고 종료 상태를 보면 됩니다.

   ```c
   #include <sys/wait.h>
   #include <unistd.h>

   /* 풀이가 시그널로 죽으면 그 시그널 번호, 정상 종료면 0 */
   int crash_signal(void (*solve)(const int *, int), const int *a, int n) {
       fflush(stdout);
       pid_t pid = fork();
       if (pid == 0) { solve(a, n); _exit(0); }
       int st;
       waitpid(pid, &st, 0);
       return WIFSIGNALED(st) ? WTERMSIG(st) : 0;
   }
   ```

   "같은 오류"를 유지하려면 처음 반례에서 얻은 시그널 번호를 저장해 두고, predicate에서 `crash_signal(...) == 처음_시그널` 일 때만 1을 반환하게 하세요.
5. **성능.** 트리 축소는 후보 하나마다 트리를 복제하므로 최악 O(n^3) 정도입니다. 스트레스 테스트 반례는 보통 노드 수십 개 이하라 문제없지만, 노드 수천 개짜리 반례를 줄여야 한다면 예제처럼 작은 N부터 무작위 테스트를 돌리는 편이 낫습니다. 애초에 작은 입력에서 찾은 반례가 손으로 디버깅하기도 쉽습니다.
6. **균등성 확인.** 의심되면 N = 3으로 10만 번 생성해서 5가지 모양의 빈도를 세 보세요. 각각 약 2만 번씩 나와야 합니다. 같은 방식으로 "왼쪽 크기 균등 선택" 방식과 비교해 보면 차이가 바로 보입니다.
