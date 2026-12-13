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

int orig_main(void)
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

static void enc_(const Node *t, char *b, int *k){ if(!t){b[(*k)++]='0';return;} b[(*k)++]='1'; enc_(t->left,b,k); enc_(t->right,b,k); }
static int cnt_(const Node *t){ return t?1+cnt_(t->left)+cnt_(t->right):0; }
int main(int argc,char**argv){ int n=atoi(argv[1]); int S=atoi(argv[2]); rng_seed(12345);
  char keys[64][40]; long cnt[64]; int nk=0; int bad=0;
  for(int s=0;s<S;s++){ Node *t=(Node*)random_tree(n,0,9); if(cnt_(t)!=n) bad++; char b[40]; int k=0; enc_(t,b,&k); b[k]=0;
    int j; for(j=0;j<nk;j++) if(!strcmp(keys[j],b)) break; if(j==nk){ if(nk<64){strcpy(keys[nk],b); cnt[nk]=0; nk++;} } if(j<64) cnt[j]++; }
  double e=(double)S/nk, chi=0; long mn=1L<<60,mx=0; for(int j=0;j<nk;j++){ chi+=(cnt[j]-e)*(cnt[j]-e)/e; if(cnt[j]<mn)mn=cnt[j]; if(cnt[j]>mx)mx=cnt[j]; }
  printf("n=%d shapes=%d samples=%d min=%ld max=%ld chi2=%.1f wrongsize=%d\n",n,nk,S,mn,mx,chi,bad); return 0; }
