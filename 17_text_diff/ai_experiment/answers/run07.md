먼저 핵심 문제부터 짚고 가겠습니다.

## 왜 그냥 LCS DP 표를 만들면 안 되나

교과서식 LCS는 `(n+1) x (m+1)` 크기의 표를 채운 뒤, 표를 거꾸로 따라가며(역추적) 어떤 줄이 공통이고 어떤 줄이 지워지거나 추가됐는지 알아냅니다. 그런데 10만 줄 x 10만 줄이면 칸이 100억 개입니다. 칸 하나를 `int`(4바이트)로만 잡아도 약 40GB, 1비트로 압축해도 1.25GB라서 100MB 제한을 절대 맞출 수 없습니다.

길이만 구한다면 "직전 행 하나만 유지"하는 방식으로 O(m) 메모리에 끝나지만, 그러면 역추적을 못 해서 **변경 내역을 출력할 수 없습니다.** 요구 사항이 "변경 내역을 빠짐없이 출력"이므로 이 방법도 탈락입니다.

## 해결책: Hirschberg 알고리즘

Hirschberg 알고리즘은 LCS를 **O(n·m) 시간, O(n+m) 메모리**로 구하면서 실제 공통 수열(즉, 편집 내역)까지 복원합니다. 아이디어는 분할 정복입니다.

1. 파일 A를 가운데(`mid`)에서 반으로 자릅니다.
2. A의 앞 절반과 B 전체로 LCS 길이 행을 **앞에서부터** 계산합니다 → `F[j]` = LCS(A[0..mid), B[0..j))
3. A의 뒤 절반과 B 전체로 LCS 길이 행을 **뒤에서부터** 계산합니다 → `R[j]` = LCS(A[mid..n), B[j..m))
4. `F[k] + R[k]`가 최대가 되는 `k`가 최적 분할점입니다. 즉 "A 앞 절반은 B[0..k)와, A 뒤 절반은 B[k..m)과 짝지으면 된다"는 뜻입니다.
5. 두 부분 문제를 재귀로 풉니다.

각 단계에서 쓰는 메모리는 길이 m+1짜리 행 두 개뿐이고, 재귀 깊이는 log2(10만) ≈ 17이라 스택 걱정도 없습니다. 재귀를 왼쪽 → 오른쪽 순서로 돌기 때문에 결과를 따로 모아 둘 필요 없이 **바로바로 순서대로 출력**할 수 있다는 것도 장점입니다.

추가로 성능을 위해 두 가지를 넣었습니다.

- **줄을 정수 ID로 바꾸기(interning)**: 같은 내용의 줄은 같은 정수를 갖도록 해시 테이블로 미리 변환합니다. 그러면 DP 내부 루프에서 문자열 비교(`strcmp`) 대신 정수 비교 한 번으로 끝납니다. 100억 번 도는 루프라서 이 차이가 매우 큽니다.
- **앞뒤 공통 부분 잘라내기**: 실제 diff에서는 대부분 파일 앞뒤가 같습니다. 앞뒤에서 같은 줄을 먼저 걸러내면 DP를 돌릴 영역이 크게 줄어듭니다.

## 메모리 예상치

| 항목 | 크기 (10만 줄 x 2) |
|---|---|
| 두 파일 원문 | 파일 크기 그대로 (예: 줄당 80자면 각 8MB) |
| 줄 정보 배열 (포인터+길이) | 약 16B x 20만 = 3.2MB |
| 줄 ID 배열 | 4B x 20만 = 0.8MB |
| 고유 줄 테이블 + 해시 | 약 5MB (변환 후 해시 테이블은 해제) |
| DP 행 2개 | 4B x 10만 x 2 = 0.8MB |

파일 원문을 제외하면 10MB 안팎이라 100MB 제한에 여유 있게 들어갑니다. (단, 파일 하나가 40MB를 넘을 정도로 줄이 길다면 원문 자체 때문에 100MB를 넘을 수 있습니다.)

## 코드

