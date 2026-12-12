/*
 * 문제 05: 스트레스 테스트 공장
 *
 * 하나의 틀(run_factory)에 '느리지만 확실한 함수'와 '빠른 함수'를 넣으면
 * 무작위 입력을 만들어 두 결과를 비교하고, 다른 결과가 나오면 그 입력을
 * 같은 오류가 나는 더 작은 입력으로 자동으로 줄여서 출력합니다.
 *
 * 입력 종류는 두 가지입니다.
 *  - 정수 배열: 델타 디버깅(ddmin)으로 줄입니다. 원소를 절반, 4분의 1, ... 덩어리로 빼 보고,
 *    빼도 여전히 실패하면 그 덩어리를 버립니다. 그다음 남은 값을 0 쪽으로 줄여 봅니다.
 *  - 이진 트리: 원소를 빼면 구조가 깨지므로, 서브트리를 그 자식 서브트리로 바꾸는(끌어올리는)
 *    연산만 써서 줄입니다. 어떤 연산을 해도 올바른 이진 트리가 유지됩니다.
 *
 * 검증 대상(문제 05 본문 기준)
 *  1. 07장 이진 탐색 트리 검사 함수
 *  2. 09장 실전 문제 01 회의 일정 겹침 확인 함수
 *  3. 14장 실전 문제 01 동전 개수 최소화 함수
 * 각 대상마다 올바른 빠른 함수와 일부러 틀린 빠른 함수를 넣어
 * 공장이 틀린 함수의 반례를 찾고 줄이는지 확인합니다.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "random_tree.h"


/* ================= 정수 배열 입력 ================= */

#define MAX_ARRAY 1024
typedef struct { int n; int a[MAX_ARRAY]; } Array;
typedef int (*ArrayFn)(const Array*);

static long long test_runs;   /* 줄이는 동안 두 함수를 비교한 횟수 */

static int array_fails(const Array* x, ArrayFn slow, ArrayFn fast) {
    test_runs++;
    return slow(x) != fast(x);
}

/* keep_prefix개의 앞 원소(예: 금액)는 빼지 않고 값만 줄입니다. */
/* unit: 함께 빼야 하는 원소 수(회의는 시작과 끝 2개가 한 단위) */
static void remove_units(const Array* x, int keep_prefix, int unit, int start_unit, int units, Array* y) {
    int from = keep_prefix + start_unit * unit, to = from + units * unit;
    y->n = 0;
    for (int i = 0; i < x->n; i++) if (i < from || i >= to) y->a[y->n++] = x->a[i];
}

/* 1단계만: 덩어리 빼기(ddmin). 덩어리 크기를 절반씩 줄여 가며 시도 */
static void ddmin_remove(Array* x, int keep_prefix, int unit, ArrayFn slow, ArrayFn fast) {
    static Array y;
    int chunk = (x->n - keep_prefix) / unit / 2;
    if (chunk < 1) chunk = 1;
    while (chunk >= 1) {
        int removed_any = 0;
        for (int start = 0; start + chunk <= (x->n - keep_prefix) / unit; ) {
            remove_units(x, keep_prefix, unit, start, chunk, &y);
            if (array_fails(&y, slow, fast)) { *x = y; removed_any = 1; }
            else start += chunk;
        }
        if (!removed_any) chunk /= 2;
    }
}

static void shrink_array(Array* x, int keep_prefix, int unit, int min_value, ArrayFn slow, ArrayFn fast) {
    int changed = 1;
    while (changed) {
        changed = 0;
        int before = x->n;
        ddmin_remove(x, keep_prefix, unit, slow, fast);
        if (x->n != before) changed = 1;
        /* 2단계: 값 줄이기. 0(또는 하한) 쪽으로 절반씩 다가가 봅니다 */
        for (int i = 0; i < x->n; i++) {
            int step = (x->a[i] - min_value) / 2;
            while (step >= 1) {
                if (x->a[i] - step < min_value) { step /= 2; continue; }
                static Array y;
                y = *x;
                y.a[i] -= step;
                if (array_fails(&y, slow, fast)) { *x = y; changed = 1; }
                else step /= 2;
            }
            if (x->a[i] > min_value) {
                static Array y;
                y = *x;
                y.a[i] -= 1;
                if (array_fails(&y, slow, fast)) { *x = y; changed = 1; }
            }
        }
    }
}

