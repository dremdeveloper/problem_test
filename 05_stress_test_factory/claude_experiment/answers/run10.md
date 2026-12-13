두 기능을 한 파일에 넣은 C 코드입니다. 먼저 어떻게 만들었는지 짧게 설명하고, 이어서 전체 코드와 사용할 때 주의할 점을 적겠습니다.

## 1. 모든 모양이 같은 확률로 나오는 무작위 이진 트리

흔히 쓰는 "왼쪽 서브트리 크기를 0~N-1 중에서 균등하게 고르고 재귀" 방식은 균등하지 않습니다. 이 방식에서는 한쪽으로 치우친 모양이 실제 비율보다 훨씬 자주 나옵니다. 정확하게 하려면 왼쪽 크기 k를 `C(k)·C(N-1-k) / C(N)` 확률(C는 카탈랑 수)로 골라야 하는데, 카탈랑 수는 N이 36을 넘으면 64비트 정수에도 담기지 않습니다.

그래서 **Rémy 알고리즘**을 썼습니다. 생각보다 간단합니다.

- 노드 N개짜리 이진 트리는, 각 빈 자리(NULL)에 리프를 붙인 "내부 노드 N개 + 리프 N+1개짜리 꽉 찬 이진 트리"와 1:1로 대응합니다.
- 리프 하나에서 시작해서, N번 동안 다음을 반복합니다.
  1. 지금 트리의 노드(내부 노드와 리프 모두, 2k+1개) 중 하나 x를 균등하게 고릅니다.
  2. 새 내부 노드 a와 새 리프 b를 만들고, x가 있던 자리에 a를 끼웁니다.
  3. 동전을 던져서 x를 a의 왼쪽 자식, b를 오른쪽 자식으로 두거나 반대로 둡니다.
- 마지막에 리프를 모두 떼어 내면 노드 N개짜리 이진 트리가 남습니다.

실행 경로는 모두 `2·1 × 2·3 × … × 2·(2N-1) = (2N)!/N!`가지이고, 어떤 모양이든 정확히 `(N+1)!`가지 경로로 만들어집니다. 그래서 C(N)가지 모양이 모두 같은 확률로 나옵니다. 큰 수를 계산할 필요가 없고 시간도 O(N)입니다.

난수는 `rand()` 대신 시드를 고정할 수 있는 splitmix64를 썼습니다. 스트레스 테스트에서는 반례가 나온 시드를 기록해 두어야 같은 입력을 다시 만들 수 있기 때문입니다.

## 2. 반례를 자동으로 줄이기 (shrinking)

"이 입력에서 버그가 나는가?"를 판정하는 함수(술어, predicate)를 사용자가 넘기면, 그 판정이 계속 참으로 유지되는 범위 안에서 입력을 조금씩 줄여 나갑니다. 줄인 후보가 여전히 실패할 때만 받아들이므로, 결과는 언제나 실제로 실패하는 입력입니다.

**배열**
1. 덩어리 지우기: 배열 전체, 절반, 1/4, … 1칸 크기의 구간을 차례로 지워 봅니다. delta debugging(ddmin)과 같은 발상입니다.
2. 값 줄이기: 각 원소를 0으로 바꿔 보고, 음수이면 같은 크기의 양수로 바꿔 보고, 그다음 절댓값을 이분 탐색으로 최대한 줄입니다. 1씩 줄이면 값이 클 때 수십만 번을 호출할 수 있어서 이분 탐색을 썼습니다.
3. 더는 바뀌지 않을 때까지 1과 2를 반복합니다.

**이진 트리**
1. 구조 줄이기: 루트에 가까운 자리부터 각 "자식 포인터 칸"마다 다음을 시도합니다.
   - 그 서브트리를 통째로 지우기 (칸을 NULL로 만들기)
   - 그 노드를 왼쪽 자식으로 대체하기 (노드와 오른쪽 서브트리는 버림)
   - 그 노드를 오른쪽 자식으로 대체하기
   루트 칸에서 대체가 일어나면 "서브트리 하나만 남기기"가 되므로, 깊은 곳에 숨은 반례도 위로 끌어올릴 수 있습니다.