```c
/*
 * ldiff.c - 줄 단위 LCS 기반 텍스트 비교기 (Hirschberg 알고리즘, 선형 메모리)
 *
 * 빌드: gcc -O2 -o ldiff ldiff.c
 * 사용: ./ldiff old.txt new.txt
 *
 * 출력 형식:
 *   "-줄"  : old에만 있는 (지워진) 줄
 *   "+줄"  : new에만 있는 (추가된) 줄
 *   " 줄"  : 양쪽에 공통인 줄 (SHOW_COMMON을 0으로 하면 출력 안 함)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define SHOW_COMMON 1

typedef struct {
    const char *s;
    size_t len;
} Line;

typedef struct {
    char *buf;      /* 파일 전체 내용 */
    Line *lines;    /* 줄 목록 */
    int n;          /* 줄 수 */
} File;

/* ---------- 전역 상태 ---------- */
static File FA, FB;      /* 원본(old), 대상(new) */
static int *A, *B;       /* 각 줄의 정수 ID */
static int *rowF, *rowR; /* Hirschberg용 DP 행 두 개 */

static void die(const char *msg)
{
    perror(msg);
    exit(1);
}

static void *xmalloc(size_t sz)
{
    void *p = malloc(sz ? sz : 1);
    if (!p) die("malloc");
    return p;
}

/* ---------- 파일 읽기 & 줄 나누기 ---------- */
static void read_file(const char *path, File *f)
{
    FILE *fp = fopen(path, "rb");
    if (!fp) die(path);

    if (fseek(fp, 0, SEEK_END) != 0) die("fseek");
    long size = ftell(fp);
    if (size < 0) die("ftell");
    rewind(fp);

    f->buf = xmalloc((size_t)size + 1);
    if (size > 0 && fread(f->buf, 1, (size_t)size, fp) != (size_t)size)
        die("fread");
    f->buf[size] = '\0';
    fclose(fp);

    /* 줄 수 세기: '\n' 개수 + (마지막 줄이 개행으로 끝나지 않으면 1) */
    int cnt = 0;
    for (long i = 0; i < size; i++)
        if (f->buf[i] == '\n') cnt++;
    if (size > 0 && f->buf[size - 1] != '\n') cnt++;

    f->lines = xmalloc(sizeof(Line) * (size_t)(cnt > 0 ? cnt : 1));
    f->n = 0;

    long start = 0;
    for (long i = 0; i < size; i++) {
        if (f->buf[i] == '\n') {
            f->lines[f->n].s = f->buf + start;
            f->lines[f->n].len = (size_t)(i - start);
            f->n++;
            start = i + 1;
        }
    }
    if (start < size) { /* 개행 없이 끝나는 마지막 줄 */
        f->lines[f->n].s = f->buf + start;
        f->lines[f->n].len = (size_t)(size - start);
        f->n++;
    }
}

/* ---------- 줄 -> 정수 ID 변환 (해시 테이블) ---------- */
static uint64_t hash_line(const char *s, size_t len)
{
    uint64_t h = 1469598103934665603ULL; /* FNV-1a */
    for (size_t i = 0; i < len; i++) {
        h ^= (unsigned char)s[i];
        h *= 1099511628211ULL;
    }
    return h;
}

static Line     *uniq;   /* 고유한 줄 */
static uint64_t *uhash;  /* 고유한 줄의 해시 */
static int       nuniq;
static int      *table;  /* 오픈 어드레싱 테이블: 고유 줄 번호, 빈 칸은 -1 */
static size_t    tcap;

static int intern(const Line *ln)
{
    uint64_t h = hash_line(ln->s, ln->len);
    size_t i = (size_t)h & (tcap - 1);

    while (table[i] != -1) {
        int u = table[i];
        if (uhash[u] == h && uniq[u].len == ln->len &&
            memcmp(uniq[u].s, ln->s, ln->len) == 0)
            return u;
        i = (i + 1) & (tcap - 1);
    }
    table[i] = nuniq;
    uniq[nuniq] = *ln;
    uhash[nuniq] = h;
    return nuniq++;
}

static void build_ids(void)
{
    size_t total = (size_t)FA.n + (size_t)FB.n;

    tcap = 1;
    while (tcap < total * 2 + 1) tcap <<= 1;

    table = xmalloc(sizeof(int) * tcap);
    for (size_t i = 0; i < tcap; i++) table[i] = -1;
    uniq  = xmalloc(sizeof(Line) * (total ? total : 1));
    uhash = xmalloc(sizeof(uint64_t) * (total ? total : 1));
    nuniq = 0;

    A = xmalloc(sizeof(int) * (size_t)(FA.n ? FA.n : 1));
    B = xmalloc(sizeof(int) * (size_t)(FB.n ? FB.n : 1));
    for (int i = 0; i < FA.n; i++) A[i] = intern(&FA.lines[i]);
    for (int j = 0; j < FB.n; j++) B[j] = intern(&FB.lines[j]);

    /* 변환이 끝나면 테이블은 필요 없음 */
    free(table);
    free(uhash);
    free(uniq);
}

/* ---------- 출력 ---------- */
static void emit(char tag, const Line *ln)
{
    putchar(tag);
    fwrite(ln->s, 1, ln->len, stdout);
    putchar('\n');
}

static void emit_del(int i)  { emit('-', &FA.lines[i]); }
static void emit_add(int j)  { emit('+', &FB.lines[j]); }
static void emit_same(int i)
{
#if SHOW_COMMON
    emit(' ', &FA.lines[i]);
#else
    (void)i;
#endif
}

/* ---------- LCS 길이 행 계산 ---------- */

/* row[j] = LCS(a[0..an), b[0..j)),  j = 0..bn */
static void lcs_forward(const int *a, int an, const int *b, int bn, int *row)
{
    memset(row, 0, sizeof(int) * (size_t)(bn + 1));
    for (int i = 0; i < an; i++) {
        int ai = a[i];
        int diag = 0;                 /* 이전 행의 row[j-1] */
        for (int j = 1; j <= bn; j++) {
            int up = row[j];          /* 이전 행의 row[j] */
            if (ai == b[j - 1])
                row[j] = diag + 1;
            else if (row[j - 1] > up)
                row[j] = row[j - 1];
            diag = up;
        }
    }
}

/* row[j] = LCS(a[0..an), b[j..bn)),  j = 0..bn */
static void lcs_backward(const int *a, int an, const int *b, int bn, int *row)
{
    memset(row, 0, sizeof(int) * (size_t)(bn + 1));
    for (int i = an - 1; i >= 0; i--) {
        int ai = a[i];
        int diag = 0;                 /* 이전 행의 row[j+1] */
        for (int j = bn - 1; j >= 0; j--) {
            int down = row[j];        /* 이전 행의 row[j] */
            if (ai == b[j])
                row[j] = diag + 1;
            else if (row[j + 1] > down)
                row[j] = row[j + 1];
            diag = down;
        }
    }
}

/* ---------- Hirschberg ----------
 * A[a0 .. a0+an) 과 B[b0 .. b0+bn) 의 diff를 순서대로 출력 */
static void hirschberg(int a0, int an, int b0, int bn)
{
    if (an == 0) {
        for (int j = 0; j < bn; j++) emit_add(b0 + j);
        return;
    }
    if (bn == 0) {
        for (int i = 0; i < an; i++) emit_del(a0 + i);
        return;
    }
    if (an == 1) {
        int k = -1;
        for (int j = 0; j < bn; j++) {
            if (A[a0] == B[b0 + j]) { k = j; break; }
        }
        if (k < 0) {
            emit_del(a0);
            for (int j = 0; j < bn; j++) emit_add(b0 + j);
        } else {
            for (int j = 0; j < k; j++) emit_add(b0 + j);
            emit_same(a0);
            for (int j = k + 1; j < bn; j++) emit_add(b0 + j);
        }
        return;
    }

    int mid = an / 2;
    lcs_forward (A + a0,       mid,      B + b0, bn, rowF);
    lcs_backward(A + a0 + mid, an - mid, B + b0, bn, rowR);

    int best = -1, k = 0;
    for (int j = 0; j <= bn; j++) {
        int v = rowF[j] + rowR[j];
        if (v > best) { best = v; k = j; }
    }

    /* rowF, rowR는 여기서 다 썼으므로 재귀에서 재사용해도 안전 */
    hirschberg(a0,       mid,      b0,     k);
    hirschberg(a0 + mid, an - mid, b0 + k, bn - k);
}

/* ---------- main ---------- */
int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "usage: %s <old_file> <new_file>\n", argv[0]);
        return 1;
    }

    static char outbuf[1 << 16];
    setvbuf(stdout, outbuf, _IOFBF, sizeof(outbuf));

    read_file(argv[1], &FA);
    read_file(argv[2], &FB);
    build_ids();

    int n = FA.n, m = FB.n;

    /* 앞쪽 공통 줄 */
    int pre = 0;
    while (pre < n && pre < m && A[pre] == B[pre]) pre++;

    /* 뒤쪽 공통 줄 */
    int suf = 0;
    while (suf < n - pre && suf < m - pre &&
           A[n - 1 - suf] == B[m - 1 - suf])
        suf++;

    for (int i = 0; i < pre; i++) emit_same(i);

    int an = n - pre - suf;
    int bn = m - pre - suf;

    rowF = xmalloc(sizeof(int) * (size_t)(bn + 1));
    rowR = xmalloc(sizeof(int) * (size_t)(bn + 1));

    hirschberg(pre, an, pre, bn);

    for (int i = n - suf; i < n; i++) emit_same(i);

    fflush(stdout);

    free(rowF);
    free(rowR);
    free(A);
    free(B);
    free(FA.lines);
    free(FB.lines);
    free(FA.buf);
    free(FB.buf);
    return 0;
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

변경된 줄만 보고 싶다면 코드 위쪽의 `#define SHOW_COMMON 1`을 `0`으로 바꾸면 됩니다.

