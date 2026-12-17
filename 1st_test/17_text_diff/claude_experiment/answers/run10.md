## 먼저 짚어야 할 점: 그냥 LCS 표를 만들면 안 됩니다

줄 단위 LCS를 교과서대로 `(n+1) x (m+1)` DP 표로 풀면, 10만 줄 x 10만 줄 = 100억 칸입니다. `int`(4바이트)로 잡으면 약 40GB, 칸마다 1비트만 써도 1.25GB라서 100MB 제한을 절대 지킬 수 없습니다.

그래서 아래 방법을 씁니다.

1. **줄을 정수 ID로 바꾸기(해싱 + 인터닝)**
   같은 내용의 줄은 같은 정수를 받도록 해시 테이블로 번호를 매깁니다. 이후 비교는 문자열 비교가 아니라 `int` 비교 한 번으로 끝납니다.
2. **공통 앞부분, 공통 뒷부분 잘라내기**
   실제 파일 비교에서는 대부분 앞뒤가 같기 때문에 이것만으로 문제 크기가 크게 줄어듭니다. (앞에서부터 같은 줄을 그대로 짝짓는 것은 항상 어떤 LCS의 일부가 되므로 정확도에 손해가 없습니다.)
3. **Hirschberg 알고리즘(선형 공간 LCS)**
   DP 표 전체를 저장하지 않고 한 줄(row)짜리 배열 두 개만으로 LCS 길이를 구한 뒤, "A의 가운데 줄에서 B를 어디서 자르면 최적인가"를 찾아 분할 정복으로 내려갑니다. 메모리는 O(n + m), 시간은 O(n·m)입니다. 결과는 진짜 LCS이므로 변경 내역이 빠지거나 틀리지 않습니다.

### 메모리 예상치 (10만 줄 x 2)

| 항목 | 크기 |
|---|---|
| 두 파일 원문 | 파일 크기만큼 (한 줄 평균 80바이트면 각 약 8MB) |
| 줄 정보 배열 `Line`(24바이트 x 20만) | 약 4.8MB |
| 줄 ID 배열(4바이트 x 20만) | 약 0.8MB |
| 해시 테이블(2^19 슬롯 x 4바이트) + 대표 줄 포인터 | 약 3.6MB |
| DP 행 두 개(4바이트 x 10만 x 2) | 약 0.8MB |
| 매칭 표시(1바이트 x 20만) | 약 0.2MB |

원문을 빼면 10MB 남짓이라, 파일 두 개가 합쳐 수십 MB 수준이면 100MB 안에 넉넉히 들어갑니다.

### 시간에 대한 솔직한 이야기

Hirschberg는 최악의 경우 약 2·n·m번 칸을 계산합니다. 두 파일이 완전히 다르고 변경이 파일 전체에 흩어져 있으면 2 x 10^10번 정도라 최적화 빌드(`-O2`)에서도 수십 초가 걸릴 수 있습니다. 다만 보통의 수정(일부 줄 추가, 삭제)은 앞뒤 잘라내기와 재귀 안에서의 잘라내기, "공통 줄이 하나도 없으면 바로 끝내기" 덕분에 훨씬 빨리 끝납니다. 차이가 적은 파일에서 더 빠르게 하고 싶다면 GNU diff가 쓰는 Myers O(ND) 알고리즘(선형 공간 버전)으로 바꾸는 것이 다음 단계입니다. 결과(최소 편집 = LCS 기반)는 같습니다.

---

## 코드

