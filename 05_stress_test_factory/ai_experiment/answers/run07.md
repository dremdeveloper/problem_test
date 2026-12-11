두 기능을 하나의 C 파일로 정리했습니다. 먼저 핵심 아이디어를 설명하고, 그다음 전체 코드와 사용법을 드리겠습니다.

---

## 1. 균등한 무작위 이진 트리 만들기

### 흔히 쓰는 방법이 균등하지 않은 이유

- **무작위 값을 BST에 차례로 넣기**: 균형 잡힌 모양이 훨씬 자주 나옵니다. N=3이면 모양 5가지 중 "루트 + 양쪽 자식" 모양이 1/3 확률로 나오지만, 균등하려면 1/5이어야 합니다.
- **왼쪽 서브트리 크기를 0..N-1에서 균등하게 고르고 재귀**: 이 방법도 균등하지 않습니다. 왼쪽 크기가 k일 확률은 균등하게 1/N이 아니라 `C(k) * C(N-1-k) / C(N)`이어야 합니다. 여기서 C는 카탈랑 수입니다.

노드가 N개인 이진 트리 모양은 카탈랑 수 `C(N) = (2N)! / ((N+1)! N!)`개입니다. 이 모양들이 모두 같은 확률로 나와야 합니다.

### 사용한 방법: 사이클 보조정리(cycle lemma)

노드 N개인 이진 트리에 빈 자리(NULL) N+1개를 붙이고 전위 순회하면서 노드는 `+1`, NULL은 `-1`로 적으면 길이 2N+1인 수열이 됩니다. 이 수열에는 다음 성질이 있습니다.

- 마지막 원소 전까지 누적합이 항상 0 이상이고, 마지막에 처음으로 -1이 됩니다.
- 이런 수열과 이진 트리 모양은 일대일로 대응합니다.

사이클 보조정리에 따르면, `+1` N개와 `-1` N+1개를 아무렇게나 섞은 수열을 회전시킨 2N+1가지 결과 중에서 **정확히 하나만** 위 성질을 만족합니다. 그래서 다음 순서로 만들면 됩니다.

1. `+1` N개와 `-1` N+1개를 피셔-예이츠 셔플로 균등하게 섞습니다.
2. 누적합이 **처음으로** 최솟값에 닿는 위치 바로 다음부터 시작하도록 회전합니다.
3. 회전한 수열을 전위 순회 순서로 읽어 트리를 만듭니다.

섞인 수열 `(2N+1)! / (N!(N+1)!)`가지가 각 모양에 정확히 2N+1개씩 대응하므로 모든 모양이 같은 확률로 나옵니다. 시간과 메모리 모두 O(N)이고, 카탈랑 수를 직접 계산하지 않으므로 N이 커도 오버플로가 없습니다. 트리를 만드는 과정도 재귀 대신 명시적 스택을 써서 N이 커도 스택 오버플로가 나지 않습니다.

> 참고로 같은 목적의 다른 방법으로 Rémy 알고리즘(O(N))이나 카탈랑 수 확률로 왼쪽 크기를 고르는 DP 방식이 있습니다. DP 방식은 N이 35 정도만 넘어도 64비트 정수로 카탈랑 수를 담을 수 없어서 큰 수 처리가 필요합니다.

난수는 `rand()` 대신 splitmix64를 쓰고, `% bound`에서 생기는 편향을 없애려고 거부 샘플링을 넣었습니다. `rand()`는 구현에 따라 RAND_MAX가 32767밖에 안 되어 균등성이 깨질 수 있습니다.

---

## 2. 반례 자동 축소(shrinking)

### "같은 오류"를 판단하는 방법

검사 함수가 0/1이 아니라 **오류 종류 번호**를 돌려주게 했습니다.

- `0`: 정상(오류 없음)
- `0이 아닌 값`: 오류 종류 (예: 1 = 오답, 100+시그널 번호 = 크래시)

축소기는 처음 반례의 번호를 기억해 두고, 줄인 입력이 **같은 번호**를 낼 때만 그 입력을 받아들입니다. 그래서 "오답이던 반례가 줄이다 보니 크래시로 바뀌는" 일이 생기지 않습니다.