2. 값 줄이기: 배열과 같은 방법으로 각 노드 값을 줄입니다.
3. 더는 바뀌지 않을 때까지 반복합니다.

## 전체 코드

```c
/* stress_tools.c
 * gcc -O2 -Wall -o stress_tools stress_tools.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <limits.h>

/* =========================================================
 * 0. 난수 (splitmix64, 시드 고정 가능)
 * ========================================================= */
static uint64_t rng_state = 0x123456789ABCDEFULL;

void rng_seed(uint64_t seed) { rng_state = seed; }

uint64_t rng_next(void)
{
    uint64_t z = (rng_state += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

/* [0, n) 범위에서 균등. 나머지 연산의 편향을 거절 샘플링으로 없앤다. */
uint64_t rng_below(uint64_t n)
{
    uint64_t limit = UINT64_MAX - UINT64_MAX % n;
    uint64_t x;
    do {
        x = rng_next();
    } while (x >= limit);
    return x % n;
}

/* [lo, hi] 범위에서 균등 */
int rng_range(int lo, int hi)
{
    long long span = (long long)hi - lo + 1;
    return (int)((long long)lo + (long long)rng_below((uint64_t)span));
}

/* =========================================================
 * 1. 이진 트리 기본 도구
 * ========================================================= */
typedef struct TreeNode {
    int val;
    struct TreeNode *left, *right;
} TreeNode;

TreeNode *new_node(int val)
{
    TreeNode *t = malloc(sizeof *t);
    if (!t) { perror("malloc"); exit(1); }
    t->val = val;
    t->left = t->right = NULL;
    return t;
}

/* 재귀 없이 해제: 왼쪽 자식이 있으면 오른쪽으로 회전해서 없앤 뒤 내려간다.
 * 한쪽으로 길게 늘어진 트리에서도 스택 걱정이 없다. */
void free_tree(TreeNode *t)
{
    while (t) {
        if (t->left) {
            TreeNode *l = t->left;
            t->left = l->right;
            l->right = t;
            t = l;
        } else {
            TreeNode *r = t->right;
            free(t);
            t = r;
        }
    }
}

int tree_size(const TreeNode *t)
{
    return t ? 1 + tree_size(t->left) + tree_size(t->right) : 0;
}

/* LeetCode 형식 레벨 순서 출력: [1,null,2] */
void print_tree(const TreeNode *root)
{
    int n = tree_size(root);
    const TreeNode **q = malloc(sizeof *q * (2 * n + 1));
    if (!q) { perror("malloc"); exit(1); }
    int len = 0;
    q[len++] = root;
    for (int i = 0; i < len; i++)
        if (q[i]) {
            q[len++] = q[i]->left;
            q[len++] = q[i]->right;
        }
    while (len > 0 && q[len - 1] == NULL) len--;   /* 끝의 null은 생략 */

    printf("[");
    for (int i = 0; i < len; i++) {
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
    for (int i = 0; i < n; i++) printf("%s%d", i ? "," : "", a[i]);
    printf("]\n");
}

/* =========================================================
 * 2. 무작위 이진 트리 (Rémy 알고리즘)
 *    노드 n개짜리 모든 모양(카탈랑 수 C(n)가지)이 같은 확률로 나온다.
 *    노드 값은 [lo, hi]에서 무작위.
 * ========================================================= */
TreeNode *random_tree(int n, int lo, int hi)
{
    if (n <= 0) return NULL;

    int total = 2 * n + 1;               /* 내부 노드 n개 + 리프 n+1개 */
    int *L = malloc(sizeof(int) * total);
    int *R = malloc(sizeof(int) * total);
    int *P = malloc(sizeof(int) * total);
    TreeNode **node = calloc(total, sizeof *node);
    if (!L || !R || !P || !node) { perror("malloc"); exit(1); }

    /* 처음에는 리프(0번) 하나뿐 */
    L[0] = R[0] = P[0] = -1;
    int root = 0;

    for (int k = 0; k < n; k++) {
        int cnt = 2 * k + 1;             /* 지금 트리의 노드 수 */
        int x = (int)rng_below((uint64_t)cnt);
        int a = cnt;                     /* 새 내부 노드 (항상 홀수 번호) */
        int b = cnt + 1;                 /* 새 리프 (항상 짝수 번호) */

        /* x가 있던 자리에 a를 끼운다 */
        int p = P[x];
        if (p < 0)            root = a;
        else if (L[p] == x)   L[p] = a;
        else                  R[p] = a;
        P[a] = p;

        /* x와 b를 a의 자식으로. 좌우는 동전 던지기 */
        if (rng_next() & 1) { L[a] = x; R[a] = b; }
        else                { L[a] = b; R[a] = x; }
        P[x] = a;
        P[b] = a;
        L[b] = R[b] = -1;
    }

    /* 리프를 떼어 내고 내부 노드(홀수 번호)만 실제 노드로 만든다 */
    for (int i = 1; i < total; i += 2)
        node[i] = new_node(rng_range(lo, hi));
    for (int i = 1; i < total; i += 2) {
        node[i]->left  = node[L[i]];     /* 자식이 리프면 NULL */
        node[i]->right = node[R[i]];
    }
    TreeNode *res = node[root];

    free(L); free(R); free(P); free(node);
    return res;
}

/* BST가 필요하면: random_tree로 모양을 만든 뒤 중위 순회로 1..n을 채운다.
 *   int next = 1; fill_inorder(t, &next);                                  */
void fill_inorder(TreeNode *t, int *next)
{
    if (!t) return;
    fill_inorder(t->left, next);
    t->val = (*next)++;
    fill_inorder(t->right, next);
}

/* =========================================================
 * 3. 반례 줄이기 공통: 정수 하나를 0 쪽으로 줄이기
 *    retest()는 현재 상태로 술어를 다시 돌려서 "여전히 실패하면 1".
 *    실패가 유지되는 값만 남긴다. 값이 바뀌었으면 1을 돌려준다.
 * ========================================================= */
typedef int (*retest_fn)(void *env);

static int shrink_int(int *slot, retest_fn retest, void *env)
{
    int orig = *slot;
    if (orig == 0) return 0;

    /* 1) 0으로 */
    *slot = 0;
    if (retest(env)) return 1;

    /* 2) 음수면 같은 크기의 양수로 */
    int sign = orig < 0 ? -1 : 1;
    if (orig < 0 && orig != INT_MIN) {
        *slot = -orig;
        if (retest(env)) sign = 1;
    }

    /* 3) 절댓값 이분 탐색: lo는 실패 안 함(0), hi는 실패함 */
    long long lo = 0;
    long long hi = orig < 0 ? -(long long)orig : (long long)orig;
    while (hi - lo > 1) {
        long long mid = lo + (hi - lo) / 2;
        *slot = (int)(sign * mid);
        if (retest(env)) hi = mid;
        else             lo = mid;
    }
    *slot = (int)(sign * hi);
    return *slot != orig;
}

/* =========================================================
 * 4. 배열 반례 줄이기
 *    fails(a, n, ctx): 이 입력에서 "같은 오류"가 나면 1
 *    a를 제자리에서 줄이고, 줄어든 길이를 돌려준다.
 * ========================================================= */
typedef int (*array_pred)(const int *a, int n, void *ctx);

typedef struct {
    int *a;
    int n;
    array_pred fails;
    void *ctx;
} ArrayEnv;

static int array_retest(void *e)
{
    ArrayEnv *v = e;
    return v->fails(v->a, v->n, v->ctx);
}

int shrink_array(int *a, int n, array_pred fails, void *ctx)
{
    if (!fails(a, n, ctx)) {
        fprintf(stderr, "shrink_array: 처음 입력이 실패하지 않습니다\n");
        return n;
    }

    int *buf = malloc(sizeof(int) * (n > 0 ? n : 1));
    if (!buf) { perror("malloc"); exit(1); }

    int changed = 1;
    while (changed) {
        changed = 0;

        /* (1) 덩어리 지우기: 전체 -> 절반 -> 1/4 -> ... -> 1칸 */
        for (int chunk = n; chunk >= 1; chunk /= 2) {
            int start = 0;
            while (start < n) {
                int len = (start + chunk <= n) ? chunk : n - start;
                int m = 0;
                for (int i = 0; i < start; i++)       buf[m++] = a[i];
                for (int i = start + len; i < n; i++) buf[m++] = a[i];

                if (fails(buf, m, ctx)) {        /* 지워도 실패 -> 채택 */
                    memcpy(a, buf, sizeof(int) * m);
                    n = m;
                    changed = 1;                 /* start는 그대로 두고 다시 시도 */
                } else {
                    start += len;
                }
            }
        }

        /* (2) 값 줄이기 */
        ArrayEnv env = { a, n, fails, ctx };
        for (int i = 0; i < n; i++)
            if (shrink_int(&a[i], array_retest, &env))
                changed = 1;
    }

    free(buf);
    return n;
}

/* =========================================================
 * 5. 이진 트리 반례 줄이기
 *    fails(root, ctx): 이 트리에서 "같은 오류"가 나면 1 (트리를 바꾸면 안 됨)
 *    *root를 제자리에서 줄인다. 버린 노드는 해제한다.
 * ========================================================= */
typedef int (*tree_pred)(const TreeNode *root, void *ctx);

typedef struct {
    TreeNode ***v;
    int n, cap;
} SlotVec;

static void slot_push(SlotVec *s, TreeNode **p)
{
    if (s->n == s->cap) {
        s->cap = s->cap ? s->cap * 2 : 16;
        s->v = realloc(s->v, sizeof *s->v * s->cap);
        if (!s->v) { perror("realloc"); exit(1); }
    }
    s->v[s->n++] = p;
}

/* 노드를 가리키는 "포인터 칸"(&root, &x->left, &x->right)을 전위 순서로 모은다.
 * 루트에 가까운 칸이 먼저 나오므로 큰 덩어리부터 지워 보게 된다. */
static void collect_slots(SlotVec *s, TreeNode **slot)
{
    if (!*slot) return;
    slot_push(s, slot);
    collect_slots(s, &(*slot)->left);
    collect_slots(s, &(*slot)->right);
}

/* 구조를 한 번 줄여 본다. 성공하면 1 (호출한 쪽에서 다시 부른다) */
static int tree_struct_step(TreeNode **root, tree_pred fails, void *ctx)
{
    SlotVec s = { 0 };
    collect_slots(&s, root);

    int changed = 0;
    for (int i = 0; i < s.n; i++) {
        TreeNode **slot = s.v[i];
        TreeNode *c = *slot;

        /* (a) 서브트리 통째로 지우기 */
        *slot = NULL;
        if (fails(*root, ctx)) {
            free_tree(c);
            changed = 1;
            break;
        }

        /* (b) c를 왼쪽 자식으로 대체 (c와 오른쪽 서브트리는 버림) */
        if (c->left) {
            *slot = c->left;
            if (fails(*root, ctx)) {
                c->left = NULL;
                free_tree(c);
                changed = 1;
                break;
            }
        }

        /* (c) c를 오른쪽 자식으로 대체 (c와 왼쪽 서브트리는 버림) */
        if (c->right) {
            *slot = c->right;
            if (fails(*root, ctx)) {
                c->right = NULL;
                free_tree(c);
                changed = 1;
                break;
            }
        }

        *slot = c;   /* 모두 실패하지 않았으면 원래대로 */
    }

    free(s.v);
    return changed;
}

typedef struct {
    TreeNode **root;
    tree_pred fails;
    void *ctx;
} TreeEnv;

static int tree_retest(void *e)
{
    TreeEnv *v = e;
    return v->fails(*v->root, v->ctx);
}

void shrink_tree(TreeNode **root, tree_pred fails, void *ctx)
{
    if (!fails(*root, ctx)) {
        fprintf(stderr, "shrink_tree: 처음 입력이 실패하지 않습니다\n");
        return;
    }

    int changed = 1;
    while (changed) {
        changed = 0;

        /* (1) 구조 줄이기: 더 못 줄일 때까지 */
        while (tree_struct_step(root, fails, ctx))
            changed = 1;

        /* (2) 값 줄이기 (구조는 그대로이므로 칸 목록이 유효하다) */
        SlotVec s = { 0 };
        collect_slots(&s, root);
        TreeEnv env = { root, fails, ctx };
        for (int i = 0; i < s.n; i++)
            if (shrink_int(&(*s.v[i])->val, tree_retest, &env))
                changed = 1;
        free(s.v);
    }
}

/* =========================================================
 * 6. 사용 예시
 * ========================================================= */

/* 예시 1 (배열): 최댓값을 0에서 시작하는 버그 -> 전부 음수면 틀린다 */
static int max_wrong(const int *a, int n)
{
    int m = 0;
    for (int i = 0; i < n; i++) if (a[i] > m) m = a[i];
    return m;
}

static int max_right(const int *a, int n)
{
    int m = a[0];
    for (int i = 1; i < n; i++) if (a[i] > m) m = a[i];
    return m;
}

static int array_fails(const int *a, int n, void *ctx)
{
    (void)ctx;
    if (n < 1) return 0;          /* 문제 조건(n >= 1) 밖의 입력은 "실패 아님" */
    return max_wrong(a, n) != max_right(a, n);
}

/* 예시 2 (트리): 리프를 셀 때 오른쪽 자식 확인을 빠뜨린 버그 */
static int leaves_wrong(const TreeNode *t)
{
    if (!t) return 0;
    if (!t->left) return 1 + leaves_wrong(t->right);   /* 버그 */
    return leaves_wrong(t->left) + leaves_wrong(t->right);
}

static int leaves_right(const TreeNode *t)
{
    if (!t) return 0;
    if (!t->left && !t->right) return 1;
    return leaves_right(t->left) + leaves_right(t->right);
}

static int tree_fails(const TreeNode *t, void *ctx)
{
    (void)ctx;
    return leaves_wrong(t) != leaves_right(t);
}

int main(void)
{
    /* 배열 스트레스 테스트 */
    for (int seed = 1; seed <= 100000; seed++) {
        rng_seed((uint64_t)seed);
        int a[8];
        int n = rng_range(1, 8);
        for (int i = 0; i < n; i++) a[i] = rng_range(-50, 50);

        if (array_fails(a, n, NULL)) {
            printf("배열 반례 (seed %d): ", seed);
            print_array(a, n);
            n = shrink_array(a, n, array_fails, NULL);
            printf("줄인 반례: ");
            print_array(a, n);
            break;
        }
    }

    /* 트리 스트레스 테스트 */
    for (int seed = 1; seed <= 100000; seed++) {
        rng_seed((uint64_t)seed);
        TreeNode *t = random_tree(rng_range(1, 10), -50, 50);

        if (tree_fails(t, NULL)) {
            printf("트리 반례 (seed %d): ", seed);
            print_tree(t);
            shrink_tree(&t, tree_fails, NULL);
            printf("줄인 반례: ");
            print_tree(t);
            free_tree(t);
            break;
        }
        free_tree(t);
    }
    return 0;
}
```

