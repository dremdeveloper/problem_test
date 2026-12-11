## 먼저 짚을 점: 일반적인 LCS 표로는 안 됩니다

교과서식 LCS는 (n+1)×(m+1) 크기의 2차원 표를 채운 뒤 거꾸로 따라가며 공통 줄을 복원합니다. 10만 줄 × 10만 줄이면 칸이 100억 개이므로, `int`(4바이트)로 잡으면 약 40GB, 1비트로 압축해도 약 1.25GB가 필요합니다. 100MB 제한 안에는 절대 들어가지 않습니다.

"길이만" 구하는 것은 한 줄(1차원 배열 두 개)로 가능하지만, 그렇게 하면 어떤 줄이 지워지고 추가됐는지 복원할 수 없어서 "변경 내역을 빠짐없이 출력"한다는 조건을 만족하지 못합니다.

그래서 **Hirschberg 알고리즘**을 씁니다. 핵심 아이디어는 다음과 같습니다.

1. 원본 A를 가운데 줄 `mid`에서 반으로 자릅니다.
2. A의 위쪽 절반과 B의 각 앞부분 사이의 LCS 길이를 앞에서부터(1차원 배열 하나로) 구합니다.
3. A의 아래쪽 절반과 B의 각 뒷부분 사이의 LCS 길이를 뒤에서부터 구합니다.
4. 두 값의 합이 가장 큰 위치 `k`가 "최적 경로가 B를 가르는 지점"입니다.
5. (A 위쪽, B[..k])와 (A 아래쪽, B[k..])를 각각 재귀로 풉니다.

이렇게 하면 메모리는 O(n + m), 시간은 O(n·m)의 약 2배가 됩니다. 재귀 깊이도 log₂(10만) ≈ 17 정도라 스택 걱정이 없습니다.

여기에 실전에서 효과가 큰 최적화 두 가지를 더했습니다.

- **줄을 정수 ID로 바꾸기**: 모든 줄을 해시 테이블에 넣어 같은 내용이면 같은 번호를 붙입니다. 그러면 LCS 내부 루프에서 문자열 비교(`strcmp`) 대신 정수 비교 한 번만 하면 됩니다.
- **공통 앞부분/뒷부분 잘라내기**: 각 재귀 단계마다 앞뒤로 똑같은 줄은 바로 매칭 처리하고 뺍니다. 실제 파일 비교는 대부분 "거의 같고 일부만 다른" 경우라서, 이 처리만으로 계산량이 크게 줄어듭니다.

## 코드