### 배열 축소 전략

1. **구간 삭제**: 길이 n, n/2, n/4, …, 1인 구간을 차례로 지워 봅니다. 지워도 같은 오류가 나면 그대로 둡니다.
2. **값 줄이기**: 각 원소를 0 쪽으로 줄여 봅니다. 후보는 `0`, `v/2`, `3v/4`, …, `v∓1` 순서입니다.
3. 더 이상 바뀌는 것이 없을 때까지 1~2를 반복합니다.

### 트리 축소 전략

1. **서브트리 잘라내기**: 어떤 노드의 서브트리 전체를 NULL로 바꿔 봅니다.
2. **자식 끌어올리기**: 어떤 노드를 그 노드의 왼쪽 또는 오른쪽 자식으로 대체해 봅니다. 노드 하나와 반대쪽 서브트리가 사라집니다.
3. **값 줄이기**: 배열과 같은 방식입니다.
4. 더 이상 바뀌는 것이 없을 때까지 반복합니다.

트리는 제자리에서 바꿔 보고, 실패하면 포인터를 원래대로 되돌립니다. 그래서 후보마다 트리를 복사할 필요가 없습니다.

---

## 3. 전체 코드

```c
/* stress_tools.c
 * 1) 노드 수 N인 이진 트리 모양을 균등하게 생성
 * 2) 정수 배열 / 이진 트리 반례 자동 축소
 *
 * 빌드: gcc -O2 -Wall -o stress_tools stress_tools.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>

/* ============================================================
 * 난수 (splitmix64 + 편향 없는 범위 난수)
 * ============================================================ */
static uint64_t rng_state = 0x123456789ABCDEFULL;

void rng_seed(uint64_t seed) { rng_state = seed; }

static uint64_t rng_next(void)
{
    uint64_t z = (rng_state += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

/* [0, bound) 범위의 균등 난수, bound > 0 */
static uint64_t rng_below(uint64_t bound)
{
    uint64_t threshold = (0 - bound) % bound; /* 2^64 mod bound */
    for (;;) {
        uint64_t r = rng_next();
        if (r >= threshold)
            return r % bound;
    }
}

/* [lo, hi] 범위의 균등 난수 */
int rand_int(int lo, int hi)
{
    uint64_t span = (uint64_t)((int64_t)hi - (int64_t)lo) + 1;
    return (int)((int64_t)lo + (int64_t)rng_below(span));
}

/* ============================================================
 * 이진 트리 기본 함수
 * ============================================================ */
typedef struct Node {
    int val;
    struct Node *left, *right;
} Node;

static Node *new_node(int val)
{
    Node *x = malloc(sizeof *x);
    if (!x) { perror("malloc"); exit(1); }
    x->val = val;
    x->left = x->right = NULL;
    return x;
}

void free_tree(Node *t)
{
    if (!t) return;
    free_tree(t->left);
    free_tree(t->right);
    free(t);
}

int count_nodes(const Node *t)
{
    return t ? 1 + count_nodes(t->left) + count_nodes(t->right) : 0;
}

/* 출력 형식: 값(왼쪽,오른쪽), 빈 자리는 '-' , 잎 노드는 값만 */
static void print_tree_rec(const Node *t)
{
    if (!t) { printf("-"); return; }
    printf("%d", t->val);
    if (t->left || t->right) {
        printf("(");
        print_tree_rec(t->left);
        printf(",");
        print_tree_rec(t->right);
        printf(")");
    }
}

void print_tree(const Node *t)
{
    print_tree_rec(t);
    printf("\n");
}

void print_array(const int *a, int n)
{
    printf("[");
    for (int i = 0; i < n; i++)
        printf("%s%d", i ? ", " : "", a[i]);
    printf("]\n");
}

/* ============================================================
 * 1) 균등한 무작위 이진 트리
 *    노드 수 n인 모든 모양이 같은 확률(1 / 카탈랑수)로 나온다.
 *    각 노드 값은 [vmin, vmax]에서 균등하게 뽑는다.
 * ============================================================ */
Node *random_tree(int n, int vmin, int vmax)
{
    if (n <= 0) return NULL;

    int m = 2 * n + 1;                 /* 노드 n개 + 빈 자리 n+1개 */
    signed char *seq = malloc(m);
    Node ***stack = malloc(sizeof(Node **) * (n + 2));
    if (!seq || !stack) { perror("malloc"); exit(1); }

    /* +1 n개, -1 n+1개를 만들고 균등하게 섞는다 (피셔-예이츠) */
    for (int i = 0; i < m; i++)
        seq[i] = (i < n) ? 1 : -1;
    for (int i = m - 1; i > 0; i--) {
        int j = (int)rng_below((uint64_t)i + 1);
        signed char tmp = seq[i]; seq[i] = seq[j]; seq[j] = tmp;
    }

    /* 사이클 보조정리: 누적합이 처음으로 최솟값에 닿는 위치 다음부터 읽으면
     * 마지막 원소 전까지 누적합이 0 이상인 유일한 회전이 된다. */
    int sum = 0, minsum = 0, minpos = -1;
    for (int i = 0; i < m; i++) {
        sum += seq[i];
        if (minpos < 0 || sum < minsum) {
            minsum = sum;
            minpos = i;
        }
    }
    int start = (minpos + 1) % m;

    /* 전위 순회 순서로 해석: +1이면 노드, -1이면 NULL.
     * 스택에는 "아직 채우지 않은 자식 포인터 자리"를 넣는다. */
    Node *root = NULL;
    int top = 0;
    stack[top++] = &root;
    for (int k = 0; k < m; k++) {
        Node **slot = stack[--top];
        if (seq[(start + k) % m] > 0) {
            Node *x = new_node(rand_int(vmin, vmax));
            *slot = x;
            stack[top++] = &x->right;   /* 왼쪽을 먼저 채우도록 오른쪽을 먼저 넣는다 */
            stack[top++] = &x->left;
        } else {
            *slot = NULL;
        }
    }

    free(seq);
    free(stack);
    return root;
}

/* ============================================================
 * 2) 반례 축소
 *    검사 함수 반환값: 0 = 정상, 0이 아닌 값 = 오류 종류
 *    축소 중에는 "처음과 같은 오류 종류"가 나오는 입력만 받아들인다.
 *    입력 조건(예: n >= 1, 값 범위, 정렬 여부)을 어기는 입력에는
 *    검사 함수가 0을 돌려주도록 만들어야 한다.
 * ============================================================ */
typedef int (*StillFails)(void *ctx);

/* *v를 0 쪽으로 줄여 본다. 후보 순서: 0, v/2, 3v/4, ..., v-1(부호 방향) */
static int shrink_value(int *v, StillFails still_fails, void *ctx)
{
    int improved = 0;
    for (;;) {
        int orig = *v;
        int moved = 0;
        if (orig == 0) break;
        long long d = orig;
        while (d != 0) {
            *v = (int)((long long)orig - d);
            if (still_fails(ctx)) { moved = 1; improved = 1; break; }
            d /= 2;
        }
        if (!moved) { *v = orig; break; }
    }
    return improved;
}

/* ---------- 정수 배열 축소 ---------- */
typedef int (*ArrayCheck)(const int *a, int n);

typedef struct {
    const int *a;
    const int *n;
    ArrayCheck check;
    int target;
} ArrayCtx;

static int array_still_fails(void *p)
{
    ArrayCtx *c = p;
    return c->check(c->a, *c->n) == c->target;
}

/* a[0..n)를 제자리에서 줄이고, 줄어든 길이를 돌려준다. */
int shrink_array(int *a, int n, ArrayCheck check)
{
    int target = check(a, n);
    if (target == 0) {
        fprintf(stderr, "shrink_array: 처음 입력이 실패하지 않습니다.\n");
        return n;
    }

    int *tmp = malloc(sizeof(int) * (n > 0 ? n : 1));
    if (!tmp) { perror("malloc"); exit(1); }

    int progress = 1;
    while (progress) {
        progress = 0;

        /* (1) 길이 len인 구간 지우기: n, n/2, ..., 1 */
        for (int len = n; len >= 1; len /= 2) {
            for (int i = 0; i + len <= n; ) {
                int m = n - len;
                memcpy(tmp, a, sizeof(int) * i);
                memcpy(tmp + i, a + i + len, sizeof(int) * (n - i - len));
                if (check(tmp, m) == target) {
                    memcpy(a, tmp, sizeof(int) * m);
                    n = m;
                    progress = 1;      /* 같은 i에서 다시 시도 */
                } else {
                    i += len;
                }
            }
        }

        /* (2) 값을 0 쪽으로 줄이기 */
        ArrayCtx ctx = { a, &n, check, target };
        for (int i = 0; i < n; i++)
            if (shrink_value(&a[i], array_still_fails, &ctx))
                progress = 1;
    }

    free(tmp);
    return n;
}

/* ---------- 이진 트리 축소 ---------- */
typedef int (*TreeCheck)(const Node *root);

typedef struct {
    Node **rootp;
    TreeCheck check;
    int target;
} TreeCtx;

static int tree_still_fails(void *p)
{
    TreeCtx *c = p;
    return c->check(*c->rootp) == c->target;
}

/* NULL이 아닌 자식 포인터 자리(루트 포함)를 전위 순서로 모은다. */
static void collect_slots(Node **slot, Node ***out, int *cnt)
{
    if (!*slot) return;
    out[(*cnt)++] = slot;
    collect_slots(&(*slot)->left, out, cnt);
    collect_slots(&(*slot)->right, out, cnt);
}

/* *rootp 트리를 제자리에서 줄인다. */
void shrink_tree(Node **rootp, TreeCheck check)
{
    int target = check(*rootp);
    if (target == 0) {
        fprintf(stderr, "shrink_tree: 처음 입력이 실패하지 않습니다.\n");
        return;
    }

    int progress = 1;
    while (progress) {
        progress = 0;

        int cap = count_nodes(*rootp);
        Node ***slots = malloc(sizeof(Node **) * (cap > 0 ? cap : 1));
        if (!slots) { perror("malloc"); exit(1); }
        int cnt = 0;
        collect_slots(rootp, slots, &cnt);

        /* (1) 서브트리 통째로 잘라내기 */
        for (int k = 0; k < cnt; ) {
            Node **slot = slots[k];
            Node *sub = *slot;
            *slot = NULL;
            if (check(*rootp) == target) {
                free_tree(sub);
                progress = 1;
                cnt = 0;
                collect_slots(rootp, slots, &cnt);  /* k는 그대로: 다음 노드가 k번이 됨 */
            } else {
                *slot = sub;                         /* 되돌리기 */
                k++;
            }
        }

        /* (2) 노드를 자식 하나로 대체하기 (반대쪽 서브트리는 버림) */
        for (int k = 0; k < cnt; ) {
            Node **slot = slots[k];
            Node *x = *slot;
            int done = 0;
            for (int side = 0; side < 2 && !done; side++) {
                Node *keep = side == 0 ? x->left : x->right;
                Node *drop = side == 0 ? x->right : x->left;
                if (!keep) continue;
                *slot = keep;
                if (check(*rootp) == target) {
                    free_tree(drop);
                    free(x);
                    done = 1;
                } else {
                    *slot = x;                       /* 되돌리기 */
                }
            }
            if (done) {
                progress = 1;
                cnt = 0;
                collect_slots(rootp, slots, &cnt);
            } else {
                k++;
            }
        }

        /* (3) 값을 0 쪽으로 줄이기 */
        TreeCtx ctx = { rootp, check, target };
        for (int k = 0; k < cnt; k++)
            if (shrink_value(&(*slots[k])->val, tree_still_fails, &ctx))
                progress = 1;

        free(slots);
    }
}

/* ============================================================
 * (선택) 크래시나 무한 루프까지 잡고 싶을 때: 자식 프로세스에서 실행
 * POSIX(리눅스, macOS) 전용입니다.
 * 반환: 0 정상, 1 오답, 100+시그널 번호 = 크래시, (SIGALRM이면 시간 초과)
 * ============================================================ */
#if defined(__unix__) || defined(__APPLE__)
#include <unistd.h>
#include <sys/wait.h>

int run_isolated(int (*body)(void *arg), void *arg, unsigned timeout_sec)
{
    fflush(stdout);
    fflush(stderr);
    pid_t pid = fork();
    if (pid < 0) { perror("fork"); exit(1); }
    if (pid == 0) {
        alarm(timeout_sec);
        _exit(body(arg) ? 1 : 0);
    }
    int status;
    waitpid(pid, &status, 0);
    if (WIFEXITED(status)) return WEXITSTATUS(status) ? 1 : 0;
    if (WIFSIGNALED(status)) return 100 + WTERMSIG(status);
    return 1;
}
#endif

/* ============================================================
 * 사용 예시
 * ============================================================ */

/* --- 예시 1: 배열. 최대 부분 배열 합 (버그: best를 0으로 시작) --- */
static long long max_subarray_buggy(const int *a, int n)
{
    long long best = 0, cur = 0;           /* 버그: 전부 음수면 틀림 */
    for (int i = 0; i < n; i++) {
        cur = (cur + a[i] > a[i]) ? cur + a[i] : a[i];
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

static int check_array(const int *a, int n)
{
    if (n < 1) return 0;                   /* 문제 조건 밖의 입력은 "정상"으로 처리 */
    return max_subarray_buggy(a, n) != max_subarray_brute(a, n) ? 1 : 0;
}

/* --- 예시 2: 트리. 지름 (버그: 루트를 지나는 경로만 봄) --- */
static int height(const Node *t)          /* 간선 수 기준, 빈 트리는 -1 */
{
    if (!t) return -1;
    int l = height(t->left), r = height(t->right);
    return 1 + (l > r ? l : r);
}

static int diam_rec(const Node *t, int *best)
{
    if (!t) return -1;
    int l = diam_rec(t->left, best), r = diam_rec(t->right, best);
    if (l + r + 2 > *best) *best = l + r + 2;
    return 1 + (l > r ? l : r);
}

static int diameter_correct(const Node *t)
{
    int best = 0;
    diam_rec(t, &best);
    return best;
}

static int diameter_buggy(const Node *t)
{
    if (!t) return 0;
    return height(t->left) + height(t->right) + 2;
}

static int check_tree(const Node *t)
{
    if (!t) return 0;                      /* 빈 트리는 조건 밖이라고 가정 */
    return diameter_correct(t) != diameter_buggy(t) ? 1 : 0;
}

/* --- 균등성 확인용: 트리 모양을 비트로 부호화 --- */
static void shape_bits(const Node *t, unsigned long *code)
{
    *code <<= 1;
    if (!t) return;
    *code |= 1;
    shape_bits(t->left, code);
    shape_bits(t->right, code);
}

int main(void)
{
    uint64_t seed = (uint64_t)time(NULL);
    rng_seed(seed);
    printf("seed = %llu\n", (unsigned long long)seed);

    /* 균등성 확인: N=3이면 모양 5가지가 각각 약 20%씩 나와야 한다 */
    {
        static long cnt[128];
        int trials = 500000;
        for (int i = 0; i < trials; i++) {
            Node *t = random_tree(3, 0, 0);
            unsigned long code = 0;
            shape_bits(t, &code);
            cnt[code]++;
            free_tree(t);
        }
        printf("[N=3 모양 분포]\n");
        for (int c = 0; c < 128; c++)
            if (cnt[c]) printf("  shape %3d: %.4f\n", c, (double)cnt[c] / trials);
    }

    /* 배열 스트레스 테스트 + 축소 */
    {
        int a[8];
        for (int iter = 0; ; iter++) {
            int n = rand_int(1, 8);
            for (int i = 0; i < n; i++) a[i] = rand_int(-10, 10);
            if (check_array(a, n)) {
                printf("\n[배열] %d번째 시도에서 반례 발견: ", iter);
                print_array(a, n);
                n = shrink_array(a, n, check_array);
                printf("[배열] 축소 결과: ");
                print_array(a, n);
                break;
            }
        }
    }

    /* 트리 스트레스 테스트 + 축소 */
    {
        for (int iter = 0; ; iter++) {
            Node *t = random_tree(rand_int(1, 12), -100, 100);
            if (check_tree(t)) {
                printf("\n[트리] %d번째 시도에서 반례 발견 (노드 %d개): ",
                       iter, count_nodes(t));
                print_tree(t);
                shrink_tree(&t, check_tree);
                printf("[트리] 축소 결과 (노드 %d개): ", count_nodes(t));
                print_tree(t);
                free_tree(t);
                break;
            }
            free_tree(t);
        }
    }
    return 0;
}
```

