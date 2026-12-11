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

int orig_main(void)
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

static void enc_(const Node *t, char *b, int *k){ if(!t){b[(*k)++]='0';return;} b[(*k)++]='1'; enc_(t->left,b,k); enc_(t->right,b,k); }
static int cnt_(const Node *t){ return t?1+cnt_(t->left)+cnt_(t->right):0; }
int main(int argc,char**argv){ int n=atoi(argv[1]); int S=atoi(argv[2]); rng_seed(12345);
  char keys[64][40]; long cnt[64]; int nk=0; int bad=0;
  for(int s=0;s<S;s++){ Node *t=(Node*)random_tree(n,0,9); if(cnt_(t)!=n) bad++; char b[40]; int k=0; enc_(t,b,&k); b[k]=0;
    int j; for(j=0;j<nk;j++) if(!strcmp(keys[j],b)) break; if(j==nk){ if(nk<64){strcpy(keys[nk],b); cnt[nk]=0; nk++;} } if(j<64) cnt[j]++; }
  double e=(double)S/nk, chi=0; long mn=1L<<60,mx=0; for(int j=0;j<nk;j++){ chi+=(cnt[j]-e)*(cnt[j]-e)/e; if(cnt[j]<mn)mn=cnt[j]; if(cnt[j]>mx)mx=cnt[j]; }
  printf("n=%d shapes=%d samples=%d min=%ld max=%ld chi2=%.1f wrongsize=%d\n",n,nk,S,mn,mx,chi,bad); return 0; }