/* 비교용: 원소를 하나씩 빼 보고, 빠지면 처음부터 다시 시작하는 단순한 방법 */
static void shrink_array_one_by_one(Array* x, int keep_prefix, int unit, ArrayFn slow, ArrayFn fast) {
    static Array y;
    for (int i = 0; i < (x->n - keep_prefix) / unit; ) {
        remove_units(x, keep_prefix, unit, i, 1, &y);
        if (array_fails(&y, slow, fast)) { *x = y; i = 0; }
        else i++;
    }
}

static void print_array(const char* label, const Array* x) {
    printf("%s[", label);
    for (int i = 0; i < x->n; i++) printf(i ? ", %d" : "%d", x->a[i]);
    printf("]");
}

typedef struct {
    const char* name;
    void (*generate)(Array*);
    ArrayFn slow, fast;
    int keep_prefix, unit, min_value;
    const char* format;
} ArrayTarget;

static int run_array_target(const ArrayTarget* t, int trials) {
    static Array x;
    for (int k = 0; k < trials; k++) {
        t->generate(&x);
        if (array_fails(&x, t->slow, t->fast)) {
            int before = x.n;
            test_runs = 0;
            shrink_array(&x, t->keep_prefix, t->unit, t->min_value, t->slow, t->fast);
            printf("  %d번째 입력에서 반례 발견(원소 %d개) → 줄인 반례 원소 %d개, 줄이는 데 비교 %lld번 (%s)\n",
                   k + 1, before, x.n, test_runs, t->format);
            print_array("    줄인 반례 ", &x);
            printf(" 느린 함수 %d, 빠른 함수 %d\n", t->slow(&x), t->fast(&x));
            return 1;
        }
    }
    printf("  무작위 입력 %d개에서 결과가 모두 같음\n", trials);
    return 0;
}

/* ----- 대상 2: 회의 일정 겹침 확인(반열린 구간). 배열은 시작, 끝, 시작, 끝, ... ----- */
static void gen_meetings(Array* x) {
    int m = 2 + random_int(30);
    x->n = 2 * m;
    for (int i = 0; i < m; i++) {
        int s = random_int(1000), len = 1 + random_int(40);
        x->a[2 * i] = s; x->a[2 * i + 1] = s + len;
    }
}
static int meetings_valid(const Array* x) {
    if (x->n % 2) return 0;
    for (int i = 0; i < x->n; i += 2) if (x->a[i] >= x->a[i + 1]) return 0;
    return 1;
}
static int overlap_slow(const Array* x) {
    if (!meetings_valid(x)) return -1;      /* 올바르지 않은 입력은 두 함수 모두 -1 */
    for (int i = 0; i < x->n; i += 2)
        for (int j = i + 2; j < x->n; j += 2)
            if (x->a[i] < x->a[j + 1] && x->a[j] < x->a[i + 1]) return 1;
    return 0;
}
static int cmp_pair(const void* p, const void* q) {
    const int *a = p, *b = q;
    return a[0] != b[0] ? (a[0] > b[0]) - (a[0] < b[0]) : (a[1] > b[1]) - (a[1] < b[1]);
}
static int overlap_fast(const Array* x) {
    if (!meetings_valid(x)) return -1;
    int pairs[32][2], m = x->n / 2;
    for (int i = 0; i < m; i++) { pairs[i][0] = x->a[2 * i]; pairs[i][1] = x->a[2 * i + 1]; }
    qsort(pairs, m, sizeof pairs[0], cmp_pair);
    for (int i = 1; i < m; i++) if (pairs[i][0] < pairs[i - 1][1]) return 1;
    return 0;
}
static int overlap_fast_wrong(const Array* x) {   /* 틀린 함수: 시작 시각으로 정렬하지 않음 */
    if (!meetings_valid(x)) return -1;
    for (int i = 2; i < x->n; i += 2) {
        int s = x->a[i], e = x->a[i + 1], ps = x->a[i - 2], pe = x->a[i - 1];
        if (s < pe && ps < e) return 1;
    }
    return 0;
}

