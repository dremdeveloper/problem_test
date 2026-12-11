## 먼저 짚어야 할 점: 일반 LCS 표로는 메모리가 안 됩니다

교과서식 LCS는 (n+1)×(m+1) 크기의 DP 표를 만들고 거꾸로 따라가며 변경 내역을 복원합니다. 그런데 10만 줄 × 10만 줄이면 칸이 100억 개입니다.

- `int`(4바이트)로 잡으면 약 40GB
- 방향만 2비트로 압축해도 약 2.5GB

어느 쪽이든 100MB 안에 들어가지 않습니다. 그렇다고 "길이만 구하는" 두 줄짜리 DP(O(m) 메모리)를 쓰면 LCS 길이는 나오지만 **어떤 줄이 지워지고 추가됐는지**는 복원할 수 없습니다. "변경 내역을 빠짐없이 출력"하라는 조건을 못 지킵니다.

그래서 **Hirschberg 알고리즘**을 씁니다. 핵심 아이디어는 이렇습니다.

1. 첫 번째 파일을 가운데 줄(mid)에서 반으로 자릅니다.
2. 위쪽 절반과 두 번째 파일로 **앞에서부터** LCS 길이 행을 구하고(F), 아래쪽 절반과 두 번째 파일로 **뒤에서부터** LCS 길이 행을 구합니다(G). 둘 다 O(m) 메모리면 됩니다.
3. `F[k] + G[k]`가 최대가 되는 k가 "두 번째 파일을 어디서 자르면 최적인가"의 답입니다.
4. (위 절반, B[0..k)) 과 (아래 절반, B[k..m)) 두 문제로 나눠 재귀합니다.

이렇게 하면 시간은 O(n·m) 그대로지만 메모리는 O(n + m)이 되고, 실제 LCS(어느 줄끼리 짝지어지는지)를 정확히 복원할 수 있습니다.

여기에 실전용 최적화를 몇 가지 더 얹었습니다.

- **줄을 정수 번호로 바꾸기**: 해시 테이블로 같은 내용의 줄에 같은 번호를 붙입니다. 이후 비교는 `int` 비교 한 번이라 빠르고, 해시 충돌은 `memcmp`로 확인하므로 잘못 같은 줄로 판정되는 일은 없습니다.
- **공통 앞부분/뒷부분 잘라내기**: 대부분의 diff는 파일 앞뒤가 같으므로 그 부분은 DP 없이 바로 처리합니다. 재귀의 각 단계에서도 똑같이 합니다.
- **한쪽 파일에만 있는 줄 미리 빼기**: 상대 파일에 한 번도 나오지 않는 줄은 절대 LCS에 들어갈 수 없으므로 DP 입력에서 뺍니다. 줄이 많이 바뀐 경우 DP 크기가 크게 줄어듭니다.

## 코드

