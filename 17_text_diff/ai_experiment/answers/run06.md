# 줄 단위 LCS 텍스트 비교기 (C)

## 먼저 짚어야 할 점: 평범한 LCS 표로는 메모리가 안 됩니다

LCS를 교과서대로 2차원 DP 표로 풀면 표 크기가 `(n+1) × (m+1)`입니다.
10만 줄 × 10만 줄이면 칸이 100억 개이고, 칸 하나를 `int`(4바이트)로 잡으면 약 **40GB**가 필요합니다.
100MB 제한은 물론이고 일반 PC 메모리로도 불가능합니다.

그래서 이 코드는 다음 세 가지를 조합합니다.

1. **Hirschberg 알고리즘** (선형 공간 LCS)
   - LCS 길이만 구할 때는 DP 표의 "이전 행"과 "현재 행" 두 줄만 있으면 됩니다.
   - Hirschberg는 A를 반으로 나눠 앞 절반은 정방향, 뒤 절반은 역방향으로 LCS 길이 행을 구한 뒤,
     두 값의 합이 최대가 되는 B의 분할 지점 `k`를 찾습니다. 그 지점에서 문제를 둘로 쪼개 재귀합니다.
   - 공간은 O(n + m), 시간은 O(n·m)으로 표 방식과 같은 차수입니다. 경로(어느 줄이 공통인지)도 정확히 복원됩니다.
2. **줄을 정수 ID로 변환 (해시 인터닝)**
   - 문자열 비교를 매번 하면 느리므로, 내용이 같은 줄에 같은 정수 ID를 줍니다. LCS 내부 루프는 정수 비교만 합니다.
   - 해시가 같을 때는 `memcmp`로 실제 내용을 확인하므로 해시 충돌로 인한 오판은 없습니다.
3. **실행 시간 줄이기**
   - 양쪽 공통 접두부/접미부를 먼저 잘라냅니다(재귀 단계마다).
   - 상대 파일에 **한 번도 나오지 않는 줄**은 절대 공통 부분이 될 수 없으므로 LCS 계산 전에 빼 둡니다.
     (GNU diff도 쓰는 기법입니다.) 결과는 원래 LCS와 동일합니다.

## 메모리 사용량 어림

파일 두 개가 각각 10만 줄, 줄당 평균 100바이트(파일당 약 10MB)라고 가정하면:

| 항목 | 크기 |
|---|---|
| 파일 원문 버퍼 2개 | 약 20MB |
| 줄 정보 배열 (포인터+길이, 16B × 20만) | 약 3.2MB |
| 줄 ID 배열 | 약 0.8MB |
| 해시 테이블 + 고유 줄 목록 | 약 7MB |
| 필터링된 수열, 위치 매핑, 일치 표시 | 약 2.5MB |
| Hirschberg 행 버퍼 4개 (int × 10만) | 약 1.6MB |
| **합계** | **약 35MB** |

DP 표가 없으므로 메모리는 사실상 "파일 크기 + 수 MB"입니다. 파일 두 개 합이 60MB 정도까지는 100MB 안에 들어갑니다.

## 코드