/* ----- 대상 3: 동전 개수 최소화. 배열은 [금액, 동전1, 동전2, ...], 만들 수 없으면 -1 ----- */
static void gen_coins(Array* x) {
    int k = 1 + random_int(4);
    x->n = 1 + k;
    x->a[0] = random_int(30);
    for (int i = 1; i <= k; i++) x->a[i] = 1 + random_int(15);
}
static int coins_slow_rec(const Array* x, int amount, int from) {   /* 모든 조합을 시도 */
    if (amount == 0) return 0;
    int best = -1;
    for (int i = from; i < x->n; i++) {
        if (x->a[i] <= 0 || x->a[i] > amount) continue;
        int r = coins_slow_rec(x, amount - x->a[i], i);
        if (r >= 0 && (best < 0 || r + 1 < best)) best = r + 1;
    }
    return best;
}
static int coins_slow(const Array* x) { return x->n < 1 ? -1 : coins_slow_rec(x, x->a[0], 1); }
static int coins_fast(const Array* x) {     /* 동적 계획법 */
    if (x->n < 1) return -1;
    int amount = x->a[0], best[64];
    best[0] = 0;
    for (int w = 1; w <= amount; w++) {
        best[w] = -1;
        for (int i = 1; i < x->n; i++) {
            int c = x->a[i];
            if (c > 0 && c <= w && best[w - c] >= 0 && (best[w] < 0 || best[w - c] + 1 < best[w])) best[w] = best[w - c] + 1;
        }
    }
    return best[amount];
}
static int coins_fast_wrong(const Array* x) {   /* 틀린 함수: 큰 동전부터 고르는 그리디 */
    if (x->n < 1) return -1;
    int sorted[64], k = 0, amount = x->a[0], count = 0;
    for (int i = 1; i < x->n; i++) if (x->a[i] > 0) sorted[k++] = x->a[i];
    for (int i = 0; i < k; i++) for (int j = i + 1; j < k; j++) if (sorted[j] > sorted[i]) { int t = sorted[i]; sorted[i] = sorted[j]; sorted[j] = t; }
    for (int i = 0; i < k; i++) { count += amount / sorted[i]; amount %= sorted[i]; }
    return amount == 0 ? count : -1;
}

/* ================= 이진 트리 입력 ================= */

typedef int (*TreeFn)(const Node*);

static int tree_fails(const Node* t, TreeFn slow, TreeFn fast) { test_runs++; return slow(t) != fast(t); }

static Node* copy_tree(const Node* t) {
    if (!t) return NULL;
    Node* p = new_node(t->key);
    p->left = copy_tree(t->left);
    p->right = copy_tree(t->right);
    return p;
}

/* 트리의 모든 노드 위치를 전위 순서로 모읍니다(부모 쪽 링크의 주소). */
static int collect_links(Node** link, Node*** out, int count) {
    if (!*link) return count;
    out[count++] = link;
    count = collect_links(&(*link)->left, out, count);
    return collect_links(&(*link)->right, out, count);
}

/* 서브트리를 왼쪽 또는 오른쪽 자식 서브트리로 바꿔 봅니다. 위에서부터 시도해 큰 덩어리를 먼저 버립니다. */
static Node* shrink_tree(Node* root, TreeFn slow, TreeFn fast) {
    int changed = 1;
    while (changed) {
        changed = 0;
        Node** links[64];
        int count = collect_links(&root, links, 0);
        for (int i = 0; i < count && !changed; i++) {
            for (int side = 0; side < 2 && !changed; side++) {
                Node* candidate = copy_tree(root);
                Node** clinks[64];
                collect_links(&candidate, clinks, 0);
                Node* target = *clinks[i];
                Node* keep = side ? target->right : target->left;
                Node* drop = side ? target->left : target->right;
                *clinks[i] = keep;
                free_tree(drop);
                free(target);
                if (tree_fails(candidate, slow, fast)) { free_tree(root); root = candidate; changed = 1; }
                else free_tree(candidate);
            }
        }
    }
    return root;
}

static void print_tree(const Node* t) {
    if (!t) { printf("-"); return; }
    if (!t->left && !t->right) { printf("%d", t->key); return; }
    printf("%d(", t->key); print_tree(t->left); printf(", "); print_tree(t->right); printf(")");
}

/* ----- 대상 1: 이진 탐색 트리 검사 ----- */
static int inorder_increasing(const Node* t, int* last, int* first) {
    if (!t) return 1;
    if (!inorder_increasing(t->left, last, first)) return 0;
    if (!*first && t->key <= *last) return 0;
    *first = 0; *last = t->key;
    return inorder_increasing(t->right, last, first);
}
static int bst_slow(const Node* t) { int last = 0, first = 1; return inorder_increasing(t, &last, &first); }
static int bounds_ok(const Node* t, long long lo, long long hi) {
    if (!t) return 1;
    if (t->key <= lo || t->key >= hi) return 0;
    return bounds_ok(t->left, lo, t->key) && bounds_ok(t->right, t->key, hi);
}
static int bst_fast(const Node* t) { return bounds_ok(t, -(1LL << 40), 1LL << 40); }
static int bst_fast_wrong(const Node* t) {   /* 틀린 함수: 부모와 바로 아래 자식만 비교 */
    if (!t) return 1;
    if (t->left && t->left->key >= t->key) return 0;
    if (t->right && t->right->key <= t->key) return 0;
    return bst_fast_wrong(t->left) && bst_fast_wrong(t->right);
}