이 예시에서 배열은 `[-1]`로, 트리는 `[0,null,0]`(오른쪽 자식만 있는 노드 2개)로 줄어듭니다. 두 버그를 드러내는 가장 작은 입력이 바로 이것입니다.

## 쓸 때 주의할 점

**1. 술어 함수는 문제 조건을 벗어난 입력에 0을 돌려주어야 합니다.**
줄이는 과정에서 빈 배열, 빈 트리(NULL), 0이나 음수 같은 값이 후보로 들어옵니다. 문제에서 "N ≥ 1", "값은 1 이상" 같은 조건이 있다면 술어 맨 앞에서 그런 입력은 `return 0;`으로 거르세요. 그렇지 않으면 조건 밖의 입력으로 줄어들어서 의미 없는 반례가 나옵니다.

**2. "같은 오류"인지를 술어에서 확인하세요.**
"정답과 다르면 실패"만 보면 줄이는 도중에 다른 버그로 옮겨 갈 수 있습니다. 예를 들어 처음 반례는 오답이었는데 줄이다 보니 배열 범위를 벗어나는 다른 버그로 바뀌는 식입니다. 기대값보다 크게 틀리는지 작게 틀리는지, 어떤 시그널로 죽는지처럼 오류의 종류까지 비교하면 같은 버그에 머물게 됩니다.

