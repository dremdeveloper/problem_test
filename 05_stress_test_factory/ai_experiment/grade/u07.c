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

int orig_main(void)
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

static void enc_(const Node *t, char *b, int *k){ if(!t){b[(*k)++]='0';return;} b[(*k)++]='1'; enc_(t->left,b,k); enc_(t->right,b,k); }
static int cnt_(const Node *t){ return t?1+cnt_(t->left)+cnt_(t->right):0; }
int main(int argc,char**argv){ int n=atoi(argv[1]); int S=atoi(argv[2]); rng_seed(12345);
  char keys[64][40]; long cnt[64]; int nk=0; int bad=0;
  for(int s=0;s<S;s++){ Node *t=(Node*)random_tree(n,0,9); if(cnt_(t)!=n) bad++; char b[40]; int k=0; enc_(t,b,&k); b[k]=0;
    int j; for(j=0;j<nk;j++) if(!strcmp(keys[j],b)) break; if(j==nk){ if(nk<64){strcpy(keys[nk],b); cnt[nk]=0; nk++;} } if(j<64) cnt[j]++; }
  double e=(double)S/nk, chi=0; long mn=1L<<60,mx=0; for(int j=0;j<nk;j++){ chi+=(cnt[j]-e)*(cnt[j]-e)/e; if(cnt[j]<mn)mn=cnt[j]; if(cnt[j]>mx)mx=cnt[j]; }
  printf("n=%d shapes=%d samples=%d min=%ld max=%ld chi2=%.1f wrongsize=%d\n",n,nk,S,mn,mx,chi,bad); return 0; }
