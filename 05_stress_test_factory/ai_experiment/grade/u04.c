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

int orig_main(void) {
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

static void enc_(const Node *t, char *b, int *k){ if(!t){b[(*k)++]='0';return;} b[(*k)++]='1'; enc_(t->left,b,k); enc_(t->right,b,k); }
static int cnt_(const Node *t){ return t?1+cnt_(t->left)+cnt_(t->right):0; }
int main(int argc,char**argv){ int n=atoi(argv[1]); int S=atoi(argv[2]); rng_seed(12345);
  char keys[64][40]; long cnt[64]; int nk=0; int bad=0;
  for(int s=0;s<S;s++){ Node *t=(Node*)random_tree(n,0,9); if(cnt_(t)!=n) bad++; char b[40]; int k=0; enc_(t,b,&k); b[k]=0;
    int j; for(j=0;j<nk;j++) if(!strcmp(keys[j],b)) break; if(j==nk){ if(nk<64){strcpy(keys[nk],b); cnt[nk]=0; nk++;} } if(j<64) cnt[j]++; }
  double e=(double)S/nk, chi=0; long mn=1L<<60,mx=0; for(int j=0;j<nk;j++){ chi+=(cnt[j]-e)*(cnt[j]-e)/e; if(cnt[j]<mn)mn=cnt[j]; if(cnt[j]>mx)mx=cnt[j]; }
  printf("n=%d shapes=%d samples=%d min=%ld max=%ld chi2=%.1f wrongsize=%d\n",n,nk,S,mn,mx,chi,bad); return 0; }
