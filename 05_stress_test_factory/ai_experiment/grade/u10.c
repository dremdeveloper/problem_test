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

int orig_main(void)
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

static void enc_(const TreeNode *t, char *b, int *k){ if(!t){b[(*k)++]='0';return;} b[(*k)++]='1'; enc_(t->left,b,k); enc_(t->right,b,k); }
static int cnt_(const TreeNode *t){ return t?1+cnt_(t->left)+cnt_(t->right):0; }
int main(int argc,char**argv){ int n=atoi(argv[1]); int S=atoi(argv[2]); rng_seed(12345);
  char keys[64][40]; long cnt[64]; int nk=0; int bad=0;
  for(int s=0;s<S;s++){ TreeNode *t=(TreeNode*)random_tree(n,0,9); if(cnt_(t)!=n) bad++; char b[40]; int k=0; enc_(t,b,&k); b[k]=0;
    int j; for(j=0;j<nk;j++) if(!strcmp(keys[j],b)) break; if(j==nk){ if(nk<64){strcpy(keys[nk],b); cnt[nk]=0; nk++;} } if(j<64) cnt[j]++; }
  double e=(double)S/nk, chi=0; long mn=1L<<60,mx=0; for(int j=0;j<nk;j++){ chi+=(cnt[j]-e)*(cnt[j]-e)/e; if(cnt[j]<mn)mn=cnt[j]; if(cnt[j]>mx)mx=cnt[j]; }
  printf("n=%d shapes=%d samples=%d min=%ld max=%ld chi2=%.1f wrongsize=%d\n",n,nk,S,mn,mx,chi,bad); return 0; }