```c
/*
 * ldiff.c - 줄 단위 LCS 기반 텍스트 비교기
 *
 * 빌드: gcc -O2 -o ldiff ldiff.c
 * 사용: ./ldiff [-c] old.txt new.txt
 *       -c : 공통 줄은 출력하지 않고 변경된 줄(-, +)만 출력
 *
 * 출력 형식:
 *   "-줄내용"  old에만 있는 줄 (삭제)
 *   "+줄내용"  new에만 있는 줄 (추가)
 *   " 줄내용"  양쪽 공통 줄 (-c 옵션이면 생략)
 *
 * 종료 코드: 0 = 같음, 1 = 다름, 2 = 오류
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

/* ---------- 공통 유틸 ---------- */

static void *xmalloc(size_t sz)
{
    void *p = malloc(sz ? sz : 1);
    if (!p) {
        fprintf(stderr, "메모리 할당 실패 (%zu 바이트)\n", sz);
        exit(2);
    }
    return p;
}

static void *xcalloc(size_t n, size_t sz)
{
    void *p = calloc(n ? n : 1, sz ? sz : 1);
    if (!p) {
        fprintf(stderr, "메모리 할당 실패\n");
        exit(2);
    }
    return p;
}

/* ---------- 파일 읽기: 통째로 읽어서 줄 단위로 나눈다 ---------- */

typedef struct {
    const char *s;   /* 줄 시작 위치 (버퍼 안을 가리킴) */
    size_t len;      /* 줄 길이 ('\n' 제외) */
} Line;

typedef struct {
    char *buf;
    Line *lines;
    size_t n;
} TextFile;

static void read_file(const char *path, TextFile *f)
{
    FILE *fp = fopen(path, "rb");
    if (!fp) {
        perror(path);
        exit(2);
    }
    if (fseek(fp, 0, SEEK_END) != 0) { perror(path); exit(2); }
    long sz = ftell(fp);
    if (sz < 0) { perror(path); exit(2); }
    rewind(fp);

    size_t size = (size_t)sz;
    f->buf = xmalloc(size + 1);
    if (size > 0 && fread(f->buf, 1, size, fp) != size) {
        fprintf(stderr, "%s: 읽기 실패\n", path);
        exit(2);
    }
    f->buf[size] = '\0';
    fclose(fp);

    /* 줄 수 세기: 마지막 줄에 '\n'이 없어도 한 줄로 친다 */
    size_t cnt = 0;
    for (size_t i = 0; i < size; i++)
        if (f->buf[i] == '\n') cnt++;
    if (size > 0 && f->buf[size - 1] != '\n') cnt++;

    f->lines = xmalloc(cnt * sizeof(Line));
    size_t k = 0, start = 0;
    for (size_t i = 0; i < size; i++) {
        if (f->buf[i] == '\n') {
            f->lines[k].s = f->buf + start;
            f->lines[k].len = i - start;
            k++;
            start = i + 1;
        }
    }
    if (start < size) {
        f->lines[k].s = f->buf + start;
        f->lines[k].len = size - start;
        k++;
    }
    f->n = k;
}

/* ---------- 줄 인터닝: 같은 내용의 줄에 같은 정수 ID 부여 ---------- */

static uint64_t hash_line(const char *s, size_t n)
{
    uint64_t h = 1469598103934665603ULL;          /* FNV-1a 64비트 */
    for (size_t i = 0; i < n; i++) {
        h ^= (unsigned char)s[i];
        h *= 1099511628211ULL;
    }
    return h;
}

typedef struct {
    uint32_t *slots;     /* 0 = 빈칸, 그 외 = (고유 줄 번호 + 1) */
    size_t cap;          /* 2의 거듭제곱 */
    const Line **uniq;   /* 고유 줄 대표 */
    uint64_t *uhash;     /* 고유 줄 해시 */
    size_t nuniq;
} Interner;

static void interner_init(Interner *t, size_t max_items)
{
    size_t cap = 1024;
    while (cap < max_items * 2) cap <<= 1;   /* 적재율 50% 이하 유지 */
    t->cap = cap;
    t->slots = xcalloc(cap, sizeof(uint32_t));
    t->uniq = xmalloc(max_items * sizeof(Line *));
    t->uhash = xmalloc(max_items * sizeof(uint64_t));
    t->nuniq = 0;
}

static int intern(Interner *t, const Line *ln)
{
    uint64_t h = hash_line(ln->s, ln->len);
    size_t mask = t->cap - 1;
    size_t pos = (size_t)h & mask;
    for (;;) {
        uint32_t v = t->slots[pos];
        if (v == 0) {                        /* 처음 보는 줄 */
            uint32_t id = (uint32_t)t->nuniq++;
            t->uniq[id] = ln;
            t->uhash[id] = h;
            t->slots[pos] = id + 1;
            return (int)id;
        }
        uint32_t id = v - 1;
        const Line *u = t->uniq[id];
        if (t->uhash[id] == h && u->len == ln->len &&
            memcmp(u->s, ln->s, ln->len) == 0)
            return (int)id;                  /* 내용까지 같은 줄 */
        pos = (pos + 1) & mask;              /* 선형 탐사 */
    }
}

/* ---------- Hirschberg (선형 공간 LCS) ---------- */

static const int *X, *Y;            /* 비교할 두 정수 수열 */
static unsigned char *mx, *my;      /* LCS에 포함되면 1 */
static int *F0, *F1, *G0, *G1;      /* 정방향/역방향 DP 행 버퍼 */

/* X[a0..a1) 와 Y[b0..b1) 의 LCS를 구해 mx, my에 표시 */
static void lcs_rec(int a0, int a1, int b0, int b1)
{
    /* 공통 접두부 */
    while (a0 < a1 && b0 < b1 && X[a0] == Y[b0]) {
        mx[a0] = my[b0] = 1;
        a0++; b0++;
    }
    /* 공통 접미부 */
    while (a0 < a1 && b0 < b1 && X[a1 - 1] == Y[b1 - 1]) {
        a1--; b1--;
        mx[a1] = my[b1] = 1;
    }
    if (a0 == a1 || b0 == b1)
        return;

    /* X 쪽이 한 줄이면 Y에서 같은 줄을 하나 찾으면 끝 */
    if (a1 - a0 == 1) {
        for (int j = b0; j < b1; j++) {
            if (Y[j] == X[a0]) {
                mx[a0] = my[j] = 1;
                break;
            }
        }
        return;
    }

    int mid = a0 + (a1 - a0) / 2;
    int len = b1 - b0;

    /* 정방향: F[j] = LCS(X[a0..mid), Y[b0..b0+j)) */
    int *prev = F0, *cur = F1;
    memset(prev, 0, (size_t)(len + 1) * sizeof(int));
    for (int i = a0; i < mid; i++) {
        int xi = X[i];
        cur[0] = 0;
        for (int j = 1; j <= len; j++) {
            if (xi == Y[b0 + j - 1])
                cur[j] = prev[j - 1] + 1;
            else
                cur[j] = prev[j] > cur[j - 1] ? prev[j] : cur[j - 1];
        }
        int *t = prev; prev = cur; cur = t;
    }
    int *F = prev;

    /* 역방향: G[j] = LCS(X[mid..a1), Y[b0+j..b1)) */
    prev = G0; cur = G1;
    memset(prev, 0, (size_t)(len + 1) * sizeof(int));
    for (int i = a1 - 1; i >= mid; i--) {
        int xi = X[i];
        cur[len] = 0;
        for (int j = len - 1; j >= 0; j--) {
            if (xi == Y[b0 + j])
                cur[j] = prev[j + 1] + 1;
            else
                cur[j] = prev[j] > cur[j + 1] ? prev[j] : cur[j + 1];
        }
        int *t = prev; prev = cur; cur = t;
    }
    int *G = prev;

    /* F[k] + G[k] 가 최대인 분할 지점 k */
    int best = -1, k = 0;
    for (int j = 0; j <= len; j++) {
        int s = F[j] + G[j];
        if (s > best) { best = s; k = j; }
    }

    /* 버퍼는 여기서 다 썼으므로 재귀 호출이 덮어써도 된다 */
    lcs_rec(a0, mid, b0, b0 + k);
    lcs_rec(mid, a1, b0 + k, b1);
}

/* ---------- 출력 ---------- */

static void print_line(char tag, const Line *ln)
{
    putchar(tag);
    fwrite(ln->s, 1, ln->len, stdout);
    putchar('\n');
}

/* ---------- main ---------- */

int main(int argc, char **argv)
{
    int changes_only = 0;
    int argi = 1;
    if (argi < argc && strcmp(argv[argi], "-c") == 0) {
        changes_only = 1;
        argi++;
    }
    if (argc - argi != 2) {
        fprintf(stderr, "사용법: %s [-c] old.txt new.txt\n", argv[0]);
        return 2;
    }

    TextFile A, B;
    read_file(argv[argi], &A);
    read_file(argv[argi + 1], &B);
    size_t n = A.n, m = B.n;

    if (n > 0x7fffffff || m > 0x7fffffff) {
        fprintf(stderr, "줄 수가 너무 많습니다\n");
        return 2;
    }

    /* 1) 줄 -> 정수 ID */
    Interner t;
    interner_init(&t, n + m);
    int *ida = xmalloc(n * sizeof(int));
    int *idb = xmalloc(m * sizeof(int));
    for (size_t i = 0; i < n; i++) ida[i] = intern(&t, &A.lines[i]);
    for (size_t j = 0; j < m; j++) idb[j] = intern(&t, &B.lines[j]);

    /* 2) 상대 파일에 없는 줄은 LCS 후보에서 제외 */
    unsigned char *inA = xcalloc(t.nuniq, 1);
    unsigned char *inB = xcalloc(t.nuniq, 1);
    for (size_t i = 0; i < n; i++) inA[ida[i]] = 1;
    for (size_t j = 0; j < m; j++) inB[idb[j]] = 1;

    int *xa = xmalloc(n * sizeof(int)), *posa = xmalloc(n * sizeof(int));
    int *yb = xmalloc(m * sizeof(int)), *posb = xmalloc(m * sizeof(int));
    int nx = 0, ny = 0;
    for (size_t i = 0; i < n; i++)
        if (inB[ida[i]]) { xa[nx] = ida[i]; posa[nx] = (int)i; nx++; }
    for (size_t j = 0; j < m; j++)
        if (inA[idb[j]]) { yb[ny] = idb[j]; posb[ny] = (int)j; ny++; }
    free(inA); free(inB);

    /* 3) Hirschberg로 LCS 계산 */
    X = xa; Y = yb;
    mx = xcalloc((size_t)nx, 1);
    my = xcalloc((size_t)ny, 1);
    F0 = xmalloc((size_t)(ny + 1) * sizeof(int));
    F1 = xmalloc((size_t)(ny + 1) * sizeof(int));
    G0 = xmalloc((size_t)(ny + 1) * sizeof(int));
    G1 = xmalloc((size_t)(ny + 1) * sizeof(int));
    lcs_rec(0, nx, 0, ny);

    /* 4) 필터링된 위치의 결과를 원래 줄 번호로 되돌림 */
    unsigned char *keepA = xcalloc(n, 1);
    unsigned char *keepB = xcalloc(m, 1);
    for (int i = 0; i < nx; i++) if (mx[i]) keepA[posa[i]] = 1;
    for (int j = 0; j < ny; j++) if (my[j]) keepB[posb[j]] = 1;

    /* 5) 출력: 공통 줄을 기준으로 삭제(-) 먼저, 추가(+) 다음 */
    static char outbuf[1 << 20];
    setvbuf(stdout, outbuf, _IOFBF, sizeof outbuf);

    size_t i = 0, j = 0, changed = 0;
    while (i < n || j < m) {
        if (i < n && !keepA[i]) {
            print_line('-', &A.lines[i++]);
            changed++;
        } else if (j < m && !keepB[j]) {
            print_line('+', &B.lines[j++]);
            changed++;
        } else {
            /* 여기 오면 A[i]와 B[j]는 서로 짝지어진 공통 줄 */
            if (!changes_only)
                print_line(' ', &A.lines[i]);
            i++; j++;
        }
    }
    fflush(stdout);

    fprintf(stderr, "삭제/추가된 줄: %zu\n", changed);

    /* 정리 */
    free(keepA); free(keepB);
    free(F0); free(F1); free(G0); free(G1);
    free(mx); free(my);
    free(xa); free(posa); free(yb); free(posb);
    free(ida); free(idb);
    free(t.slots); free(t.uniq); free(t.uhash);
    free(A.lines); free(B.lines);
    free(A.buf); free(B.buf);

    return changed ? 1 : 0;
}
```