/* 모양은 카탈란 방법으로 고르게 만들고, 키는 중위 순서로 10, 20, 30, ...을 붙인 뒤
 * 절반의 확률로 키 하나를 무작위 값으로 바꿉니다(이진 탐색 트리가 아닐 수 있게). */
static int assign_inorder(Node* t, int next) {
    if (!t) return next;
    next = assign_inorder(t->left, next);
    t->key = next; next += 10;
    return assign_inorder(t->right, next);
}
static Node* gen_bst_input(void) {
    int n = 1 + random_int(30);
    Node* t = uniform_tree(n);
    assign_inorder(t, 10);
    if (random_int(2)) {
        Node** links[64];
        int count = collect_links(&t, links, 0);
        (*links[random_int(count)])->key = 5 + random_int(10 * n + 10);
    }
    return t;
}

static void run_tree_target(const char* name, TreeFn slow, TreeFn fast, int trials) {
    printf("%s\n", name);
    fflush(stdout);
    for (int k = 0; k < trials; k++) {
        Node* t = gen_bst_input();
        if (tree_fails(t, slow, fast)) {
            int before = tree_size(t);
            test_runs = 0;
            t = shrink_tree(t, slow, fast);
            printf("  %d번째 입력에서 반례 발견(노드 %d개) → 줄인 반례 노드 %d개, 줄이는 데 비교 %lld번\n",
                   k + 1, before, tree_size(t), test_runs);
            printf("    줄인 반례 "); print_tree(t);
            printf("  느린 함수 %d, 빠른 함수 %d\n", slow(t), fast(t));
            free_tree(t);
            return;
        }
        free_tree(t);
    }
    printf("  무작위 입력 %d개에서 결과가 모두 같음\n", trials);
}

/* ----- 줄이는 방법 비교: 원소 1,000개 중 두 원소가 함께 있어야 실패하는 경우 ----- */
static int pair_slow(const Array* x) { (void)x; return 0; }
static int pair_fast(const Array* x) {   /* 777과 888이 둘 다 있으면 틀린 답을 내는 함수라고 가정 */
    int a = 0, b = 0;
    for (int i = 0; i < x->n; i++) { if (x->a[i] == 777) a = 1; if (x->a[i] == 888) b = 1; }
    return a && b;
}
static void compare_shrinkers(void) {
    static Array x, y;
    x.n = 1000;
    for (int i = 0; i < 1000; i++) x.a[i] = 1000 + i;
    x.a[300] = 777; x.a[700] = 888;
    y = x;
    test_runs = 0;
    ddmin_remove(&y, 0, 1, pair_slow, pair_fast);
    printf("줄이는 방법 비교(원소 1,000개 중 2개가 원인): 델타 디버깅 비교 %lld번 → 원소 %d개", test_runs, y.n);
    y = x;
    test_runs = 0;
    shrink_array_one_by_one(&y, 0, 1, pair_slow, pair_fast);
    printf(" / 하나씩 빼고 처음부터 다시 비교 %lld번 → 원소 %d개\n", test_runs, y.n);
}

int main(void) {
    init_catalan();
    const int TRIALS = 200000;

    run_tree_target("1. 이진 탐색 트리 검사, 올바른 함수", bst_slow, bst_fast, TRIALS);
    run_tree_target("1. 이진 탐색 트리 검사, 틀린 함수(자식만 비교)", bst_slow, bst_fast_wrong, TRIALS);

    ArrayTarget targets[] = {
        {"2. 회의 일정 겹침 확인, 올바른 함수", gen_meetings, overlap_slow, overlap_fast, 0, 2, 0, "시작, 끝 쌍"},
        {"2. 회의 일정 겹침 확인, 틀린 함수(정렬하지 않음)", gen_meetings, overlap_slow, overlap_fast_wrong, 0, 2, 0, "시작, 끝 쌍"},
        {"3. 동전 개수 최소화, 올바른 함수(동적 계획법)", gen_coins, coins_slow, coins_fast, 1, 1, 0, "금액, 동전들"},
        {"3. 동전 개수 최소화, 틀린 함수(그리디)", gen_coins, coins_slow, coins_fast_wrong, 1, 1, 1, "금액, 동전들"},
    };
    for (int i = 0; i < 4; i++) {
        printf("%s\n", targets[i].name);
        fflush(stdout);
        run_array_target(&targets[i], TRIALS);
    }
    compare_shrinkers();
    return 0;
}
