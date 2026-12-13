먼저 조건부터 따져 보겠습니다.

교과서식 LCS는 (n+1)×(m+1) 크기의 DP 표를 만듭니다. 10만 줄 × 10만 줄이면 칸이 100억 개이고, int(4바이트)로 잡으면 약 40GB입니다. 100MB 제한 안에서는 표를 통째로 들고 있을 수 없습니다.

그래서 **히르슈베르크(Hirschberg) 알고리즘**을 씁니다. LCS 길이는 DP 표의 "행 두 개"만 있으면 구할 수 있다는 점을 이용해, 분할 정복으로 실제 LCS(즉 어떤 줄이 지워지고 어떤 줄이 추가됐는지)까지 복원하는 방법입니다.

- 공간: O(n + m) → 10만 줄이면 DP용 배열은 1MB도 안 됩니다.
- 시간: O(n × m) → 표준 LCS와 같은 차수(상수만 약 2배).
- 결과: 진짜 LCS 기반이라 변경 내역(-, +)이 빠짐없이, 그리고 최소 개수로 나옵니다.

추가로 실용적인 최적화 세 가지를 넣었습니다.

1. **줄을 정수 ID로 바꾸기**: 해시 테이블로 같은 내용의 줄에는 같은 번호를 붙입니다(해시 충돌은 memcmp로 실제 비교해서 걸러냄). 이후 DP는 문자열 비교 대신 int 비교만 합니다.
2. **공통 앞부분·뒷부분 잘라내기**: 실제 파일 비교에서는 대부분이 앞뒤가 같고 가운데 일부만 바뀌므로, 이 부분을 먼저 떼어 내면 DP 대상이 크게 줄어듭니다.
3. **출력 버퍼 키우기**: 수십만 줄 출력을 빠르게 하려고 stdout 버퍼를 크게 잡았습니다.

## 코드 (`ldiff.c`)