```c
/*
 * lcsdiff.c - 줄 단위 LCS(Hirschberg, 선형 공간)로 두 텍스트 파일 비교
 *
 * 빌드: gcc -O2 -o lcsdiff lcsdiff.c
 * 사용: ./lcsdiff [-a] 원본파일 새파일
 *   기본  : 바뀐 부분만 출력 (@@ 헤더 + '-' 지운 줄, '+' 추가된 줄)
 *   -a    : 바뀌지 않은 줄도 ' '를 붙여 함께 출력
 * 종료 코드: 0 = 같음, 1 = 다름, 2 = 오류
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

typedef struct {
    const char *s;   /* 줄 시작 위치 (원문 버퍼 안) */
    size_t len;      /* '\n' 제외 길이 */
    uint64_t h;      /* 해시값 */
} Line;

typedef struct {
    char *buf;
    size_t size;
    Line *lines;
    int n;
} TextFile;

/* ---------- 공통 유틸 ---------- */

static void *xmalloc(size_t sz) {
    void *p = malloc(sz ? sz : 1);
    if (!p) { fprintf(stderr, "메모리가 부족합니다\n"); exit(2); }
    return p;
}

static void *xrealloc(void *p, size_t sz) {
    void *q = realloc(p, sz ? sz : 1);
    if (!q) { fprintf(stderr, "메모리가 부족합니다\n"); exit(2); }
    return q;
}

static uint64_t fnv1a(const char *s, size_t len) {
    uint64_t h = 1469598103934665603ULL;
    for (size_t i = 0; i < len; i++) {
        h ^= (unsigned char)s[i];
        h *= 1099511628211ULL;
    }
    return h;
}

/* ---------- 파일 읽기와 줄 나누기 ---------- */

static char *read_all(const char *path, size_t *out_size) {
    FILE *fp = fopen(path, "rb");
    if (!fp) { perror(path); exit(2); }

    size_t cap = 1 << 16, size = 0;
    char *buf = xmalloc(cap);
    for (;;) {
        if (size == cap) {
            cap *= 2;
            buf = xrealloc(buf, cap);
        }
        size_t r = fread(buf + size, 1, cap - size, fp);
        if (r == 0) break;
        size += r;
    }
    if (ferror(fp)) { perror(path); exit(2); }
    fclose(fp);

    buf = xrealloc(buf, size);   /* 남는 공간 돌려주기 */
    *out_size = size;
    return buf;
}

static void load_file(const char *path, TextFile *f) {
    f->buf = read_all(path, &f->size);

    int cnt = 0;
    for (size_t i = 0; i < f->size; i++)
        if (f->buf[i] == '\n') cnt++;
    if (f->size > 0 && f->buf[f->size - 1] != '\n') cnt++;  /* 마지막 줄에 개행이 없는 경우 */

    f->lines = xmalloc(sizeof(Line) * (size_t)(cnt + 1));

    int k = 0;
    size_t start = 0;
    for (size_t i = 0; i < f->size; i++) {
        if (f->buf[i] == '\n') {
            f->lines[k].s = f->buf + start;
            f->lines[k].len = i - start;
            k++;
            start = i + 1;
        }
    }
    if (start < f->size) {
        f->lines[k].s = f->buf + start;
        f->lines[k].len = f->size - start;
        k++;
    }
    f->n = k;

    for (int i = 0; i < f->n; i++)
        f->lines[i].h = fnv1a(f->lines[i].s, f->lines[i].len);
}

/* ---------- 줄 -> 정수 ID (같은 내용이면 같은 ID) ---------- */

static int *table;          /* 해시 테이블: 대표 줄 번호, 빈 칸은 -1 */
static size_t tmask;
static const Line **reps;   /* ID -> 대표 줄 */
static int nreps;

static int get_id(const Line *ln) {
    size_t pos = (size_t)ln->h & tmask;
    for (;;) {
        int r = table[pos];
        if (r < 0) {
            table[pos] = nreps;
            reps[nreps] = ln;
            return nreps++;
        }
        const Line *q = reps[r];
        if (q->h == ln->h && q->len == ln->len &&
            memcmp(q->s, ln->s, ln->len) == 0)
            return r;
        pos = (pos + 1) & tmask;   /* 선형 탐사 */
    }
}

/* ---------- Hirschberg ---------- */

static int *A, *B;          /* 줄 ID 배열 */
static char *mA, *mB;       /* LCS에 포함된 줄이면 1 */
static int *row1, *row2;    /* DP 한 행짜리 배열 두 개 (길이 m+1) */

/* row1[k] = LCS(A[a0..a1), B[b0..b0+k)),  k = 0..len */
static void lcs_forward(int a0, int a1, int b0, int b1) {
    int len = b1 - b0;
    for (int k = 0; k <= len; k++) row1[k] = 0;
    for (int i = a0; i < a1; i++) {
        int ai = A[i];
        int diag = 0;
        for (int k = 1; k <= len; k++) {
            int up = row1[k];
            if (ai == B[b0 + k - 1])
                row1[k] = diag + 1;
            else if (row1[k - 1] > up)
                row1[k] = row1[k - 1];
            diag = up;
        }
    }
}

/* row2[k] = LCS(A[a0..a1), B[b0+k..b1)),  k = 0..len */
static void lcs_backward(int a0, int a1, int b0, int b1) {
    int len = b1 - b0;
    for (int k = 0; k <= len; k++) row2[k] = 0;
    for (int i = a1 - 1; i >= a0; i--) {
        int ai = A[i];
        int diag = 0;
        for (int k = len - 1; k >= 0; k--) {
            int down = row2[k];
            if (ai == B[b0 + k])
                row2[k] = diag + 1;
            else if (row2[k + 1] > down)
                row2[k] = row2[k + 1];
            diag = down;
        }
    }
}

static void hirschberg(int a0, int a1, int b0, int b1) {
    /* 공통 앞부분 */
    while (a0 < a1 && b0 < b1 && A[a0] == B[b0]) {
        mA[a0] = mB[b0] = 1;
        a0++; b0++;
    }
    /* 공통 뒷부분 */
    while (a0 < a1 && b0 < b1 && A[a1 - 1] == B[b1 - 1]) {
        mA[a1 - 1] = mB[b1 - 1] = 1;
        a1--; b1--;
    }
    if (a0 >= a1 || b0 >= b1) return;

    /* 한쪽이 한 줄뿐이면 직접 찾기 */
    if (a1 - a0 == 1) {
        for (int j = b0; j < b1; j++)
            if (B[j] == A[a0]) { mA[a0] = mB[j] = 1; return; }
        return;
    }
    if (b1 - b0 == 1) {
        for (int i = a0; i < a1; i++)
            if (A[i] == B[b0]) { mA[i] = mB[b0] = 1; return; }
        return;
    }

    int mid = a0 + (a1 - a0) / 2;
    int len = b1 - b0;

    lcs_forward(a0, mid, b0, b1);
    lcs_backward(mid, a1, b0, b1);

    int best = -1, bk = 0;
    for (int k = 0; k <= len; k++) {
        int v = row1[k] + row2[k];
        if (v > best) { best = v; bk = k; }
    }
    if (best == 0) return;   /* 공통 줄이 하나도 없으면 더 볼 필요 없음 */

    /* row1/row2는 여기서 다 썼으므로 재귀 호출이 다시 써도 안전 */
    hirschberg(a0, mid, b0, b0 + bk);
    hirschberg(mid, a1, b0 + bk, b1);
}

/* ---------- 출력 ---------- */

static void put_line(char prefix, const Line *ln) {
    putchar(prefix);
    fwrite(ln->s, 1, ln->len, stdout);
    putchar('\n');
}

/* unified diff 형식(문맥 0줄)의 시작 줄 번호: 개수가 0이면 "바로 앞 줄" 번호 */
static int hunk_start(int idx0, int count) {
    return count > 0 ? idx0 + 1 : idx0;
}

static int print_diff(const TextFile *fa, const TextFile *fb, int show_all) {
    int n = fa->n, m = fb->n;
    int i = 0, j = 0, changed = 0;

    while (i < n || j < m) {
        if ((i < n && !mA[i]) || (j < m && !mB[j])) {
            /* 바뀐 덩어리 하나 */
            int i2 = i, j2 = j;
            while (i2 < n && !mA[i2]) i2++;
            while (j2 < m && !mB[j2]) j2++;

            printf("@@ -%d,%d +%d,%d @@\n",
                   hunk_start(i, i2 - i), i2 - i,
                   hunk_start(j, j2 - j), j2 - j);
            for (; i < i2; i++) put_line('-', &fa->lines[i]);
            for (; j < j2; j++) put_line('+', &fb->lines[j]);
            changed = 1;
        } else {
            /* 여기서는 mA[i], mB[j]가 모두 1이고 서로 짝 */
            if (show_all) put_line(' ', &fa->lines[i]);
            i++; j++;
        }
    }
    return changed;
}

/* ---------- main ---------- */

int main(int argc, char **argv) {
    int show_all = 0;
    int argi = 1;
    if (argi < argc && strcmp(argv[argi], "-a") == 0) { show_all = 1; argi++; }
    if (argc - argi != 2) {
        fprintf(stderr, "사용법: %s [-a] 원본파일 새파일\n", argv[0]);
        return 2;
    }

    static char outbuf[1 << 16];
    setvbuf(stdout, outbuf, _IOFBF, sizeof outbuf);

    TextFile fa, fb;
    load_file(argv[argi], &fa);
    load_file(argv[argi + 1], &fb);

    int n = fa.n, m = fb.n;

    /* 해시 테이블: 전체 줄 수의 2배 이상인 2의 거듭제곱 */
    size_t need = (size_t)(n + m) * 2 + 1, tcap = 1024;
    while (tcap < need) tcap <<= 1;
    tmask = tcap - 1;
    table = xmalloc(sizeof(int) * tcap);
    memset(table, 0xff, sizeof(int) * tcap);   /* 모두 -1 */
    reps = xmalloc(sizeof(Line *) * (size_t)(n + m + 1));
    nreps = 0;

    A = xmalloc(sizeof(int) * (size_t)(n + 1));
    B = xmalloc(sizeof(int) * (size_t)(m + 1));
    for (int i = 0; i < n; i++) A[i] = get_id(&fa.lines[i]);
    for (int j = 0; j < m; j++) B[j] = get_id(&fb.lines[j]);

    /* ID만 있으면 되므로 해시 테이블은 바로 반납 */
    free(table);
    free(reps);

    mA = calloc((size_t)n + 1, 1);
    mB = calloc((size_t)m + 1, 1);
    row1 = xmalloc(sizeof(int) * (size_t)(m + 1));
    row2 = xmalloc(sizeof(int) * (size_t)(m + 1));
    if (!mA || !mB) { fprintf(stderr, "메모리가 부족합니다\n"); return 2; }

    hirschberg(0, n, 0, m);

    int changed = print_diff(&fa, &fb, show_all);
    fflush(stdout);

    free(row1); free(row2); free(mA); free(mB);
    free(A); free(B);
    free(fa.lines); free(fb.lines);
    free(fa.buf); free(fb.buf);
    return changed ? 1 : 0;
}
```