```c
/* ldiff.c : LCS(Hirschberg 알고리즘) 기반 줄 단위 비교기
 *
 * 빌드: gcc -O2 -o ldiff ldiff.c
 * 사용: ./ldiff old.txt new.txt
 * 출력: ' ' 같은 줄, '-' 지워진 줄(old에만 있음), '+' 추가된 줄(new에만 있음)
 * 종료 코드: 0 = 같음, 1 = 다름, 2 = 오류
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

typedef struct {
    char  *buf;            /* 파일 전체 내용 */
    char **line;           /* 각 줄의 시작 주소 */
    int   *len;            /* 각 줄의 길이('\n' 제외) */
    int   *id;             /* 줄 내용 번호: 내용이 같으면 번호도 같음 */
    unsigned char *keep;   /* LCS에 포함된(바뀌지 않은) 줄이면 1 */
    int    n;              /* 줄 수 */
} Text;

static void *xmalloc(size_t sz)
{
    void *p = malloc(sz ? sz : 1);
    if (!p) { fprintf(stderr, "메모리가 부족합니다\n"); exit(2); }
    return p;
}

static void *xcalloc(size_t cnt, size_t sz)
{
    void *p = calloc(cnt ? cnt : 1, sz ? sz : 1);
    if (!p) { fprintf(stderr, "메모리가 부족합니다\n"); exit(2); }
    return p;
}

/* ---------- 파일 읽기 + 줄 나누기 ---------- */
static void read_text(const char *path, Text *t)
{
    FILE *fp = fopen(path, "rb");
    if (!fp) { perror(path); exit(2); }

    size_t cap = 1 << 16, size = 0, r;
    char *buf = xmalloc(cap);
    while ((r = fread(buf + size, 1, cap - size, fp)) > 0) {
        size += r;
        if (size == cap) {
            cap *= 2;
            char *nb = realloc(buf, cap);
            if (!nb) { fprintf(stderr, "메모리가 부족합니다\n"); exit(2); }
            buf = nb;
        }
    }
    if (ferror(fp)) { perror(path); exit(2); }
    fclose(fp);

    int n = 0;
    for (size_t i = 0; i < size; i++)
        if (buf[i] == '\n') n++;
    if (size > 0 && buf[size - 1] != '\n') n++;   /* 마지막 줄에 개행이 없는 경우 */

    t->buf  = buf;
    t->n    = n;
    t->line = xmalloc((size_t)n * sizeof(char *));
    t->len  = xmalloc((size_t)n * sizeof(int));

    int k = 0;
    size_t start = 0;
    for (size_t i = 0; i < size; i++) {
        if (buf[i] == '\n') {
            t->line[k] = buf + start;
            t->len[k]  = (int)(i - start);
            k++;
            start = i + 1;
        }
    }
    if (start < size) {
        t->line[k] = buf + start;
        t->len[k]  = (int)(size - start);
    }
}

/* ---------- 줄 내용 -> 정수 번호 (해시 테이블, 선형 탐사) ---------- */
typedef struct { const char *s; int len; uint32_t h; int id; } Slot;

static Slot  *tab;
static size_t tcap;
static int    nuniq;

static uint32_t fnv1a(const char *s, int len)
{
    uint32_t h = 2166136261u;
    for (int i = 0; i < len; i++) {
        h ^= (unsigned char)s[i];
        h *= 16777619u;
    }
    return h;
}

static int intern(const char *s, int len)
{
    uint32_t h = fnv1a(s, len);
    size_t i = h & (tcap - 1);
    while (tab[i].s) {
        if (tab[i].h == h && tab[i].len == len && memcmp(tab[i].s, s, (size_t)len) == 0)
            return tab[i].id;                 /* 이미 본 줄 */
        i = (i + 1) & (tcap - 1);
    }
    tab[i].s = s; tab[i].len = len; tab[i].h = h; tab[i].id = nuniq++;
    return tab[i].id;
}

/* ---------- Hirschberg ---------- */
static int *sa, *sb;        /* DP에 넣을 줄 번호 열 (필터링 후) */
static int *ma, *mb;        /* sa/sb의 각 칸이 원래 파일의 몇 번째 줄인지 */
static int *F, *G;          /* 길이 m+1짜리 DP 행 두 개 */
static unsigned char *keepA, *keepB;

static void mark(int i, int j)
{
    keepA[ma[i]] = 1;
    keepB[mb[j]] = 1;
}

/* L[j] = LCS(a[0..n), b[0..j)) , j = 0..m */
static void lcs_fwd(const int *a, int n, const int *b, int m, int *L)
{
    memset(L, 0, (size_t)(m + 1) * sizeof(int));
    for (int i = 0; i < n; i++) {
        int x = a[i], diag = 0;
        for (int j = 1; j <= m; j++) {
            int up = L[j];
            int v  = (x == b[j - 1]) ? diag + 1 : (L[j - 1] > up ? L[j - 1] : up);
            diag = up;
            L[j] = v;
        }
    }
}

/* L[j] = LCS(a[0..n), b[j..m)) , j = 0..m */
static void lcs_bwd(const int *a, int n, const int *b, int m, int *L)
{
    memset(L, 0, (size_t)(m + 1) * sizeof(int));
    for (int i = n - 1; i >= 0; i--) {
        int x = a[i], diag = 0;
        for (int j = m - 1; j >= 0; j--) {
            int down = L[j];
            int v    = (x == b[j]) ? diag + 1 : (L[j + 1] > down ? L[j + 1] : down);
            diag = down;
            L[j] = v;
        }
    }
}

/* sa[alo..ahi) 와 sb[blo..bhi) 의 LCS를 구해 keep 플래그에 표시 */
static void hirsch(int alo, int ahi, int blo, int bhi)
{
    /* 공통 앞부분/뒷부분은 DP 없이 바로 짝짓기 */
    while (alo < ahi && blo < bhi && sa[alo] == sb[blo]) {
        mark(alo, blo);
        alo++; blo++;
    }
    while (alo < ahi && blo < bhi && sa[ahi - 1] == sb[bhi - 1]) {
        ahi--; bhi--;
        mark(ahi, bhi);
    }

    int n = ahi - alo, m = bhi - blo;
    if (n == 0 || m == 0) return;

    if (n == 1) {                       /* 한 줄짜리면 그 줄을 찾기만 하면 됨 */
        for (int j = blo; j < bhi; j++)
            if (sb[j] == sa[alo]) { mark(alo, j); break; }
        return;
    }
    if (m == 1) {
        for (int i = alo; i < ahi; i++)
            if (sa[i] == sb[blo]) { mark(i, blo); break; }
        return;
    }

    int mid = alo + n / 2;
    lcs_fwd(sa + alo, mid - alo, sb + blo, m, F);
    lcs_bwd(sa + mid, ahi - mid, sb + blo, m, G);

    int best = -1, k = 0;
    for (int j = 0; j <= m; j++) {
        if (F[j] + G[j] > best) { best = F[j] + G[j]; k = j; }
    }

    /* F, G는 여기서 다 썼으므로 재귀에서 그대로 재사용해도 안전 */
    hirsch(alo, mid, blo, blo + k);
    hirsch(mid, ahi, blo + k, bhi);
}

/* ---------- 출력 ---------- */
static void put_line(char tag, const Text *t, int i)
{
    putchar(tag);
    fwrite(t->line[i], 1, (size_t)t->len[i], stdout);
    putchar('\n');
}

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "사용법: %s <원본 파일> <새 파일>\n", argv[0]);
        return 2;
    }

    static char obuf[1 << 16];
    setvbuf(stdout, obuf, _IOFBF, sizeof obuf);

    Text A, B;
    read_text(argv[1], &A);
    read_text(argv[2], &B);
    int n = A.n, m = B.n;

    /* 1) 줄 내용을 정수 번호로 바꾸기 */
    tcap = 1;
    while (tcap < 2 * ((size_t)n + (size_t)m) + 2) tcap <<= 1;
    tab = xcalloc(tcap, sizeof(Slot));
    A.id = xmalloc((size_t)n * sizeof(int));
    B.id = xmalloc((size_t)m * sizeof(int));
    for (int i = 0; i < n; i++) A.id[i] = intern(A.line[i], A.len[i]);
    for (int j = 0; j < m; j++) B.id[j] = intern(B.line[j], B.len[j]);
    free(tab);

    A.keep = xcalloc((size_t)n, 1);
    B.keep = xcalloc((size_t)m, 1);
    keepA = A.keep;
    keepB = B.keep;

    /* 2) 파일 전체의 공통 앞부분/뒷부분 */
    int pre = 0;
    while (pre < n && pre < m && A.id[pre] == B.id[pre]) {
        A.keep[pre] = B.keep[pre] = 1;
        pre++;
    }
    int suf = 0;
    while (suf < n - pre && suf < m - pre && A.id[n - 1 - suf] == B.id[m - 1 - suf]) {
        A.keep[n - 1 - suf] = B.keep[m - 1 - suf] = 1;
        suf++;
    }

    /* 3) 상대 파일(가운데 구간)에 없는 줄은 LCS에 못 들어가므로 DP 입력에서 제외 */
    unsigned char *inA = xcalloc((size_t)nuniq, 1);
    unsigned char *inB = xcalloc((size_t)nuniq, 1);
    for (int i = pre; i < n - suf; i++) inA[A.id[i]] = 1;
    for (int j = pre; j < m - suf; j++) inB[B.id[j]] = 1;

    sa = xmalloc((size_t)(n + 1) * sizeof(int));
    ma = xmalloc((size_t)(n + 1) * sizeof(int));
    sb = xmalloc((size_t)(m + 1) * sizeof(int));
    mb = xmalloc((size_t)(m + 1) * sizeof(int));

    int na = 0, nb = 0;
    for (int i = pre; i < n - suf; i++)
        if (inB[A.id[i]]) { sa[na] = A.id[i]; ma[na] = i; na++; }
    for (int j = pre; j < m - suf; j++)
        if (inA[B.id[j]]) { sb[nb] = B.id[j]; mb[nb] = j; nb++; }
    free(inA);
    free(inB);

    /* 4) Hirschberg로 LCS 복원 */
    F = xmalloc((size_t)(nb + 1) * sizeof(int));
    G = xmalloc((size_t)(nb + 1) * sizeof(int));
    hirsch(0, na, 0, nb);

    /* 5) 두 파일을 나란히 훑으며 출력
     *    keep이 아닌 A 줄 -> '-', keep이 아닌 B 줄 -> '+', 둘 다 keep -> ' '
     *    LCS 줄은 양쪽에 같은 순서·같은 개수로 있으므로 이 병합이 정확히 맞물림 */
    int i = 0, j = 0, changed = 0;
    while (i < n || j < m) {
        if (i < n && !A.keep[i]) {
            put_line('-', &A, i++);
            changed = 1;
        } else if (j < m && !B.keep[j]) {
            put_line('+', &B, j++);
            changed = 1;
        } else {
            put_line(' ', &A, i);
            i++; j++;
        }
    }

    fflush(stdout);
    return changed ? 1 : 0;
}
```

