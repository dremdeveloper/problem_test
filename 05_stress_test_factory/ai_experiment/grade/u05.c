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

int orig_main(void)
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

static void enc_(const Node *t, char *b, int *k){ if(!t){b[(*k)++]='0';return;} b[(*k)++]='1'; enc_(t->left,b,k); enc_(t->right,b,k); }
static int cnt_(const Node *t){ return t?1+cnt_(t->left)+cnt_(t->right):0; }
int main(int argc,char**argv){ int n=atoi(argv[1]); int S=atoi(argv[2]); rng_seed(12345);
  char keys[64][40]; long cnt[64]; int nk=0; int bad=0;
  for(int s=0;s<S;s++){ Node *t=(Node*)random_tree(n,0,9); if(cnt_(t)!=n) bad++; char b[40]; int k=0; enc_(t,b,&k); b[k]=0;
    int j; for(j=0;j<nk;j++) if(!strcmp(keys[j],b)) break; if(j==nk){ if(nk<64){strcpy(keys[nk],b); cnt[nk]=0; nk++;} } if(j<64) cnt[j]++; }
  double e=(double)S/nk, chi=0; long mn=1L<<60,mx=0; for(int j=0;j<nk;j++){ chi+=(cnt[j]-e)*(cnt[j]-e)/e; if(cnt[j]<mn)mn=cnt[j]; if(cnt[j]>mx)mx=cnt[j]; }
  printf("n=%d shapes=%d samples=%d min=%ld max=%ld chi2=%.1f wrongsize=%d\n",n,nk,S,mn,mx,chi,bad); return 0; }
