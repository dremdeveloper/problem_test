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

int orig_main(void)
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

static void enc_(const Node *t, char *b, int *k){ if(!t){b[(*k)++]='0';return;} b[(*k)++]='1'; enc_(t->left,b,k); enc_(t->right,b,k); }
static int cnt_(const Node *t){ return t?1+cnt_(t->left)+cnt_(t->right):0; }
int main(int argc,char**argv){ int n=atoi(argv[1]); int S=atoi(argv[2]); rng_seed(12345);
  char keys[64][40]; long cnt[64]; int nk=0; int bad=0;
  for(int s=0;s<S;s++){ Node *t=(Node*)random_tree(n,0,9); if(cnt_(t)!=n) bad++; char b[40]; int k=0; enc_(t,b,&k); b[k]=0;
    int j; for(j=0;j<nk;j++) if(!strcmp(keys[j],b)) break; if(j==nk){ if(nk<64){strcpy(keys[nk],b); cnt[nk]=0; nk++;} } if(j<64) cnt[j]++; }
  double e=(double)S/nk, chi=0; long mn=1L<<60,mx=0; for(int j=0;j<nk;j++){ chi+=(cnt[j]-e)*(cnt[j]-e)/e; if(cnt[j]<mn)mn=cnt[j]; if(cnt[j]>mx)mx=cnt[j]; }
  printf("n=%d shapes=%d samples=%d min=%ld max=%ld chi2=%.1f wrongsize=%d\n",n,nk,S,mn,mx,chi,bad); return 0; }