## 사용 예

```
$ cat old.txt
apple
banana
cherry
date

$ cat new.txt
apple
blueberry
cherry
date
elderberry

$ ./ldiff old.txt new.txt
 apple
-banana
+blueberry
 cherry
 date
+elderberry
```

바뀐 줄만 보고 싶으면 출력 부분의 `put_line(' ', &A, i);` 한 줄을 지우면 됩니다.

## 메모리 계산 (10만 줄 × 2)

| 항목 | 크기 |
|---|---|
| 줄 포인터·길이·번호·플래그 (줄당 약 17바이트) | 약 3.4MB |
| 필터링된 번호 열과 원래 위치 지도 | 약 1.6MB |
| DP 행 F, G | 약 0.8MB |
| 해시 테이블 (번호 매긴 뒤 바로 해제) | 약 12.6MB |
| 파일 내용 자체 | 파일 크기만큼 (읽기 버퍼가 2배씩 늘어나므로 최대 약 2배) |

줄당 평균 100바이트라고 치면 파일이 각 10MB 정도라 전체 40MB 안팎으로 100MB 안에 넉넉히 들어갑니다. 재귀 깊이는 log₂(10만) ≈ 17단계라 스택 걱정도 없습니다. 다만 한 줄이 아주 긴 파일(합쳐서 수십 MB 이상)이라면 파일 내용을 메모리에 다 올리는 부분이 예산을 잡아먹으니, 그때는 줄 번호만 남기고 내용은 출력할 때 `fseek`로 다시 읽는 식으로 바꾸면 됩니다.

## 시간에 대해 솔직하게

Hirschberg는 메모리 문제를 풀어 주지만 시간은 여전히 O(n·m)이고, 분할 때문에 상수가 약 2배 붙습니다.

- **보통의 경우**(파일 대부분이 같고 일부만 수정): 공통 앞뒤 잘라내기와 "한쪽에만 있는 줄 제외" 덕분에 DP 크기가 확 줄어들어 금방 끝납니다.
- **최악의 경우**(10만 줄 전체가 양쪽에 섞여 있고 변경이 파일 전체에 흩어진 경우): 약 2×10¹⁰번 칸 계산이 필요해서 `-O2`로도 수십 초 정도 걸릴 수 있습니다.

최악의 경우까지 빨라야 한다면 `git diff`나 GNU `diff`가 쓰는 **Myers 알고리즘**(O((n+m)·D), D는 바뀐 줄 수)을 선형 공간 버전으로 구현하는 게 정석입니다. Myers가 찾는 "최소 편집 스크립트"도 결국 LCS 하나에 해당하므로 결과의 정확도는 같고, 변경이 적을수록 훨씬 빠릅니다. 원하시면 그 버전도 짜 드리겠습니다.