```c
/*
 * ldiff.c - 줄 단위 LCS(Hirschberg) 기반 텍스트 비교기
 *
 * 빌드: gcc -O2 -o ldiff ldiff.c
 * 사용: ./ldiff [-a] old.txt new.txt
 *   기본: 바뀐 부분만 출력 (덩어리마다 "@@ -원본행 +수정본행 @@" 머리줄)
 *   -a  : 바뀌지 않은 줄도 앞에 공백 한 칸을 붙여 전부 출력
 *
 * 출력: 지워진 줄은 '-', 추가된 줄은 '+'를 앞에 붙입니다.
 * 종료 코드: 0 = 같음, 1 = 다름, 2 = 오류 (diff와 같은 관례)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

typedef struct {
    const char *s;
    size_t len;
} Line;

typedef struct {
    char *buf;      /* 파일 전체 내용 */
    Line *lines;    /* 각 줄의 시작 위치와 길이 (buf 안을 가리킴) */
    int n;          /* 줄 수 */
} TextFile;

/* ---------- 공통 유틸 ---------- */

static void *xmalloc(size_t sz)
{
    void *p = malloc(sz ? sz : 1);
    if (!p) {
        fprintf(stderr, "메모리 할당 실패 (%zu bytes)\n", sz);
        exit(2);
    }
    return p;
}

/* 파일 크기를 먼저 알아낸 뒤 한 번에 읽습니다.
 * (realloc으로 두 배씩 늘리면 순간적으로 메모리를 더 쓰기 때문) */
static char *read_all(const char *path, size_t *out_len)
{
    FILE *fp = fopen(path, "rb");
    if (!fp) { perror(path); exit(2); }

    if (fseek(fp, 0, SEEK_END) != 0) { perror(path); exit(2); }
    long sz = ftell(fp);
    if (sz < 0) { perror(path); exit(2); }
    rewind(fp);

    char *buf = xmalloc((size_t)sz);
    size_t got = fread(buf, 1, (size_t)sz, fp);
    if (got != (size_t)sz) {
        fprintf(stderr, "%s: 읽기 실패\n", path);
        exit(2);
    }
    fclose(fp);
    *out_len = (size_t)sz;
    return buf;
}

static void load_file(const char *path, TextFile *tf)
{
    size_t len;
    tf->buf = read_all(path, &len);

    /* 줄 수 세기: '\n' 개수 + (마지막 줄에 개행이 없으면 1) */
    int n = 0;
    for (size_t i = 0; i < len; i++)
        if (tf->buf[i] == '\n') n++;
    if (len > 0 && tf->buf[len - 1] != '\n') n++;

    tf->lines = xmalloc(sizeof(Line) * (size_t)(n ? n : 1));
    tf->n = n;

    size_t start = 0;
    int k = 0;
    for (size_t i = 0; i < len; i++) {
        if (tf->buf[i] == '\n') {
            tf->lines[k].s = tf->buf + start;
            tf->lines[k].len = i - start;
            k++;
            start = i + 1;
        }
    }
    if (start < len) {
        tf->lines[k].s = tf->buf + start;
        tf->lines[k].len = len - start;
        k++;
    }
}

/* ---------- 줄 -> 정수 ID (해시 테이블) ---------- */

typedef struct {
    const char *s;
    size_t len;
    uint64_t h;
    int id;         /* -1 이면 빈 칸 */
} Slot;

static uint64_t fnv1a(const char *s, size_t len)
{
    uint64_t h = 1469598103934665603ULL;
    for (size_t i = 0; i < len; i++) {
        h ^= (unsigned char)s[i];
        h *= 1099511628211ULL;
    }
    return h;
}

static int *assign_ids(Slot *tab, size_t mask, const TextFile *tf, int *next_id)
{
    int *ids = xmalloc(sizeof(int) * (size_t)(tf->n ? tf->n : 1));
    for (int i = 0; i < tf->n; i++) {
        const Line *ln = &tf->lines[i];
        uint64_t h = fnv1a(ln->s, ln->len);
        size_t pos = (size_t)h & mask;
        for (;;) {
            Slot *sl = &tab[pos];
            if (sl->id < 0) {                       /* 처음 보는 줄 */
                sl->s = ln->s;
                sl->len = ln->len;
                sl->h = h;
                sl->id = (*next_id)++;
                ids[i] = sl->id;
                break;
            }
            /* 해시가 같아도 실제 내용까지 비교하므로 충돌해도 결과는 정확합니다 */
            if (sl->h == h && sl->len == ln->len &&
                memcmp(sl->s, ln->s, ln->len) == 0) {
                ids[i] = sl->id;
                break;
            }
            pos = (pos + 1) & mask;                 /* 선형 탐사 */
        }
    }
    return ids;
}

/* ---------- Hirschberg LCS ---------- */

static int *A, *B;        /* 줄 ID 배열 */
static int *matchA;       /* matchA[i] = A의 i번째 줄과 짝지어진 B의 줄 번호, 없으면 -1 */
static int *fwd, *bwd;    /* 길이 nb+1 짜리 작업용 배열 (재귀 전체에서 재사용) */

static void lcs_rec(int a0, int a1, int b0, int b1)
{
    /* 공통 앞부분 */
    while (a0 < a1 && b0 < b1 && A[a0] == B[b0]) {
        matchA[a0] = b0;
        a0++; b0++;
    }
    /* 공통 뒷부분 */
    while (a0 < a1 && b0 < b1 && A[a1 - 1] == B[b1 - 1]) {
        matchA[a1 - 1] = b1 - 1;
        a1--; b1--;
    }

    if (a0 == a1 || b0 == b1)
        return;                 /* 한쪽이 비면 공통 줄 없음 */

    if (a1 - a0 == 1) {         /* A가 한 줄이면 B에서 같은 줄 하나만 찾으면 됨 */
        for (int j = b0; j < b1; j++)
            if (B[j] == A[a0]) { matchA[a0] = j; return; }
        return;
    }
    if (b1 - b0 == 1) {         /* B가 한 줄인 경우도 마찬가지 */
        for (int i = a0; i < a1; i++)
            if (A[i] == B[b0]) { matchA[i] = b0; return; }
        return;
    }

    int mid = a0 + (a1 - a0) / 2;
    int m = b1 - b0;
    const int *Bp = B + b0;

    /* 앞에서부터: fwd[k] = LCS(A[a0..mid), B[b0..b0+k)) */
    for (int k = 0; k <= m; k++) fwd[k] = 0;
    for (int i = a0; i < mid; i++) {
        int ai = A[i];
        int diag = 0;                       /* 이전 행의 fwd[k-1] */
        for (int k = 1; k <= m; k++) {
            int up = fwd[k];
            if (ai == Bp[k - 1])
                fwd[k] = diag + 1;
            else if (fwd[k - 1] > up)
                fwd[k] = fwd[k - 1];
            diag = up;
        }
    }

    /* 뒤에서부터: bwd[k] = LCS(A[mid..a1), B[b0+k..b1)) */
    for (int k = 0; k <= m; k++) bwd[k] = 0;
    for (int i = a1 - 1; i >= mid; i--) {
        int ai = A[i];
        int diag = 0;                       /* 이전 행의 bwd[k+1] */
        for (int k = m - 1; k >= 0; k--) {
            int up = bwd[k];
            if (ai == Bp[k])
                bwd[k] = diag + 1;
            else if (bwd[k + 1] > up)
                bwd[k] = bwd[k + 1];
            diag = up;
        }
    }

    /* 합이 최대인 분할 지점 찾기 */
    int best = -1, bestk = 0;
    for (int k = 0; k <= m; k++) {
        int v = fwd[k] + bwd[k];
        if (v > best) { best = v; bestk = k; }
    }

    /* fwd/bwd는 여기서 다 썼으므로 재귀에서 다시 써도 됩니다 */
    lcs_rec(a0, mid, b0, b0 + bestk);
    lcs_rec(mid, a1, b0 + bestk, b1);
}

/* ---------- 출력 ---------- */

static void put_line(char tag, const Line *l)
{
    putchar(tag);
    fwrite(l->s, 1, l->len, stdout);
    putchar('\n');
}

int main(int argc, char **argv)
{
    int show_all = 0;
    int argi = 1;
    if (argi < argc && strcmp(argv[argi], "-a") == 0) { show_all = 1; argi++; }
    if (argc - argi != 2) {
        fprintf(stderr, "사용법: %s [-a] old.txt new.txt\n", argv[0]);
        return 2;
    }

    TextFile fa, fb;
    load_file(argv[argi], &fa);
    load_file(argv[argi + 1], &fb);
    int na = fa.n, nb = fb.n;

    /* 해시 테이블: 전체 줄 수의 2배 이상인 2의 거듭제곱 */
    size_t cap = 1024;
    while (cap < (size_t)(na + nb) * 2) cap <<= 1;
    Slot *tab = xmalloc(sizeof(Slot) * cap);
    for (size_t i = 0; i < cap; i++) tab[i].id = -1;

    int next_id = 0;
    A = assign_ids(tab, cap - 1, &fa, &next_id);
    B = assign_ids(tab, cap - 1, &fb, &next_id);
    free(tab);                              /* ID만 있으면 되므로 바로 반납 */

    matchA = xmalloc(sizeof(int) * (size_t)(na ? na : 1));
    for (int i = 0; i < na; i++) matchA[i] = -1;
    fwd = xmalloc(sizeof(int) * (size_t)(nb + 1));
    bwd = xmalloc(sizeof(int) * (size_t)(nb + 1));

    lcs_rec(0, na, 0, nb);

    static char outbuf[1 << 16];
    setvbuf(stdout, outbuf, _IOFBF, sizeof outbuf);

    /* 짝지어진 줄 사이의 구간이 곧 변경 덩어리입니다.
     * 덩어리 안에서는 지운 줄(-)을 먼저, 추가한 줄(+)을 나중에 출력합니다. */
    int i = 0, j = 0, changed = 0;
    for (int ii = 0; ii <= na; ii++) {
        int jj;
        if (ii == na) jj = nb;              /* 끝: 남은 줄 전부 처리 */
        else if (matchA[ii] < 0) continue;
        else jj = matchA[ii];

        if (i < ii || j < jj) {
            changed = 1;
            if (!show_all)
                printf("@@ -%d +%d @@\n", i + 1, j + 1);
            for (; i < ii; i++) put_line('-', &fa.lines[i]);
            for (; j < jj; j++) put_line('+', &fb.lines[j]);
        }
        if (ii < na) {
            if (show_all) put_line(' ', &fa.lines[ii]);
            i = ii + 1;
            j = jj + 1;
        }
    }

    fflush(stdout);

    free(A); free(B); free(matchA); free(fwd); free(bwd);
    free(fa.lines); free(fb.lines); free(fa.buf); free(fb.buf);
    return changed ? 1 : 0;
}
```