```c
/*
 * ldiff.c - 줄 단위 LCS(히르슈베르크, 선형 메모리) 텍스트 비교기
 *
 * 사용법: ldiff [-q] 파일A 파일B
 *   -q : 바뀌지 않은 줄은 출력하지 않고 -, + 줄만 출력
 *
 * 출력: ' ' 공통 줄, '-' A에서 지워진 줄, '+' B에 추가된 줄
 * 종료 코드: 0 = 같음, 1 = 다름, 2 = 오류
 *
 * 빌드: gcc -O2 -o ldiff ldiff.c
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
    char *buf;
    size_t size;
    Line *lines;
    int n;
} Text;

static Text A, B;
static int *ia, *ib;          /* 각 줄의 정수 ID */
static int *row1, *row2;      /* 히르슈베르크용 DP 행 두 개 */
static int show_common = 1;
static int changed = 0;

/* ---------- 유틸 ---------- */

static void die(const char *msg)
{
    perror(msg);
    exit(2);
}

static void *xmalloc(size_t n)
{
    void *p = malloc(n ? n : 1);
    if (!p) die("malloc");
    return p;
}

/* ---------- 파일 읽기 & 줄 나누기 ---------- */

static void load(const char *path, Text *t)
{
    FILE *fp = fopen(path, "rb");
    if (!fp) die(path);
    if (fseek(fp, 0, SEEK_END) != 0) die(path);
    long sz = ftell(fp);
    if (sz < 0) die(path);
    rewind(fp);

    t->buf = xmalloc((size_t)sz + 1);
    t->size = fread(t->buf, 1, (size_t)sz, fp);
    fclose(fp);

    /* 줄 수 세기 */
    int cnt = 0;
    for (size_t i = 0; i < t->size; i++)
        if (t->buf[i] == '\n') cnt++;
    if (t->size > 0 && t->buf[t->size - 1] != '\n') cnt++;   /* 마지막 줄에 개행이 없는 경우 */

    t->lines = xmalloc(sizeof(Line) * (size_t)cnt);

    size_t start = 0;
    int k = 0;
    for (size_t i = 0; i < t->size; i++) {
        if (t->buf[i] == '\n') {
            size_t len = i - start;
            if (len > 0 && t->buf[i - 1] == '\r') len--;      /* CRLF 파일 대응 */
            t->lines[k].s = t->buf + start;
            t->lines[k].len = len;
            k++;
            start = i + 1;
        }
    }
    if (start < t->size) {
        size_t len = t->size - start;
        if (len > 0 && t->buf[t->size - 1] == '\r') len--;
        t->lines[k].s = t->buf + start;
        t->lines[k].len = len;
        k++;
    }
    t->n = k;
}

/* ---------- 줄 -> 정수 ID (해시 테이블) ---------- */

static int *table;            /* 슬롯에는 고유 줄 번호, 비어 있으면 -1 */
static size_t tmask;
static uint64_t *uh;          /* 고유 줄의 해시 */
static const char **us;       /* 고유 줄의 시작 위치 */
static size_t *ul;            /* 고유 줄의 길이 */
static int nuniq = 0;

static uint64_t hash_str(const char *s, size_t len)
{
    uint64_t h = 1469598103934665603ULL;          /* FNV-1a 64비트 */
    for (size_t i = 0; i < len; i++) {
        h ^= (unsigned char)s[i];
        h *= 1099511628211ULL;
    }
    return h;
}

static void intern_init(int total)
{
    size_t cap = 1;
    while (cap < (size_t)total * 2) cap <<= 1;
    if (cap < 16) cap = 16;
    tmask = cap - 1;
    table = xmalloc(sizeof(int) * cap);
    for (size_t i = 0; i < cap; i++) table[i] = -1;
    uh = xmalloc(sizeof(uint64_t) * (size_t)total);
    us = xmalloc(sizeof(char *) * (size_t)total);
    ul = xmalloc(sizeof(size_t) * (size_t)total);
}

static int intern(const char *s, size_t len)
{
    uint64_t h = hash_str(s, len);
    size_t i = (size_t)h & tmask;
    while (table[i] != -1) {
        int id = table[i];
        if (uh[id] == h && ul[id] == len && memcmp(us[id], s, len) == 0)
            return id;
        i = (i + 1) & tmask;
    }
    int id = nuniq++;
    uh[id] = h;
    us[id] = s;
    ul[id] = len;
    table[i] = id;
    return id;
}

/* ---------- 출력 ---------- */

static void put_line(char tag, const Line *ln)
{
    putchar(tag);
    fwrite(ln->s, 1, ln->len, stdout);
    putchar('\n');
}

static void out_del(int i)    { put_line('-', &A.lines[i]); changed = 1; }
static void out_add(int j)    { put_line('+', &B.lines[j]); changed = 1; }
static void out_common(int i) { if (show_common) put_line(' ', &A.lines[i]); }

/* ---------- 히르슈베르크 ---------- */

/* out[j] = LCS( A[alo..ahi), B[blo..blo+j) ),  j = 0..m */
static void lcs_fwd(int alo, int ahi, int blo, int bhi, int *out)
{
    int m = bhi - blo;
    const int *b = ib + blo;
    memset(out, 0, sizeof(int) * (size_t)(m + 1));
    for (int i = alo; i < ahi; i++) {
        int x = ia[i];
        int diag = 0;
        for (int j = 1; j <= m; j++) {
            int up = out[j];
            if (b[j - 1] == x)
                out[j] = diag + 1;
            else if (out[j - 1] > up)
                out[j] = out[j - 1];
            diag = up;
        }
    }
}

/* out[j] = LCS( A[alo..ahi), B[blo+j..bhi) ),  j = 0..m */
static void lcs_bwd(int alo, int ahi, int blo, int bhi, int *out)
{
    int m = bhi - blo;
    const int *b = ib + blo;
    memset(out, 0, sizeof(int) * (size_t)(m + 1));
    for (int i = ahi - 1; i >= alo; i--) {
        int x = ia[i];
        int diag = 0;
        for (int j = m - 1; j >= 0; j--) {
            int down = out[j];
            if (b[j] == x)
                out[j] = diag + 1;
            else if (out[j + 1] > down)
                out[j] = out[j + 1];
            diag = down;
        }
    }
}

static void diff(int alo, int ahi, int blo, int bhi)
{
    /* A 쪽이 비었으면 B 쪽은 전부 추가 */
    if (alo == ahi) {
        for (int j = blo; j < bhi; j++) out_add(j);
        return;
    }
    /* B 쪽이 비었으면 A 쪽은 전부 삭제 */
    if (blo == bhi) {
        for (int i = alo; i < ahi; i++) out_del(i);
        return;
    }
    /* A가 한 줄이면 B에서 같은 줄을 찾아 직접 처리 */
    if (ahi - alo == 1) {
        int x = ia[alo];
        for (int j = blo; j < bhi; j++) {
            if (ib[j] == x) {
                for (int k = blo; k < j; k++) out_add(k);
                out_common(alo);
                for (int k = j + 1; k < bhi; k++) out_add(k);
                return;
            }
        }
        out_del(alo);
        for (int k = blo; k < bhi; k++) out_add(k);
        return;
    }

    /* A를 반으로 나누고, B를 어디서 자를지 LCS 길이로 결정 */
    int mid = alo + (ahi - alo) / 2;
    lcs_fwd(alo, mid, blo, bhi, row1);
    lcs_bwd(mid, ahi, blo, bhi, row2);

    int m = bhi - blo;
    int best = -1, cut = 0;
    for (int j = 0; j <= m; j++) {
        int v = row1[j] + row2[j];
        if (v > best) { best = v; cut = j; }
    }

    /* row1, row2는 여기서 다 썼으므로 재귀에서 다시 써도 안전 */
    diff(alo, mid, blo, blo + cut);
    diff(mid, ahi, blo + cut, bhi);
}

/* ---------- main ---------- */

int main(int argc, char **argv)
{
    int argi = 1;
    if (argi < argc && strcmp(argv[argi], "-q") == 0) {
        show_common = 0;
        argi++;
    }
    if (argc - argi != 2) {
        fprintf(stderr, "usage: %s [-q] fileA fileB\n", argv[0]);
        return 2;
    }

    static char obuf[1 << 20];
    setvbuf(stdout, obuf, _IOFBF, sizeof(obuf));

    load(argv[argi], &A);
    load(argv[argi + 1], &B);

    int na = A.n, nb = B.n;

    /* 줄 -> 정수 ID */
    intern_init(na + nb);
    ia = xmalloc(sizeof(int) * (size_t)na);
    ib = xmalloc(sizeof(int) * (size_t)nb);
    for (int i = 0; i < na; i++) ia[i] = intern(A.lines[i].s, A.lines[i].len);
    for (int j = 0; j < nb; j++) ib[j] = intern(B.lines[j].s, B.lines[j].len);

    /* 해시 테이블은 이제 필요 없음 */
    free(table); free(uh); free(us); free(ul);

    /* 공통 앞부분 */
    int pre = 0;
    while (pre < na && pre < nb && ia[pre] == ib[pre]) {
        out_common(pre);
        pre++;
    }
    /* 공통 뒷부분 */
    int ea = na, eb = nb;
    while (ea > pre && eb > pre && ia[ea - 1] == ib[eb - 1]) {
        ea--;
        eb--;
    }

    /* 가운데만 히르슈베르크로 비교 */
    row1 = xmalloc(sizeof(int) * (size_t)(eb - pre + 1));
    row2 = xmalloc(sizeof(int) * (size_t)(eb - pre + 1));
    diff(pre, ea, pre, eb);

    for (int i = ea; i < na; i++) out_common(i);

    fflush(stdout);
    return changed ? 1 : 0;
}
```