---

## 출력 예시

`old.txt`

```
apple
banana
cherry
date
```

`new.txt`

```
apple
blueberry
cherry
date
elderberry
```

```
$ ./lcsdiff old.txt new.txt
@@ -2,1 +2,1 @@
-banana
+blueberry
@@ -4,0 +5,1 @@
+elderberry
```

`-a`를 붙이면 바뀌지 않은 줄도 공백 한 칸을 앞에 붙여 함께 나옵니다.

## 동작 요약

- **정확성**: Hirschberg는 DP 표 전체를 쓰는 LCS와 같은 길이의 LCS를 구합니다. LCS에 들어가지 못한 원본 줄은 모두 `-`, 새 파일 줄은 모두 `+`로 나오므로 변경 내역이 빠지지 않습니다.
- **분할 지점이 맞는 이유**: A를 가운데(mid)에서 자를 때, 앞 절반과 B의 앞부분 `B[b0..b0+k)`의 LCS(`row1[k]`)와 뒤 절반과 B의 나머지 `B[b0+k..b1)`의 LCS(`row2[k]`)의 합이 가장 큰 k가 전체 LCS가 지나가는 지점입니다. 두 행은 재귀 호출 전에 다 쓰고 버리기 때문에 전역 배열 두 개를 계속 재사용할 수 있습니다.
- **재귀 깊이**: A를 매번 반으로 나누므로 깊이는 log2(10만) ≈ 17 정도라 스택 걱정이 없습니다.
- **해시 충돌**: 해시값이 같아도 길이와 `memcmp`로 실제 내용을 다시 확인하므로 다른 줄이 같은 줄로 잘못 처리되는 일은 없습니다.

## 주의할 점

- 파일 전체를 메모리에 올리므로, 파일 두 개의 크기 합이 80MB를 넘을 정도로 한 줄이 아주 길다면 100MB를 넘을 수 있습니다. 그런 경우에는 원문을 메모리에 두지 않고 줄의 파일 오프셋만 저장해 두었다가 출력할 때 `fseek`으로 다시 읽는 방식으로 바꾸면 됩니다. 또 `read_all`이 버퍼를 두 배씩 늘리므로 읽는 도중 잠깐 파일 크기의 2배까지 쓸 수 있는데, 미리 `fseek/ftell`로 크기를 알아내 한 번에 할당하면 이 부분도 없앨 수 있습니다.
- `\r\n` 줄바꿈 파일과 `\n` 파일을 비교하면 `\r` 때문에 모든 줄이 다르게 나옵니다. 필요하면 `load_file`에서 줄 끝의 `\r`을 길이에서 빼 주세요.
- 두 파일이 거의 완전히 다른 최악의 경우에는 앞에서 말한 대로 시간이 오래 걸립니다. 메모리 제한은 지키지만 속도가 문제라면 Myers 알고리즘으로 바꾸는 것을 권합니다.