## 실행 예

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
@@ -2 +2 @@
-banana
+blueberry
@@ -5 +5 @@
+elderberry

$ ./ldiff -a old.txt new.txt
 apple
-banana
+blueberry
 cherry
 date
+elderberry
```

`@@ -2 +2 @@`는 "원본 2번째 줄, 수정본 2번째 줄 위치에서 바뀐 덩어리가 시작한다"는 뜻입니다.

## 메모리 계산 (10만 줄 × 2개 기준)

| 항목 | 크기 |
|---|---|
| 파일 내용 자체 | 파일 크기만큼 (줄당 평균 100바이트면 파일당 약 10MB) |
| 줄 위치 배열 `Line` (16바이트 × 20만) | 약 3.2MB |
| 줄 ID 배열 `A`, `B` | 약 0.8MB |
| `matchA` | 약 0.4MB |
| `fwd`, `bwd` | 약 0.8MB |
| 해시 테이블 (2¹⁹칸 × 32바이트, ID 부여 후 해제) | 약 16.8MB (일시적) |

파일 내용을 빼면 최대 약 22MB이고, 줄당 평균 100바이트 정도의 일반적인 텍스트라면 전체가 50MB 안쪽입니다. 다만 파일 두 개를 통째로 메모리에 올리므로, 두 파일 합이 70~75MB를 넘을 만큼 줄이 길다면 100MB를 넘을 수 있습니다. 그런 경우에는 파일을 `mmap`으로 매핑하거나, 해시 테이블에 줄 내용 대신 파일 오프셋만 저장하고 비교할 때 다시 읽는 방식으로 바꾸면 됩니다.

## 시간에 대해 솔직하게

Hirschberg는 메모리를 줄이는 대신 계산을 약 2배 더 합니다. 최악의 경우(두 파일이 거의 전부 다른 경우) 10만 × 10만 × 2 = 약 200억 번의 칸 계산이 필요하고, `-O2`로 빌드해도 수십 초 정도는 걸릴 수 있습니다.

하지만 실제로 비교하는 파일은 대부분 "거의 같고 군데군데 다른" 경우라서, 각 재귀 단계의 공통 앞뒤 잘라내기 덕분에 실제 계산량은 훨씬 작아집니다. 바뀐 줄이 적을수록 빨라집니다.

만약 "바뀐 줄 수(D)가 적을 때 훨씬 빠른" 방식이 필요하다면, GNU diff와 git이 쓰는 **Myers 알고리즘**(O((n+m)·D) 시간, 선형 공간 버전 있음)을 쓰는 게 좋습니다. Myers도 최소 편집 스크립트, 즉 LCS와 같은 결과를 줍니다. 다만 구현이 더 복잡해서, LCS를 직접 적용한다는 질문 의도에 맞춰 여기서는 Hirschberg로 작성했습니다.

## 참고 사항

- 줄 끝의 `\r`(윈도우 CRLF)은 줄 내용의 일부로 취급합니다. 한쪽만 CRLF면 모든 줄이 다르다고 나오니, 필요하면 `load_file`에서 줄 길이를 계산할 때 끝의 `\r`을 빼 주세요.
- 마지막 줄에 개행이 없어도 한 줄로 인식합니다. 다만 GNU diff처럼 `\ No newline at end of file` 표시는 하지 않으므로, "마지막 개행 유무만 다른" 차이는 출력되지 않습니다.
- LCS가 여러 개 가능한 경우(예: 같은 줄이 여러 번 나올 때) 어떤 짝을 고르는지는 diff/git과 다를 수 있습니다. 결과가 최장 공통 부분 수열이라는 점은 같습니다.
