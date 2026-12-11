두 기능을 한 파일(`stress.c`)로 묶어 드리겠습니다. 먼저 핵심부터 정리하겠습니다.

## 핵심 두 가지

**1. "모든 모양이 같은 확률"은 생각보다 까다롭습니다.**

흔히 쓰는 다음 방법들은 **균등하지 않습니다**.

- 무작위 값을 BST에 차례로 삽입: 균형 잡힌 모양이 훨씬 자주 나옵니다.
- 왼쪽 서브트리 크기를 0~N-1 중 균등하게 고르고 재귀: 이것도 모양마다 확률이 다릅니다.
- 빈 자리(NULL 자리) 중 하나를 골라 노드를 붙이기: 무작위 BST와 같은 분포가 됩니다.

노드 N개인 이진 트리 모양은 카탈란 수 C(N)개이고, 이걸 정확히 균등하게 뽑으려면 카탈란 수로 가중치를 주는 재귀를 쓰거나(N이 30대 후반만 돼도 64비트가 넘칩니다), 아래 코드처럼 **순환 보조정리(cycle lemma)** 를 쓰면 됩니다. 후자는 큰 수 계산 없이 O(N)입니다.

방법은 이렇습니다.

1. 1(노드)을 N개, 0(빈 자리)을 N+1개 놓고 무작위로 섞습니다.
2. 1은 +1, 0은 -1로 누적합을 구하고, 누적합이 **처음으로 최솟값이 되는 위치 바로 다음**부터 원형으로 읽습니다.
3. 그렇게 읽은 수열을 전위 순회(1이면 노드, 0이면 NULL)로 보고 트리를 만듭니다.

길이 2N+1짜리 수열의 회전 2N+1개 중 올바른 전위 순회가 되는 것은 정확히 하나라서, 섞은 결과 C(2N+1, N)가지가 모든 트리 모양에 똑같이 2N+1개씩 대응됩니다. 그래서 모양이 정확히 균등하게 나옵니다.

**2. 반례 줄이기는 "작게 바꿔 보고, 여전히 같은 오류면 받아들인다"를 더 줄일 수 없을 때까지 반복합니다.**

- 배열: 큰 구간부터 잘라 내 보고(델타 디버깅 방식), 그다음 각 원소 값을 0 쪽으로 줄여 봅니다.
- 트리: 각 서브트리를 통째로 지우거나, 그 자리를 왼쪽 자식/오른쪽 자식 서브트리로 바꿔 보고, 그다음 노드 값을 0 쪽으로 줄입니다.

"같은 오류인지"는 여러분이 넘기는 판정 함수(predicate)가 결정합니다.

## 코드 (stress.c)

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>

/* ================================================================
 * 난수 (splitmix64) — rand() % n 은 치우침이 있어서 직접 구현
 * ================================================================ */
static uint64_t rng_state = 88172645463325252ULL;

void rng_seed(uint64_t seed) { rng_state = seed; }