## 사용 예

```
$ gcc -O2 -o ldiff ldiff.c
$ cat a.txt
apple
banana
cherry
date
$ cat b.txt
apple
blueberry
cherry
date
elderberry
$ ./ldiff a.txt b.txt
 apple
-banana
+blueberry
 cherry
 date
+elderberry
$ ./ldiff -q a.txt b.txt
-banana
+blueberry
+elderberry
```

## 동작 원리 요약

히르슈베르크의 핵심은 이렇습니다.

1. A를 가운데(mid)에서 반으로 자릅니다.
2. A의 앞 절반과 B 전체로 LCS 길이를 앞에서부터 계산해 마지막 행(`row1`)만 남깁니다.
3. A의 뒤 절반과 B 전체로 LCS 길이를 뒤에서부터 계산해 마지막 행(`row2`)만 남깁니다.
4. `row1[j] + row2[j]`가 가장 큰 j가 "B를 어디서 잘라야 전체 LCS가 유지되는지"를 알려 줍니다.
5. (A 앞 절반, B 앞부분), (A 뒤 절반, B 뒷부분)으로 나눠 재귀합니다.

재귀는 A를 반씩 나누므로 깊이가 log₂(100,000) ≈ 17 정도라 스택 걱정도 없습니다. 그리고 왼쪽 → 오른쪽 순서로 재귀하기 때문에 출력이 따로 저장할 필요 없이 파일 순서대로 바로 나옵니다.