**3. 크래시나 무한 루프를 잡으려면 자식 프로세스에서 돌리세요.** (리눅스, macOS)

```c
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>

void my_solution(const int *a, int n);   /* 테스트할 함수 */

/* 같은 오류 = SIGSEGV로 죽음. 2초가 넘으면 SIGALRM으로 죽는다. */
static int segv_fails(const int *a, int n, void *ctx)
{
    (void)ctx;
    pid_t pid = fork();
    if (pid == 0) {
        alarm(2);
        my_solution(a, n);
        _exit(0);
    }
    int st;
    waitpid(pid, &st, 0);
    return WIFSIGNALED(st) && WTERMSIG(st) == SIGSEGV;
}
```

무한 루프를 잡고 싶다면 조건을 `WTERMSIG(st) == SIGALRM`으로 바꾸면 됩니다.

**4. 결과는 "1-최소"입니다.**
결과는 어떤 덩어리나 노드를 하나 더 지워도, 어떤 값을 더 줄여도 오류가 사라지는 상태입니다. 전역 최소(가능한 반례 중 가장 작은 것)까지 보장하지는 않지만, 실제로는 거의 항상 손으로 분석하기 충분할 만큼 작아집니다.

**5. 속도.**
트리 쪽은 한 번 줄일 때마다 처음부터 다시 훑기 때문에, 최악의 경우 술어 호출 횟수가 노드 수의 제곱 정도입니다. 스트레스 테스트에서 쓰는 수십~수백 개 크기에서는 문제가 없습니다. 반례가 나오면 바로 줄이지 말고, 랜덤 입력 크기를 작게 잡아서 처음부터 작은 반례를 찾는 쪽이 보통 더 빠릅니다.

**6. 재귀 깊이.**
`tree_size`, `collect_slots`, `print_tree`의 크기 계산은 재귀입니다. 무작위로 만든 트리는 높이가 대략 √N 정도라 괜찮지만, 노드 수십만 개짜리 일자 트리를 직접 넣는다면 스택 크기를 확인하세요. `free_tree`는 재귀 없이 짰습니다.

**7. 균등한지 직접 확인해 보고 싶다면**
N=3으로 `random_tree`를 10만 번 돌려서 모양별로 세어 보세요. 모양은 5가지(카탈랑 수 C(3)=5)이고, 각각 약 20%씩 나와야 합니다. N=4라면 14가지 모양이 각각 약 7.1%씩 나옵니다.