## 알아 두실 점

1. **시간 복잡도는 여전히 O(n·m)입니다.** Hirschberg는 메모리를 줄여 줄 뿐, 계산량은 일반 DP의 약 2배입니다. 두 파일이 완전히 다른 최악의 경우(10만 x 10만)에는 내부 루프가 약 200억 번 돌아서, `-O2`로 컴파일해도 수십 초 정도 걸릴 수 있습니다. 실제 diff처럼 앞뒤가 대부분 같고 중간 일부만 바뀐 경우라면 앞뒤 잘라내기 덕분에 훨씬 빠릅니다.

2. **더 빠르게 하고 싶다면 Myers 알고리즘을 고려해 보세요.** `git diff`나 GNU `diff`가 쓰는 Myers의 O(ND) 알고리즘(D는 바뀐 줄 수)도 최단 편집 스크립트, 즉 LCS와 같은 결과를 냅니다. "middle snake" 기법을 쓰면 메모리도 O(n+m)이고, 바뀐 줄이 적을수록 압도적으로 빠릅니다. 이번 요구 사항이 "LCS를 줄 단위로 적용"이었기 때문에 LCS를 직접 계산하는 Hirschberg로 작성했습니다.

3. **LCS가 여러 개일 때** 어느 쪽을 고르는지는 구현마다 다릅니다. 이 코드는 분할점에서 가장 왼쪽의 최적 `k`를 고르므로, `diff`나 `git diff`와 결과 줄 순서가 조금 다를 수 있습니다. 하지만 지워진 줄 수와 추가된 줄 수의 합은 항상 최소이고, 모든 변경 내역이 빠짐없이 출력됩니다.

4. **줄 끝 문자**: Windows 형식(`\r\n`) 파일은 `\r`이 줄 내용에 포함된 채로 비교됩니다. 한쪽만 `\r\n`이면 모든 줄이 다르다고 나오니, 필요하다면 `read_file`에서 줄 끝의 `\r`을 잘라 내도록 고치면 됩니다.

5. **해시 충돌**: 해시가 같아도 길이와 `memcmp`로 실제 내용을 한 번 더 확인하므로, 충돌 때문에 서로 다른 줄을 같은 줄로 착각하는 일은 없습니다.