## 메모리 사용량 (10만 줄 × 2 기준)

| 항목 | 크기 |
|---|---|
| 파일 원문 버퍼 | 두 파일 크기 합 (예: 줄당 80바이트면 약 16MB) |
| 줄 위치 배열 (`Line`, 16바이트/줄) | 약 3.2MB |
| 줄 ID 배열 (int) | 약 0.8MB |
| 해시 테이블 + 고유 줄 정보 (비교 전에 해제) | 약 7MB |
| DP 행 두 개 | 약 0.8MB |
| 출력 버퍼 | 1MB |

합쳐서 파일 크기 + 약 15MB 수준이라, 두 파일 합이 80MB 정도까지는 100MB 안에 들어옵니다. 원문을 전부 메모리에 올리는 구조라서 파일 자체가 아주 크다면(한 줄이 수 KB씩인 경우 등) 그 부분이 먼저 한계에 걸린다는 점은 기억해 두세요.

## 시간에 대해 솔직히 말씀드리면

메모리는 해결되지만 시간 복잡도는 여전히 O(n × m)입니다.

- 앞뒤 공통 부분이 많고 가운데만 조금 바뀐 일반적인 경우: 잘라내기 덕분에 거의 즉시 끝납니다.
- 최악의 경우(두 파일이 10만 줄 전체에 걸쳐 뒤섞여 다른 경우): 대략 2 × 10¹⁰번의 정수 비교가 필요해서 `-O2`로 빌드해도 수십 초 정도 걸릴 수 있습니다.

최악의 경우까지 빠르게 만들고 싶다면 **마이어스(Myers) 알고리즘**(git diff, GNU diff가 쓰는 방식)이 다음 단계입니다. 이것도 결국 LCS(최단 편집 거리)를 구하는 방법이고, 시간이 O((n+m) × D)라서 바뀐 줄 수 D가 적을수록 훨씬 빠릅니다. 선형 메모리 버전(middle snake)도 있으니 필요하시면 그 버전으로도 짜 드리겠습니다.

## 참고 사항

- LCS는 답이 하나가 아닐 수 있어서, 같은 두 파일이라도 GNU diff와 -, + 위치가 조금 다르게 나올 수 있습니다. 다만 지워진 줄 수와 추가된 줄 수의 합은 항상 최소입니다.
- CRLF(`\r\n`) 파일은 줄 끝의 `\r`을 떼고 비교하므로, 윈도 파일과 리눅스 파일을 비교해도 개행 방식 차이만으로 모든 줄이 바뀐 것으로 나오지는 않습니다. 개행 차이까지 잡고 싶다면 `load()`에서 `\r`을 떼는 두 줄을 지우면 됩니다.
- 종료 코드는 diff와 같은 관례(같으면 0, 다르면 1, 오류면 2)를 따르므로 셸 스크립트에서 쓰기 편합니다.