---

## 4. 기대 동작

- **균등성 확인**: N=3인 모양 5가지가 각각 0.2 근처로 나와야 합니다. 같은 확인을 N=4(14가지, 각 약 0.0714)로 바꿔 보셔도 됩니다.
- **배열 예시**: 버그는 "원소가 전부 음수"일 때만 드러납니다. 구간 삭제로 원소 하나만 남고, 값 줄이기에서 `0`은 정상이 되므로 거부되어 최종적으로 `[-1]`이 나올 것으로 예상합니다.
- **트리 예시**: 지름이 루트를 지나지 않는 가장 작은 트리는 노드 6개짜리입니다. 예를 들어 루트의 왼쪽 자식 L 아래에 양쪽으로 길이 2짜리 가지가 있는 모양입니다. 축소기가 대체로 이 근처까지 줄여 주고, 값은 모두 0이 됩니다.

> 위 결과는 코드를 직접 실행해서 확인한 것이 아니라 알고리즘을 따라 예상한 것입니다. 실제로 돌려 보시고 다르면 알려 주세요.

---

## 5. 쓰실 때 주의할 점

1. **검사 함수는 결정적이어야 합니다.** 같은 입력에 매번 같은 결과를 내야 축소가 제대로 됩니다. 검사 함수 안에서 난수를 쓰면 안 됩니다.
2. **조건 밖 입력은 0(정상)을 돌려주세요.** 축소기는 입력 조건을 모르기 때문에 빈 배열, 범위 밖 값, 정렬이 깨진 배열 같은 것도 만들어 봅니다. 예를 들어 "배열은 정렬되어 있어야 한다"는 조건이 있다면 검사 함수 첫 줄에서 정렬 여부를 확인하고 아니면 0을 돌려주면 됩니다. 이 처리를 빠뜨리면 "문제 조건상 나올 수 없는 반례"로 줄어들 수 있습니다.
3. **크래시나 무한 루프를 잡으려면** `run_isolated`로 감싸서 검사 함수를 만드세요. 이때 오류 종류 번호에 시그널 번호가 들어가므로, 처음에 세그폴트가 났으면 줄이는 동안에도 세그폴트가 나는 입력만 받아들입니다. 이것이 "같은 오류"를 지키는 방법입니다.
4. **축소 결과는 국소 최소입니다.** 정의된 연산(삭제, 끌어올리기, 값 줄이기)을 한 번 더 적용해서는 더 줄지 않는 상태라는 뜻이고, 전역적으로 가장 작은 반례라는 보장은 없습니다. 실전에서는 대부분 충분히 작게 줄어듭니다.
5. **축소 시간**: 배열은 대략 O(n log n)번, 트리는 최악 O(n²)번 검사 함수를 부릅니다. 스트레스 테스트에서 쓰는 작은 입력(수십~수백 개)에는 문제가 없지만, 처음 반례가 아주 크면 오래 걸릴 수 있습니다. 이 경우 처음부터 작은 크기로 테스트하는 편이 낫습니다.
6. **트리 축소의 `collect_slots`는 재귀입니다.** 무작위 트리 높이는 평균 O(√N)이라 보통 괜찮지만, 이미 한쪽으로 길게 뻗은 수십만 노드짜리 트리를 축소하면 스택이 부족할 수 있습니다.
7. 값 줄이기는 0을 향해서만 줄입니다. 값의 최솟값이 1 이상이어야 하는 문제라면 2번처럼 검사 함수에서 걸러 주시면 됩니다.