## 빌드와 실행

```bash
gcc -O2 -o ldiff ldiff.c
./ldiff old.txt new.txt          # 공통 줄까지 모두 출력
./ldiff -c old.txt new.txt       # 바뀐 줄(-, +)만 출력
```

예를 들어

```
old.txt        new.txt
apple          apple
banana         blueberry
cherry         cherry
date           date
               egg
```

이면 출력은 다음과 같습니다.

```
 apple
-banana
+blueberry
 cherry
 date
+egg
```

## "변경 내역을 빠짐없이"에 대해

- LCS에 들어간 줄만 공통으로 처리하고, 나머지 줄은 **전부** `-` 또는 `+`로 출력합니다.
  출력 루프가 `i < n || j < m` 동안 돌기 때문에 어느 줄도 건너뛰지 않습니다.
- Hirschberg는 근사가 아니라 정확한 LCS를 구합니다. 따라서 `-`, `+` 줄 수의 합은 항상 `n + m - 2 × LCS길이`로 최소입니다.
- 줄 비교는 해시가 아니라 실제 바이트 비교(`memcmp`)로 확정하므로, 해시 충돌 때문에 다른 줄을 같은 줄로 보는 일은 없습니다.

## 알아 둘 한계

- **시간**: Hirschberg는 메모리 문제를 해결하지만 시간 복잡도는 여전히 O(n·m)입니다. 공통 접두/접미 제거와 "상대 파일에 없는 줄 제거" 덕분에 실제 파일에서는 대부분 훨씬 빠르지만, 양쪽 파일이 같은 몇 종류의 줄(예: 빈 줄, `}`)로 가득 차 있으면서 순서가 크게 다른 최악의 경우에는 10만 × 10만 연산의 몇 배가 돌아 수십 초가 걸릴 수 있습니다. 이런 경우까지 빠르게 하려면 Myers의 O(ND) 알고리즘(git diff 기본값)이나 비트 병렬 LCS를 쓰는 방법이 있습니다.
- **줄바꿈 문자**: CRLF(`\r\n`) 파일과 LF(`\n`) 파일을 비교하면 `\r` 때문에 모든 줄이 다르다고 나옵니다. 무시하고 싶다면 `read_file`에서 줄 끝의 `\r`을 잘라 내면 됩니다.
- **마지막 줄의 개행 유무**: 파일 끝에 개행이 있는지 없는지는 비교하지 않습니다(GNU diff의 `\ No newline at end of file` 같은 표시는 없음).
- **파일 크기**: 원문을 통째로 메모리에 올리므로 두 파일 합이 약 60MB를 넘으면 100MB 제한에 걸릴 수 있습니다. 그보다 큰 파일이라면 원문 대신 각 줄의 파일 오프셋만 저장하고 출력할 때 `fseek`로 다시 읽는 방식으로 바꾸면 됩니다.
