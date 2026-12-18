/* 프로젝트 17: 줄 단위 텍스트 비교기
 *   ./diff 옛파일 새파일
 * 1. 해시 테이블로 같은 줄에 같은 번호를 붙인다(해시가 같으면 내용까지 비교).
 * 2. 상대 파일에 없는 줄은 공통 줄이 될 수 없으므로 미리 뺀다.
 * 3. 앞뒤의 같은 줄을 잘라 내고, 가운데 지점을 찾아 반으로 나누는 일을 되풀이한다.
 *    가운데 지점에 필요한 LCS 표의 한 행은 64칸씩 묶은 비트 연산으로 구한다. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char *text;
    size_t *off; /* i번 줄은 text[off[i]]부터 off[i+1]-1 직전까지 */
    int lines;
} File;

static void *allocOrDie(size_t count, size_t size) {
    void *p = calloc(count ? count : 1, size);
    if (p == NULL) {
        fprintf(stderr, "메모리 부족\n");
        exit(2);
    }
    return p;
}

static size_t lineLen(const File *f, int i) { return f->off[i + 1] - 1 - f->off[i]; }
static const char *lineText(const File *f, int i) { return f->text + f->off[i]; }

static void readFile(const char *path, File *f) {
    FILE *fp = fopen(path, "rb");
    if (fp == NULL) {
        perror(path);
        exit(2);
    }
    size_t cap = 1 << 16, len = 0;
    char *buf = malloc(cap);
    if (buf == NULL) {
        fprintf(stderr, "메모리 부족\n");
        exit(2);
    }
    for (;;) {
        size_t got = fread(buf + len, 1, cap - len, fp);
        len += got;
        if (len < cap) break;
        char *bigger = realloc(buf, cap * 2);
        if (bigger == NULL) {
            fprintf(stderr, "메모리 부족\n");
            exit(2);
        }
        buf = bigger;
        cap *= 2;
    }
    if (ferror(fp)) {
        perror(path);
        exit(2);
    }
    fclose(fp);

    size_t lines = 0;
    for (size_t i = 0; i < len; i++)
        if (buf[i] == '\n') lines++;
    if (len > 0 && buf[len - 1] != '\n') lines++;

    f->text = buf;
    f->lines = (int)lines;
    f->off = allocOrDie(lines + 1, sizeof *f->off);
    size_t pos = 0;
    for (size_t i = 0; i < lines; i++) {
        f->off[i] = pos;
        const char *lf = memchr(buf + pos, '\n', len - pos);
        pos = lf ? (size_t)(lf - buf) + 1 : len + 1;
    }
    f->off[lines] = pos;
}

/* ---- 줄에 번호 붙이기 ---- */
typedef struct {
    const char *text;
    size_t len;
    uint64_t hash;
} Entry;

static Entry *entries;
static int entryCount;
static int *slots; /* 번호 + 1, 0이면 빈칸 */
static size_t slotMask;

static int internLine(const char *s, size_t len) {
    uint64_t h = 1469598103934665603ULL;
    for (size_t i = 0; i < len; i++) {
        h ^= (unsigned char)s[i];
        h *= 1099511628211ULL;
    }
    h ^= h >> 32;
    size_t k = (size_t)h & slotMask;
    while (slots[k] != 0) {
        const Entry *e = &entries[slots[k] - 1];
        if (e->hash == h && e->len == len && memcmp(e->text, s, len) == 0)
            return slots[k] - 1;
        k = (k + 1) & slotMask;
    }
    entries[entryCount].text = s;
    entries[entryCount].len = len;
    entries[entryCount].hash = h;
    slots[k] = ++entryCount;
    return entryCount - 1;
}

/* ---- LCS ---- */
static int *symA, *symB;   /* 상대 파일에도 있는 줄만 모은 번호 */
static int *origA, *origB; /* 원래 줄 위치 */
static char *keepA, *keepB;

/* 번호마다 'b의 어느 64칸 묶음의 어느 비트에 나오는가'를 연결 리스트로 둔다. */
typedef struct {
    uint64_t bits;
    int word;
    int next;
} Chunk;

static Chunk *chunks;
static int *firstChunk; /* 번호별 리스트의 머리, 없으면 -1 */
static uint64_t *V, *M;
static int *rowF, *rowG;

/* out[j] = LCS(a의 la줄, b의 앞 j줄). step이 -1이면 두 배열을 거꾸로 읽는다. */
static void lcsRow(const int *a, int la, const int *b, int lb, int step, int *out) {
    int words = (lb + 63) / 64;
    int used = 0;
    for (int j = 0; j < lb; j++) {
        int s = b[(ptrdiff_t)j * step];
        int c = firstChunk[s];
        if (c < 0 || chunks[c].word != j / 64) {
            chunks[used].bits = 0;
            chunks[used].word = j / 64;
            chunks[used].next = c;
            c = firstChunk[s] = used++;
        }
        chunks[c].bits |= (uint64_t)1 << (j % 64);
    }
    for (int w = 0; w < words; w++) V[w] = ~(uint64_t)0;

    for (int i = 0; i < la; i++) {
        int list = firstChunk[a[(ptrdiff_t)i * step]];
        if (list < 0) continue;
        for (int c = list; c >= 0; c = chunks[c].next) M[chunks[c].word] = chunks[c].bits;
        uint64_t carry = 0;
        for (int w = 0; w < words; w++) {
            uint64_t v = V[w], m = M[w];
            uint64_t sum = v + (v & m);
            uint64_t over = sum < v;
            uint64_t sum2 = sum + carry;
            carry = over | (sum2 < sum);
            V[w] = sum2 | (v & ~m);
        }
        for (int c = list; c >= 0; c = chunks[c].next) M[chunks[c].word] = 0;
    }

    /* V의 0인 비트가 LCS 길이가 1 늘어나는 자리다. */
    out[0] = 0;
    for (int j = 0; j < lb; j++)
        out[j + 1] = out[j] + (int)(1 - ((V[j / 64] >> (j % 64)) & 1));
    for (int j = 0; j < lb; j++) firstChunk[b[(ptrdiff_t)j * step]] = -1;
}

