/* 문제 17 2차 풀이: 줄 번호 붙이기(해시 + 문자열 확인) + 앞뒤 자르기 + 허시버그.
 * 실행: ./diff 옛파일 새파일 > 변경내역
 * 일부러 넣는 오류: -DHASHONLY(해시값만 비교) -DGREEDY(첫 일치 줄로 건너뛰는 최소가 아닌 비교) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char **s;
    int *id, n;
} F;

static char *rd(const char *p, size_t *z) {
    FILE *f = fopen(p, "rb");
    if (!f) {
        perror(p);
        exit(2);
    }
    size_t c = 1 << 16, n = 0, k;
    char *b = malloc(c + 1);
    while ((k = fread(b + n, 1, c - n, f)) > 0) {
        n += k;
        if (n == c)
            b = realloc(b, (c *= 2) + 1);
    }
    fclose(f);
    b[n] = 0;
    *z = n;
    return b;
}

static void cut(char *b, size_t z, F *f) {
    int c = 1024;
    f->s = malloc(sizeof(char *) * (size_t)c);
    f->n = 0;
    char *p = b, *e = b + z;
    while (p < e) {
        char *q = memchr(p, '\n', (size_t)(e - p));
        if (!q)
            q = e;
        *q = 0;
        if (f->n == c)
            f->s = realloc(f->s, sizeof(char *) * (size_t)(c *= 2));
        f->s[f->n++] = p;
        p = q + 1;
    }
    f->id = malloc(sizeof(int) * ((size_t)f->n + 1));
}

#define B (1 << 18)
static int head[B], nid;

static struct E {
    unsigned h;
    char *s;
    int nx;
} *E;

static int id(char *s) {
    unsigned h = 0;
    for (char *p = s; *p; p++)
        h = h * 31 + (unsigned char)*p;
    for (int i = head[h % B]; i; i = E[i].nx)
        if (E[i].h == h
#ifndef HASHONLY
            && !strcmp(E[i].s, s)
#endif
        )
            return i;
    E[++nid].h = h;
    E[nid].s = s;
    E[nid].nx = head[h % B];
    head[h % B] = nid;
    return nid;
}

static F A, C;
static long long cells;
static int *f1, *f2;

static void out(char t, char *s) {
    putchar(t);
    puts(s);
}

static void row(int a0, int a1, int b0, int b1, int *d, int rev) {
    int m = b1 - b0;
    memset(d, 0, sizeof(int) * ((size_t)m + 1));
    for (int i = 0; i < a1 - a0; i++) {
        int x = A.id[rev ? a1 - 1 - i : a0 + i], diag = 0;
        for (int j = 1; j <= m; j++) {
            int up = d[j];
            if (x == C.id[rev ? b1 - j : b0 + j - 1])
                d[j] = diag + 1;
            else if (d[j - 1] > up)
                d[j] = d[j - 1];
            diag = up;
        }
        cells += m;
    }
}

static void go(int a0, int a1, int b0, int b1) {
    while (a0 < a1 && b0 < b1 && A.id[a0] == C.id[b0]) {
        out(' ', A.s[a0]);
        a0++;
        b0++;
    }
    int t = 0;
    while (a0 < a1 && b0 < b1 && A.id[a1 - 1] == C.id[b1 - 1]) {
        a1--;
        b1--;
        t++;
    }
#ifdef GREEDY
    while (a0 < a1 && b0 < b1) {
        int k = b0;
        while (k < b1 && C.id[k] != A.id[a0])
            k++;
        if (k == b1) {
            out('-', A.s[a0++]);
            continue;
        }
        while (b0 < k)
            out('+', C.s[b0++]);
        out(' ', A.s[a0]);
        a0++;
        b0++;
    }
#endif
    if (a0 == a1)
        while (b0 < b1)
            out('+', C.s[b0++]);
    else if (b0 == b1)
        while (a0 < a1)
            out('-', A.s[a0++]);
    else if (a1 - a0 == 1) {
        int k = b0;
        while (k < b1 && C.id[k] != A.id[a0])
            k++;
        if (k == b1)
            out('-', A.s[a0]);
        for (int j = b0; j < b1; j++)
            out(j == k ? ' ' : '+', C.s[j]);
    } else {
        int m = (a0 + a1) / 2, w = b1 - b0, best = -1, at = 0;
        row(a0, m, b0, b1, f1, 0);
        row(m, a1, b0, b1, f2, 1);
        for (int j = 0; j <= w; j++)
            if (f1[j] + f2[w - j] > best) {
                best = f1[j] + f2[w - j];
                at = j;
            }
        go(a0, m, b0, b0 + at);
        go(m, a1, b0 + at, b1);
    }
    for (int i = 0; i < t; i++)
        out(' ', A.s[a1 + i]);
}

int main(int c, char **v) {
    if (c < 3)
        return 2;
    size_t z;
    char *a = rd(v[1], &z);
    cut(a, z, &A);
    char *b = rd(v[2], &z);
    cut(b, z, &C);
    E = malloc(sizeof *E * ((size_t)A.n + (size_t)C.n + 2));
    for (int i = 0; i < A.n; i++)
        A.id[i] = id(A.s[i]);
    for (int i = 0; i < C.n; i++)
        C.id[i] = id(C.s[i]);
    f1 = malloc(sizeof(int) * ((size_t)C.n + 1));
    f2 = malloc(sizeof(int) * ((size_t)C.n + 1));
    go(0, A.n, 0, C.n);
    fprintf(stderr, "계산한 칸 %lld\n", cells);
    return 0;
}
