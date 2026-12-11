/* stress.c
 * gcc -O2 -Wall -o stress stress.c && ./stress
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <signal.h>
#include <unistd.h>
#include <sys/wait.h>

/* ===================== 난수 (splitmix64) ===================== */

static uint64_t rng_state = 0x123456789ABCDEFULL;

void rng_seed(uint64_t s) { rng_state = s; }

uint64_t rng_next(void) {
    uint64_t z = (rng_state += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

/* [0, n) 균등, 편향 없음 (rand() % n 은 편향이 생김) */
uint64_t rng_below(uint64_t n) {
    uint64_t limit = UINT64_MAX - UINT64_MAX % n;
    uint64_t x;
    do { x = rng_next(); } while (x >= limit);
    return x % n;
}

/* [lo, hi] 균등 */
int rng_range(int lo, int hi) {
    return (int)((long long)lo + (long long)rng_below((uint64_t)((long long)hi - lo + 1)));
}

/* ===================== 트리 기본 함수 ===================== */

typedef struct Node {
    int val;
    struct Node *left, *right;
} Node;

Node *new_node(int v) {
    Node *n = malloc(sizeof(Node));
    if (!n) { perror("malloc"); exit(1); }
    n->val = v;
    n->left = n->right = NULL;
    return n;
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

int tree_size(const Node *t) {
    return t ? 1 + tree_size(t->left) + tree_size(t->right) : 0;
}

/* (값 왼쪽 오른쪽) 형식, NULL 은 '.' */
void print_tree(const Node *t) {
    if (!t) { printf("."); return; }
    printf("(%d ", t->val);
    print_tree(t->left);
    printf(" ");
    print_tree(t->right);
    printf(")");
}

void print_array(const int *a, int n) {
    printf("[");
    for (int i = 0; i < n; i++) printf(i ? ", %d" : "%d", a[i]);
    printf("]\n");
}

/* ===================== 1. 균등 무작위 이진 트리 (Rémy) ===================== */

/* 노드 n개인 이진 트리를 모양에 대해 균등하게 생성.
 * 각 노드 값은 [vmin, vmax]에서 균등하게 뽑음. n <= 0 이면 NULL. */
Node *random_tree(int n, int vmin, int vmax) {
    if (n <= 0) return NULL;

    int total = 2 * n + 1;              /* 포화 트리: 내부 n개 + 리프 n+1개 */
    int *L = malloc(sizeof(int) * total);
    int *R = malloc(sizeof(int) * total);
    int *P = malloc(sizeof(int) * total);
    Node **nodes = malloc(sizeof(Node *) * total);
    if (!L || !R || !P || !nodes) { perror("malloc"); exit(1); }

    /* 0번 = 처음 리프 */
    L[0] = R[0] = P[0] = -1;
    int root = 0, cnt = 1;

    for (int i = 0; i < n; i++) {
        int x = (int)rng_below((uint64_t)cnt);  /* 현재 노드 2i+1개 중 하나 */
        int a = cnt, b = cnt + 1;               /* a: 새 내부 노드, b: 새 리프 */
        cnt += 2;

        int p = P[x];
        P[a] = p;
        if (p == -1) root = a;
        else if (L[p] == x) L[p] = a;
        else R[p] = a;

        if (rng_next() & 1) { L[a] = x; R[a] = b; }
        else                { L[a] = b; R[a] = x; }
        P[x] = a;
        P[b] = a;
        L[b] = R[b] = -1;
    }

    /* 내부 노드는 홀수 번호(1,3,...,2n-1), 리프는 짝수 번호.
     * 리프를 NULL 로 바꾸면 노드 n개짜리 일반 이진 트리가 됨. */
    for (int i = 0; i < total; i++) nodes[i] = NULL;
    for (int i = 1; i < total; i += 2) nodes[i] = new_node(rng_range(vmin, vmax));
    for (int i = 1; i < total; i += 2) {
        nodes[i]->left = nodes[L[i]];
        nodes[i]->right = nodes[R[i]];
    }
    Node *result = nodes[root];

    free(L); free(R); free(P); free(nodes);
    return result;
}

/* ===================== 2. 반례 축소 ===================== */

/* 판정 함수: 입력이 "원래와 같은 오류"를 내면 1, 아니면 0.
 * 입력을 수정하거나 해제하면 안 됨. 빈 입력(n == 0, root == NULL)도 들어올 수 있음. */
typedef int (*ArrPred)(const int *a, int n, void *ctx);
typedef int (*TreePred)(const Node *root, void *ctx);

typedef int (*Recheck)(void *env);

/* *slot 의 값을 0 쪽으로 이진 탐색해서, 여전히 실패하는 가장 작은 절댓값으로 바꿈.
 * 줄었으면 1. (실패가 절댓값에 대해 단조라고 가정한 휴리스틱) */
static int shrink_int(int *slot, Recheck recheck, void *env) {
    int orig = *slot;
    if (orig == 0) return 0;
    long long sign = orig < 0 ? -1 : 1;
    long long mag = sign * (long long)orig;
    long long lo = 0, hi = mag;          /* hi 는 실패가 확인된 값 */
    while (lo < hi) {
        long long mid = lo + (hi - lo) / 2;
        *slot = (int)(sign * mid);
        if (recheck(env)) hi = mid;
        else lo = mid + 1;
    }
    *slot = (int)(sign * hi);
    return hi != mag;
}

/* ---------- 배열 ---------- */

typedef struct { int *a; int *n; ArrPred fails; void *ctx; } ArrEnv;

static int arr_recheck(void *e) {
    ArrEnv *env = e;
    return env->fails(env->a, *env->n, env->ctx);
}

/* a[0..n) 를 제자리에서 줄이고 새 길이를 반환. 처음 입력은 fails() == 1 이어야 함. */
int shrink_array(int *a, int n, ArrPred fails, void *ctx) {
    int *buf = malloc(sizeof(int) * (n > 0 ? n : 1));
    if (!buf) { perror("malloc"); exit(1); }

    int progress = 1;
    while (progress) {
        progress = 0;

        /* (1) 구간 삭제: n/2, n/4, ..., 1 */
        for (int chunk = n / 2 > 0 ? n / 2 : 1; chunk >= 1 && n > 0; chunk /= 2) {
            int start = 0;
            while (start < n) {
                int len = chunk;
                if (start + len > n) len = n - start;
                int m = 0;
                for (int i = 0; i < start; i++) buf[m++] = a[i];
                for (int i = start + len; i < n; i++) buf[m++] = a[i];
                if (fails(buf, m, ctx)) {
                    memcpy(a, buf, sizeof(int) * m);
                    n = m;
                    progress = 1;           /* 같은 start 에서 다시 시도 */
                } else {
                    start += len;
                }
            }
        }

        /* (2) 값 줄이기 */
        ArrEnv env = { a, &n, fails, ctx };
        for (int i = 0; i < n; i++)
            if (shrink_int(&a[i], arr_recheck, &env)) progress = 1;
    }

    free(buf);
    return n;
}

/* ---------- 트리 ---------- */

/* t 를 복사하되 target 노드 자리에는 repl 서브트리의 복사본을 넣음 */
static Node *clone_replace(const Node *t, const Node *target, const Node *repl) {
    if (!t) return NULL;
    if (t == target) return clone_tree(repl);
    Node *c = new_node(t->val);
    c->left = clone_replace(t->left, target, repl);
    c->right = clone_replace(t->right, target, repl);
    return c;
}

static void collect_preorder(Node *t, Node **out, int *k) {
    if (!t) return;
    out[(*k)++] = t;
    collect_preorder(t->left, out, k);
    collect_preorder(t->right, out, k);
}

typedef struct { Node *root; TreePred fails; void *ctx; } TreeEnv;

static int tree_recheck(void *e) {
    TreeEnv *env = e;
    return env->fails(env->root, env->ctx);
}

/* root 의 소유권을 넘겨받아 줄인 트리를 반환. 처음 입력은 fails() == 1 이어야 함. */
Node *shrink_tree(Node *root, TreePred fails, void *ctx) {
    int progress = 1;
    while (progress) {
        progress = 0;
        int m = tree_size(root);
        Node **nodes = malloc(sizeof(Node *) * (m > 0 ? m : 1));
        if (!nodes) { perror("malloc"); exit(1); }
        int k = 0;
        collect_preorder(root, nodes, &k);

        /* (1) 구조 줄이기: 서브트리 삭제 / 왼쪽 자식으로 교체 / 오른쪽 자식으로 교체 */
        for (int i = 0; i < m && !progress; i++) {
            Node *t = nodes[i];
            const Node *repls[3] = { NULL, t->left, t->right };
            for (int j = 0; j < 3 && !progress; j++) {
                if (j > 0 && repls[j] == NULL) continue;   /* j == 0 과 같은 후보 */
                Node *cand = clone_replace(root, t, repls[j]);
                if (fails(cand, ctx)) {
                    free_tree(root);
                    root = cand;
                    progress = 1;
                } else {
                    free_tree(cand);
                }
            }
        }

        /* (2) 구조가 더 안 줄면 값 줄이기 */
        if (!progress) {
            TreeEnv env = { root, fails, ctx };
            for (int i = 0; i < m; i++)
                if (shrink_int(&nodes[i]->val, tree_recheck, &env)) progress = 1;
        }
        free(nodes);
    }
    return root;
}

/* ---------- 크래시 격리 (POSIX) ---------- */

/* fn(arg) 를 자식 프로세스에서 실행.
 * 반환: 정상 종료면 exit code(0~255), 시그널로 죽으면 128 + 시그널 번호,
 *       시간 초과면 -1. 이 값을 처음 반례의 값과 비교하면 "같은 오류"인지 판정 가능. */
int run_isolated(int (*fn)(void *), void *arg, unsigned timeout_sec) {
    fflush(stdout);
    fflush(stderr);
    pid_t pid = fork();
    if (pid < 0) { perror("fork"); exit(1); }
    if (pid == 0) {
        alarm(timeout_sec);
        _exit(fn(arg) & 0xff);
    }
    int status;
    waitpid(pid, &status, 0);
    if (WIFEXITED(status)) return WEXITSTATUS(status);
    if (WIFSIGNALED(status)) {
        if (WTERMSIG(status) == SIGALRM) return -1;
        return 128 + WTERMSIG(status);
    }
    return -2;
}

/* ===================== 균등성 확인용 ===================== */

static void shape_code(const Node *t, uint64_t *code) {
    if (!t) { *code <<= 1; return; }
    *code = (*code << 1) | 1;
    shape_code(t->left, code);
    shape_code(t->right, code);
}

/* n 이 작을 때(<= 6) 모양별 빈도를 출력. 모두 비슷하면 균등. */
void verify_uniform(int n, int trials) {
    uint64_t codes[256];
    int counts[256], kinds = 0;
    for (int it = 0; it < trials; it++) {
        Node *t = random_tree(n, 0, 0);
        uint64_t c = 0;
        shape_code(t, &c);
        free_tree(t);
        int j;
        for (j = 0; j < kinds; j++) if (codes[j] == c) break;
        if (j == kinds) { if (kinds == 256) continue; codes[kinds] = c; counts[kinds++] = 0; }
        counts[j]++;
    }
    printf("n=%d: 모양 %d가지 (기대 빈도 %.1f)\n", n, kinds, (double)trials / kinds);
    for (int j = 0; j < kinds; j++) printf("  %d", counts[j]);
    printf("\n");
}

/* ===================== 사용 예 ===================== */

/* 예 1: 최댓값을 0부터 시작하는 버그 → 전부 음수면 틀림 */
int brute_max(const int *a, int n) {
    int m = a[0];
    for (int i = 1; i < n; i++) if (a[i] > m) m = a[i];
    return m;
}
int buggy_max(const int *a, int n) {
    int m = 0;
    for (int i = 0; i < n; i++) if (a[i] > m) m = a[i];
    return m;
}
int array_fails(const int *a, int n, void *ctx) {
    (void)ctx;
    if (n == 0) return 0;           /* 문제 조건상 빈 배열은 유효한 입력이 아님 */
    return buggy_max(a, n) != brute_max(a, n);
}

/* 예 2: 왼쪽 자식이 없으면 오른쪽을 안 보는 높이 계산 버그 */
int brute_height(const Node *t) {
    if (!t) return 0;
    int l = brute_height(t->left), r = brute_height(t->right);
    return 1 + (l > r ? l : r);
}
int buggy_height(const Node *t) {
    if (!t) return 0;
    if (!t->left) return 1;
    int l = buggy_height(t->left), r = buggy_height(t->right);
    return 1 + (l > r ? l : r);
}
int tree_fails(const Node *t, void *ctx) {
    (void)ctx;
    return buggy_height(t) != brute_height(t);
}

int orig_main(void) {
    rng_seed(20261211);

    verify_uniform(3, 100000);   /* 5가지, 각 약 20000 */
    verify_uniform(4, 140000);   /* 14가지, 각 약 10000 */

    /* 배열 스트레스 테스트 */
    int arr[16];
    for (int it = 0; it < 100000; it++) {
        int n = rng_range(1, 10);
        for (int i = 0; i < n; i++) arr[i] = rng_range(-100, 100);
        if (array_fails(arr, n, NULL)) {
            printf("\n[배열] 반례: ");
            print_array(arr, n);
            n = shrink_array(arr, n, array_fails, NULL);
            printf("[배열] 줄인 반례: ");
            print_array(arr, n);
            break;
        }
    }

    /* 트리 스트레스 테스트 */
    for (int it = 0; it < 100000; it++) {
        int n = rng_range(1, 8);
        Node *t = random_tree(n, -50, 50);
        if (tree_fails(t, NULL)) {
            printf("\n[트리] 반례 (노드 %d개): ", tree_size(t));
            print_tree(t);
            t = shrink_tree(t, tree_fails, NULL);
            printf("\n[트리] 줄인 반례 (노드 %d개): ", tree_size(t));
            print_tree(t);
            printf("\n");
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