static void keepPair(int i, int j) {
    keepA[origA[i]] = 1;
    keepB[origB[j]] = 1;
}

/* symA[a0..a1)과 symB[b0..b1)의 LCS를 찾아 표시한다. a가 반씩 줄어 깊이는 log2(줄 수)다. */
static void solve(int a0, int a1, int b0, int b1) {
    while (a0 < a1 && b0 < b1 && symA[a0] == symB[b0]) keepPair(a0++, b0++);
    while (a0 < a1 && b0 < b1 && symA[a1 - 1] == symB[b1 - 1]) keepPair(--a1, --b1);
    if (a0 == a1 || b0 == b1) return;
    if (a1 - a0 == 1) {
        for (int j = b0; j < b1; j++) {
            if (symB[j] == symA[a0]) {
                keepPair(a0, j);
                return;
            }
        }
        return;
    }
    int mid = a0 + (a1 - a0) / 2;
    int lb = b1 - b0;
    lcsRow(symA + a0, mid - a0, symB + b0, lb, 1, rowF);
    lcsRow(symA + a1 - 1, a1 - mid, symB + b1 - 1, lb, -1, rowG);
    int best = -1, cut = 0;
    for (int j = 0; j <= lb; j++) {
        int total = rowF[j] + rowG[lb - j];
        if (total > best) {
            best = total;
            cut = j;
        }
    }
    if (best == 0) return;
    solve(a0, mid, b0, b0 + cut);
    solve(mid, a1, b0 + cut, b1);
}

static void printLine(char mark, const File *f, int i) {
    putchar(mark);
    fwrite(lineText(f, i), 1, lineLen(f, i), stdout);
    putchar('\n');
}

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "사용법: %s 옛파일 새파일\n", argv[0]);
        return 2;
    }
    File A, B;
    readFile(argv[1], &A);
    readFile(argv[2], &B);
    int na = A.lines, nb = B.lines;
    size_t total = (size_t)na + (size_t)nb;

    size_t slotCount = 16;
    while (slotCount < total * 2) slotCount *= 2;
    slotMask = slotCount - 1;
    slots = allocOrDie(slotCount, sizeof *slots);
    entries = allocOrDie(total, sizeof *entries);
    int *idA = allocOrDie((size_t)na, sizeof *idA);
    int *idB = allocOrDie((size_t)nb, sizeof *idB);
    for (int i = 0; i < na; i++) idA[i] = internLine(lineText(&A, i), lineLen(&A, i));
    for (int j = 0; j < nb; j++) idB[j] = internLine(lineText(&B, j), lineLen(&B, j));
    free(slots);
    free(entries);

    /* 양쪽에 다 있는 줄만 남긴다. */
    char *seen = allocOrDie((size_t)entryCount, 1);
    for (int i = 0; i < na; i++) seen[idA[i]] |= 1;
    for (int j = 0; j < nb; j++) seen[idB[j]] |= 2;
    symA = allocOrDie((size_t)na, sizeof *symA);
    symB = allocOrDie((size_t)nb, sizeof *symB);
    origA = allocOrDie((size_t)na, sizeof *origA);
    origB = allocOrDie((size_t)nb, sizeof *origB);
    int ca = 0, cb = 0;
    for (int i = 0; i < na; i++)
        if (seen[idA[i]] == 3) { symA[ca] = idA[i]; origA[ca++] = i; }
    for (int j = 0; j < nb; j++)
        if (seen[idB[j]] == 3) { symB[cb] = idB[j]; origB[cb++] = j; }

    keepA = allocOrDie((size_t)na, 1);
    keepB = allocOrDie((size_t)nb, 1);
    chunks = allocOrDie((size_t)cb, sizeof *chunks);
    firstChunk = allocOrDie((size_t)entryCount, sizeof *firstChunk);
    for (int s = 0; s < entryCount; s++) firstChunk[s] = -1;
    V = allocOrDie((size_t)cb / 64 + 1, sizeof *V);
    M = allocOrDie((size_t)cb / 64 + 1, sizeof *M);
    rowF = allocOrDie((size_t)cb + 1, sizeof *rowF);
    rowG = allocOrDie((size_t)cb + 1, sizeof *rowG);
    solve(0, ca, 0, cb);

    int i = 0, j = 0;
    while (i < na || j < nb) {
        while (i < na && !keepA[i]) printLine('-', &A, i++);
        while (j < nb && !keepB[j]) printLine('+', &B, j++);
        if (i < na && j < nb) {
            printLine(' ', &A, i);
            i++;
            j++;
        }
    }
    if (fflush(stdout) != 0 || ferror(stdout)) {
        perror("출력");
        return 2;
    }
    return 0; /* 메모리는 프로그램이 끝나며 함께 풀린다 */
}