static uint64_t rng_next(void)
{
    uint64_t z = (rng_state += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

/* [0, n) 범위의 치우침 없는 난수 (n > 0) */
static uint64_t rng_below(uint64_t n)
{
    uint64_t limit = UINT64_MAX - UINT64_MAX % n;  /* n의 배수 */
    uint64_t x;
    do {
        x = rng_next();
    } while (x >= limit);
    return x % n;
}

/* [lo, hi] 범위의 정수 */
int rng_int(int lo, int hi)
{
    uint64_t span = (uint64_t)((int64_t)hi - (int64_t)lo + 1);
    return (int)((int64_t)lo + (int64_t)rng_below(span));
}

/* ================================================================
 * 이진 트리 기본 함수
 * ================================================================ */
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

/* 재귀 없이 해제 (회전으로 오른쪽으로 펴 가며 해제) */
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

int count_nodes(const Node *p)
{
    return p ? 1 + count_nodes(p->left) + count_nodes(p->right) : 0;
}

Node *clone_tree(const Node *p)
{
    if (!p) return NULL;
    Node *q = new_node(p->val);
    q->left = clone_tree(p->left);
    q->right = clone_tree(p->right);
    return q;
}

/* LeetCode 형식 레벨 순서 출력: [1,2,null,3] */
void print_tree(const Node *root)
{
    int n = count_nodes(root);
    const Node **q = malloc(sizeof(Node *) * (2 * n + 1));
    int head = 0, tail = 0;

    q[tail++] = root;
    while (head < tail) {
        const Node *p = q[head++];
        if (p) {
            q[tail++] = p->left;
            q[tail++] = p->right;
        }
    }
    while (tail > 0 && q[tail - 1] == NULL) tail--;   /* 끝쪽 null 제거 */

    printf("[");
    for (int i = 0; i < tail; i++) {
        if (i) printf(",");
        if (q[i]) printf("%d", q[i]->val);
        else printf("null");
    }
    printf("]\n");
    free(q);
}

void print_array(const int *a, int n)
{
    printf("n=%d [", n);
    for (int i = 0; i < n; i++) printf(i ? ", %d" : "%d", a[i]);
    printf("]\n");
}

/* ================================================================
 * 기능 1: 노드 N개짜리 균등 무작위 이진 트리
 *   - 모든 모양(카탈란 수 C(N)가지)이 정확히 같은 확률
 *   - 노드 값은 [lo, hi]에서 독립적으로 무작위
 * ================================================================ */
Node *random_tree(int n, int lo, int hi)
{
    if (n <= 0) return NULL;

    int len = 2 * n + 1;
    char *seq = malloc(len);
    for (int i = 0; i < len; i++) seq[i] = (i < n);   /* 1: 노드 n개, 0: 빈 자리 n+1개 */

    /* Fisher-Yates 섞기 */
    for (int i = len - 1; i > 0; i--) {
        int j = (int)rng_below((uint64_t)i + 1);
        char t = seq[i]; seq[i] = seq[j]; seq[j] = t;
    }

    /* 순환 보조정리: 누적합이 처음 최솟값이 되는 위치 다음부터 읽는다 */
    int sum = 0, min = len + 1, start = 0;
    for (int i = 0; i < len; i++) {
        sum += seq[i] ? 1 : -1;
        if (sum < min) { min = sum; start = i + 1; }
    }
    start %= len;

    /* 전위 순회 수열로 트리 만들기 (명시적 스택, 재귀 없음) */
    Node *root = NULL;
    Node ***stack = malloc(sizeof(Node **) * (n + 2));  /* 채워야 할 자리(포인터의 주소)들 */
    int top = 0;
    stack[top++] = &root;

    for (int k = 0; k < len; k++) {
        Node **slot = stack[--top];
        if (seq[(start + k) % len]) {
            Node *p = new_node(rng_int(lo, hi));
            *slot = p;
            stack[top++] = &p->right;   /* 왼쪽을 먼저 처리하도록 오른쪽을 먼저 넣는다 */
            stack[top++] = &p->left;
        } else {
            *slot = NULL;
        }
    }

    free(stack);
    free(seq);
    return root;
}

/* (선택) BST 테스트용: 모양은 그대로 두고 중위 순회 순서로 1..N 값을 붙인다 */
void label_inorder(Node *root)
{
    int n = count_nodes(root), top = 0, next = 1;
    Node **stack = malloc(sizeof(Node *) * (n + 1));
    Node *p = root;
    while (p || top) {
        while (p) { stack[top++] = p; p = p->left; }
        p = stack[--top];
        p->val = next++;
        p = p->right;
    }
    free(stack);
}

/* ================================================================
 * 기능 2: 반례 자동 축소
 *   판정 함수(fails)가 1을 돌려주면 "여전히 같은 오류"로 본다.
 * ================================================================ */
typedef int (*ArrayPred)(const int *a, int n, void *ctx);
typedef int (*TreePred)(const Node *root, void *ctx);

/* 정수 하나를 0 쪽으로 줄여 본다. still_fails(arg)가 1이면 바꾼 값을 유지 */
static int shrink_int(int *v, int (*still_fails)(void *), void *arg)
{
    int progress = 0;
    while (*v != 0) {
        int old = *v, ok = 0;

        *v = 0;                                  /* 먼저 0을 시도 */
        if (still_fails(arg)) { progress = 1; break; }

        /* old에서 0 쪽으로 |old|/2, |old|/4, ..., 1 만큼 옮겨 본다 */
        long long mag = old < 0 ? -(long long)old : old;
        for (long long d = mag / 2; d >= 1; d /= 2) {
            *v = (int)(old > 0 ? old - d : old + d);
            if (still_fails(arg)) { ok = 1; break; }
        }
        if (!ok) { *v = old; break; }
        progress = 1;
    }
    return progress;
}

/* ---------- 배열 축소 ---------- */
struct ArrCheck { const int *a; int n; ArrayPred fails; void *ctx; };

static int arr_check(void *p)
{
    struct ArrCheck *c = p;
    return c->fails(c->a, c->n, c->ctx);
}

/* a[0..n)을 제자리에서 줄이고 새 길이를 돌려준다 */
int shrink_array(int *a, int n, ArrayPred fails, void *ctx)
{
    if (!fails(a, n, ctx)) {
        fprintf(stderr, "shrink_array: 처음 입력이 실패하지 않습니다\n");
        return n;
    }

    int *tmp = malloc(sizeof(int) * (n > 0 ? n : 1));
    for (;;) {
        int progress = 0;

        /* 1단계: 큰 구간부터 잘라 내 보기 (n, n/2, n/4, ..., 1) */
        for (int chunk = n; chunk >= 1; chunk /= 2) {
            int i = 0;
            while (i < n) {
                int len = chunk < n - i ? chunk : n - i;
                memcpy(tmp, a, sizeof(int) * i);
                memcpy(tmp + i, a + i + len, sizeof(int) * (n - i - len));
                if (fails(tmp, n - len, ctx)) {
                    n -= len;
                    memcpy(a, tmp, sizeof(int) * n);
                    progress = 1;              /* 같은 i에서 다시 시도 */
                } else {
                    i += len;
                }
            }
        }

        /* 2단계: 각 값을 0 쪽으로 줄이기 */
        struct ArrCheck chk = { a, n, fails, ctx };
        for (int i = 0; i < n; i++)
            progress |= shrink_int(&a[i], arr_check, &chk);

        if (!progress) break;   /* 더 줄일 수 없으면 끝 */
    }
    free(tmp);
    return n;
}

/* ---------- 트리 축소 ---------- */
static void collect_slots(Node **slot, Node ***out, int *cnt)
{
    if (!*slot) return;
    out[(*cnt)++] = slot;                    /* 전위 순서: 뿌리 쪽(큰 서브트리)부터 */
    collect_slots(&(*slot)->left, out, cnt);
    collect_slots(&(*slot)->right, out, cnt);
}

static void collect_nodes(Node *p, Node **out, int *cnt)
{
    if (!p) return;
    out[(*cnt)++] = p;
    collect_nodes(p->left, out, cnt);
    collect_nodes(p->right, out, cnt);
}

/* 서브트리 하나를 NULL / 왼쪽 자식 / 오른쪽 자식으로 바꿔 본다. 성공하면 1 */
static int try_cut(Node **rootp, TreePred fails, void *ctx)
{
    int n = count_nodes(*rootp), cnt = 0;
    if (n == 0) return 0;

    Node ***slots = malloc(sizeof(Node **) * n);
    collect_slots(rootp, slots, &cnt);

    for (int i = 0; i < cnt; i++) {
        Node **slot = slots[i];
        Node *sub = *slot;
        Node *cands[3] = { NULL, sub->left, sub->right };

        for (int c = 0; c < 3; c++) {
            if (c > 0 && cands[c] == NULL) continue;   /* NULL은 c==0에서 이미 시도 */
            *slot = cands[c];
            if (fails(*rootp, ctx)) {
                /* 살아남은 자식은 떼어 두고 나머지만 해제 */
                if (c == 1) sub->left = NULL;
                if (c == 2) sub->right = NULL;
                free_tree(sub);
                free(slots);
                return 1;
            }
            *slot = sub;                                /* 원래대로 */
        }
    }
    free(slots);
    return 0;
}

struct TreeCheck { const Node *root; TreePred fails; void *ctx; };

static int tree_check(void *p)
{
    struct TreeCheck *c = p;
    return c->fails(c->root, c->ctx);
}

static int try_values(Node *root, TreePred fails, void *ctx)
{
    int n = count_nodes(root), cnt = 0, progress = 0;
    if (n == 0) return 0;

    Node **nodes = malloc(sizeof(Node *) * n);
    collect_nodes(root, nodes, &cnt);

    struct TreeCheck chk = { root, fails, ctx };
    for (int i = 0; i < cnt; i++)
        progress |= shrink_int(&nodes[i]->val, tree_check, &chk);

    free(nodes);
    return progress;
}

/* 트리를 줄여서 새 뿌리를 돌려준다 (넘긴 트리는 제자리에서 바뀌거나 해제됨) */
Node *shrink_tree(Node *root, TreePred fails, void *ctx)
{
    if (!fails(root, ctx)) {
        fprintf(stderr, "shrink_tree: 처음 입력이 실패하지 않습니다\n");
        return root;
    }
    for (;;) {
        if (try_cut(&root, fails, ctx)) continue;     /* 구조가 줄면 처음부터 다시 */
        if (try_values(root, fails, ctx)) continue;
        break;
    }
    return root;
}

/* ================================================================
 * 사용 예시
 * ================================================================ */

/* ---- 예시 1: 배열 — 최대 부분합 ---- */
static long long max_sub_brute(const int *a, int n)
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

/* 일부러 틀린 풀이: best를 0으로 시작해서 모두 음수면 틀린다 */
static long long max_sub_buggy(const int *a, int n)
{
    long long best = 0, cur = 0;
    for (int i = 0; i < n; i++) {
        cur += a[i];
        if (cur < 0) cur = 0;
        if (cur > best) best = cur;
    }
    return best;
}

static int array_fails(const int *a, int n, void *ctx)
{
    (void)ctx;
    if (n < 1) return 0;               /* 문제 조건(n >= 1)을 벗어난 입력은 반례로 치지 않는다 */
    return max_sub_buggy(a, n) != max_sub_brute(a, n);
}

/* ---- 예시 2: 트리 — 지름(간선 수) ---- */
static int height(const Node *p)
{
    if (!p) return 0;
    int l = height(p->left), r = height(p->right);
    return 1 + (l > r ? l : r);
}

static int diameter_ok(const Node *p)
{
    if (!p) return 0;
    int best = height(p->left) + height(p->right);
    int l = diameter_ok(p->left), r = diameter_ok(p->right);
    if (l > best) best = l;
    if (r > best) best = r;
    return best;
}

/* 일부러 틀린 풀이: 지름이 항상 뿌리를 지난다고 가정 */
static int diameter_bad(const Node *p)
{
    return p ? height(p->left) + height(p->right) : 0;
}

static int tree_fails(const Node *root, void *ctx)
{
    (void)ctx;
    return diameter_bad(root) != diameter_ok(root);
}

/* ---- 균등성 확인: 모양별 등장 횟수 ---- */
static void encode_shape(const Node *p, uint64_t *code)
{
    *code <<= 1;
    if (p) {
        *code |= 1;
        encode_shape(p->left, code);
        encode_shape(p->right, code);
    }
}

static void check_uniform(int n, int samples)
{
    uint64_t codes[64];
    int counts[64], kinds = 0;

    for (int s = 0; s < samples; s++) {
        Node *t = random_tree(n, 0, 0);
        uint64_t code = 0;
        encode_shape(t, &code);
        free_tree(t);

        int k = 0;
        while (k < kinds && codes[k] != code) k++;
        if (k == kinds) { codes[kinds] = code; counts[kinds] = 0; kinds++; }
        counts[k]++;
    }
    printf("N=%d, 모양 %d가지 (기대 횟수 각 %.1f)\n", n, kinds, (double)samples / kinds);
    for (int k = 0; k < kinds; k++) printf("  모양 %2d: %d\n", k + 1, counts[k]);
}

int main(int argc, char **argv)
{
    uint64_t seed = argc > 1 ? strtoull(argv[1], NULL, 10) : (uint64_t)time(NULL);
    rng_seed(seed);
    printf("seed = %llu (같은 시드로 다시 돌리면 같은 반례가 나옵니다)\n\n",
           (unsigned long long)seed);

    /* 0) 균등성 확인: N=4이면 모양 14가지가 각각 약 10000번 */
    check_uniform(4, 140000);
    printf("\n");

    /* 1) 배열 스트레스 테스트 */
    int a[50];
    for (int iter = 0; iter < 100000; iter++) {
        int n = rng_int(1, 50);
        for (int i = 0; i < n; i++) a[i] = rng_int(-100, 100);
        if (array_fails(a, n, NULL)) {
            printf("[배열] 반례 발견: ");
            print_array(a, n);
            n = shrink_array(a, n, array_fails, NULL);
            printf("[배열] 줄인 반례: ");
            print_array(a, n);
            break;
        }
    }
    printf("\n");

    /* 2) 트리 스트레스 테스트 */
    for (int iter = 0; iter < 100000; iter++) {
        int n = rng_int(1, 30);
        Node *t = random_tree(n, -100, 100);
        if (tree_fails(t, NULL)) {
            printf("[트리] 반례 발견 (노드 %d개): ", n);
            print_tree(t);
            t = shrink_tree(t, tree_fails, NULL);
            printf("[트리] 줄인 반례 (노드 %d개): ", count_nodes(t));
            print_tree(t);
            free_tree(t);
            break;
        }
        free_tree(t);
    }
    return 0;
}
```

컴파일과 실행은 이렇게 하면 됩니다.

```
gcc -O2 -Wall -o stress stress.c
./stress            # 시드는 현재 시각
./stress 12345      # 시드를 고정해서 반례 재현
```

예시대로라면 배열 쪽은 `[-1]` 같은 원소 하나짜리 음수 배열로, 트리 쪽은 "뿌리가 아닌 곳에서 두 갈래가 길게 뻗은" 작은 트리(값은 전부 0)로 줄어들 것입니다.

## 사용할 때 주의할 점

**1. 판정 함수가 "같은 오류"를 정확히 정의해야 합니다.**

축소기는 판정 함수가 1을 돌려주는 한 계속 줄이기 때문에, 판정이 느슨하면 원래 버그가 아니라 다른 버그로 빠져 버립니다. 예를 들어 "정답과 다르면 실패"로만 두면 빈 배열처럼 문제 조건 밖의 입력에서 생기는 엉뚱한 차이로 줄어들 수 있습니다. 그래서 예시의 `array_fails`는 `n < 1`이면 0을 돌려줍니다. 처음 반례의 오류 종류(예: 틀린 답이 항상 정답보다 작다, 특정 값이 나온다)를 `ctx`에 담아 두고 그것과 같을 때만 1을 돌려주게 하면 더 안전합니다.

**2. 테스트 대상이 트리를 바꾸는 함수라면 판정 함수 안에서 복제해서 넘기세요.**

축소 중에는 같은 트리를 제자리에서 잠깐 바꿔 가며 판정 함수를 부릅니다. 삽입, 삭제처럼 트리를 고치는 함수를 테스트한다면 `clone_tree`로 복사본을 넘기고 끝나면 `free_tree`로 해제해야 합니다.

**3. 오류가 크래시(세그폴트)나 무한 루프라면 자식 프로세스에서 돌려야 합니다.**

같은 프로세스에서 돌리면 크래시 한 번에 축소기까지 같이 죽습니다. 리눅스나 macOS라면 판정 함수 안에서 이런 식으로 감싸면 됩니다.

```c
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

/* fn(arg)를 자식 프로세스에서 실행하고, 시그널로 죽었으면 그 번호를, 정상 종료면 0을 돌려준다 */
static int run_isolated(void (*fn)(void *), void *arg, unsigned timeout_sec)
{
    pid_t pid = fork();
    if (pid == 0) {
        alarm(timeout_sec);   /* 무한 루프면 SIGALRM으로 죽는다 */
        fn(arg);
        _exit(0);
    }
    int status;
    waitpid(pid, &status, 0);
    return WIFSIGNALED(status) ? WTERMSIG(status) : 0;
}
```

판정 함수에서는 `run_isolated(...) == SIGSEGV`처럼 **처음과 같은 시그널일 때만** 1을 돌려주면 "같은 오류" 조건이 됩니다.

**4. 시드를 꼭 출력해 두세요.**

반례가 나왔을 때 같은 시드로 다시 돌리면 그대로 재현됩니다. 예시의 `main`이 시드를 맨 처음에 찍는 이유입니다.

**5. 성능 메모**

- `random_tree`는 O(N)입니다. 균등 무작위 이진 트리의 평균 높이는 대략 2√(πN) 정도라서, 보조 함수들(`count_nodes`, `clone_tree` 등)을 재귀로 짜도 N이 수십만 정도까지는 스택 문제가 거의 없습니다. 트리 생성과 해제는 아예 재귀 없이 짰습니다.
- 축소는 한 번 성공할 때마다 처음부터 다시 훑기 때문에 판정 함수를 꽤 많이 부릅니다. 보통 반례는 수십 개 이하 크기라 문제없지만, 판정 함수가 무겁다면 스트레스 테스트에서 처음부터 N을 작게(예: 1~10) 잡는 것이 축소보다 더 효과적일 때도 많습니다.
