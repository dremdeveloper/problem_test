/* 문제 10 추가 활동: 높이 h의 최소 노드 트리를 회전 없이 만드는 삽입 순서는 몇 가지인가.
 * 부분 집합 동적 계획법: 이미 넣은 노드 집합(부모가 먼저, 모든 노드의 높이 차 1 이하)을 상태로 삼습니다.
 * 작은 트리는 모든 순열을 실제로 넣어 본 결과와 대조합니다. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned long long ull;
typedef unsigned __int128 L;
static int S[12], l[40], r[40], par[40], n;

static int build(int h, int lo, int p) {
    if (h <= 0)
        return -1;
    int k = lo + S[h - 1];
    par[k] = p;
    l[k] = build(h - 1, lo, k);
    r[k] = build(h - 2, k + 1, k);
    return k;
}

static int H(int t, unsigned m, int *ok) {
    if (t < 0 || !(m >> t & 1))
        return 0;
    int a = H(l[t], m, ok), b = H(r[t], m, ok);
    if (a - b > 1 || b - a > 1)
        *ok = 0;
    return 1 + (a > b ? a : b);
}

static void pr(L x) {
    char b[50];
    int i = 49;
    b[i] = 0;
    do {
        b[--i] = (char)('0' + (int)(x % 10));
        x /= 10;
    } while (x);
    printf("%s", b + i);
}

static int used[10];

static ull bf(int k, int root) {
    if (k == n)
        return 1;
    ull t = 0;
    for (int i = 0; i < n; i++)
        if (!used[i]) { /* 키 i를 그대로 넣는다: 같은 모양이 되려면 부모가 먼저, 매 단계 균형 */
            used[i] = 1;
            unsigned m = 0;
            for (int j = 0; j < n; j++)
                if (used[j])
                    m |= 1u << j;
            int good = par[i] < 0 || used[par[i]], ok = 1;
            if (good)
                H(root, m, &ok);
            if (good && ok)
                t += bf(k + 1, root);
            used[i] = 0;
        }
    return t;
}

int main(void) {
    S[1] = 1;
    for (int h = 2; h < 12; h++)
        S[h] = 1 + S[h - 1] + S[h - 2];
    for (int h = 1; h <= 6; h++) {
        n = S[h];
        int root = build(h, 0, -1);
        L *d = calloc((size_t)1 << n, sizeof(L)), *e = calloc((size_t)1 << n, sizeof(L));
        d[0] = e[0] = 1;
        for (unsigned m = 1; m < 1u << n; m++) {
            int ok = 1, tree = 1;
            for (int i = 0; i < n; i++)
                if ((m >> i & 1) && par[i] >= 0 && !(m >> par[i] & 1)) {
                    tree = 0;
                    break;
                }
            if (!tree)
                continue;
            H(root, m, &ok);
            for (int i = 0; i < n; i++)
                if (m >> i & 1) {
                    e[m] += e[m & ~(1u << i)];
                    if (ok)
                        d[m] += d[m & ~(1u << i)];
                }
        }
        printf("높이 %d, 노드 %d개: 회전 없는 순서 ", h, n);
        pr(d[(1u << n) - 1]);
        printf(", 부모가 먼저이기만 한 순서 ");
        pr(e[(1u << n) - 1]);
        if (n <= 7)
            printf(", 전수 %llu", bf(0, root));
        puts("");
        free(d);
        free(e);
    }
}
