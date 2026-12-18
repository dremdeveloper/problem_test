/* 프로젝트 17 텍스트 비교기
 * 사용법: ./diff 옛파일 새파일
 *
 * 1. 해시 테이블로 내용이 같은 줄에 같은 번호를 붙인다(해시값이 같으면 내용도 비교).
 * 2. 앞뒤의 같은 줄을 잘라 내고, 옛 파일을 반으로 나눠 최장 공통 부분 수열이
 *    지나가는 가운데 지점을 찾는다(허시버그의 방법).
 * 3. 표의 한 줄은 이웃한 칸의 차이가 0 아니면 1이므로 비트로 저장해 64칸씩 계산한다. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char *text;
    size_t *start; /* 줄 i는 text[start[i]] 이상 text[start[i + 1]] 미만, LF 포함 */
    int *id;
    char *keep;
    int lines;
} File;

static File oldFile, newFile;

/* 줄 번호(id)마다 하나씩 */
static int *headOf, *countOf, *slotOf;
/* 새 파일의 줄마다 하나씩 */
static int *nextPos, *forwardLen, *backwardLen;
/* 비트 배열 */
static uint64_t *row, *sparse, *dense;

static void die(const char *message) {
    fprintf(stderr, "%s\n", message);
    exit(2);
}

static void *allocate(size_t count, size_t size) {
    void *p = calloc(count + 1, size);
    if (p == NULL) die("메모리가 부족합니다.");
    return p;
}

static void readFile(const char *path, File *f) {
    FILE *fp = fopen(path, "rb");
    if (fp == NULL) die("파일을 열 수 없습니다.");
    if (fseek(fp, 0, SEEK_END) != 0) die("파일 크기를 알 수 없습니다.");
    long end = ftell(fp);
    if (end < 0 || fseek(fp, 0, SEEK_SET) != 0) die("파일 크기를 알 수 없습니다.");
    size_t size = (size_t)end;
    f->text = malloc(size + 1);
    if (f->text == NULL) die("메모리가 부족합니다.");
    if (fread(f->text, 1, size, fp) != size) die("파일을 읽지 못했습니다.");
    fclose(fp);
    if (size > 0 && f->text[size - 1] != '\n') f->text[size++] = '\n';

    int lines = 0;
    for (size_t i = 0; i < size; i++) lines += f->text[i] == '\n';
    f->lines = lines;
    f->start = allocate((size_t)lines + 1, sizeof *f->start);
    f->id = allocate((size_t)lines, sizeof *f->id);
    f->keep = allocate((size_t)lines, sizeof *f->keep);
    int n = 0;
    for (size_t i = 0; i < size; i++)
        if (f->text[i] == '\n') f->start[++n] = i + 1;
}

/* 내용이 같은 줄에 같은 번호를 붙이고 번호의 개수를 돌려준다 */
static int numberLines(void) {
    size_t total = (size_t)oldFile.lines + (size_t)newFile.lines;
    size_t capacity = 16;
    while (capacity < total * 2) capacity *= 2;
    int *table = allocate(capacity, sizeof *table); /* 0이면 빈칸, 아니면 번호 + 1 */
    const char **body = allocate(total, sizeof *body);
    size_t *length = allocate(total, sizeof *length);
    uint64_t *hash = allocate(total, sizeof *hash);
    int ids = 0;
    File *files[2] = {&oldFile, &newFile};
    for (int k = 0; k < 2; k++) {
        File *f = files[k];
        for (int i = 0; i < f->lines; i++) {
            const char *s = f->text + f->start[i];
            size_t len = f->start[i + 1] - f->start[i];
            uint64_t h = UINT64_C(14695981039346656037); /* FNV-1a */
            for (size_t c = 0; c < len; c++) {
                h ^= (unsigned char)s[c];
                h *= UINT64_C(1099511628211);
            }
            size_t at = (size_t)(h ^ (h >> 32)) & (capacity - 1);
            while (table[at] != 0) {
                int id = table[at] - 1;
                if (hash[id] == h && length[id] == len && memcmp(body[id], s, len) == 0) break;
                at = (at + 1) & (capacity - 1);
            }
            if (table[at] == 0) {
                body[ids] = s;
                length[ids] = len;
                hash[ids] = h;
                table[at] = ++ids;
            }
            f->id[i] = table[at] - 1;
        }
    }
    free(table);
    free((void *)body);
    free(length);
    free(hash);
    return ids;
}

/* 비트 j가 0이면 표의 j + 1번 칸이 j번 칸보다 1 크다는 뜻이다 */
static void advanceRow(const uint64_t *match, int words) {
    uint64_t carry = 0;
    for (int w = 0; w < words; w++) {
        uint64_t v = row[w];
        uint64_t sum = v + (v & match[w]);
        uint64_t carry1 = sum < v;
        uint64_t sum2 = sum + carry;
        uint64_t carry2 = sum2 < sum;
        carry = carry1 | carry2;
        row[w] = sum2 | (v & ~match[w]);
    }
}

/* out[j] = 옛 파일의 a[0..n-1]과 새 파일의 b 앞 j줄의 최장 공통 부분 수열 길이.
 * reverse가 1이면 두 구간을 모두 뒤에서부터 읽는다 */
static void lastRow(const int *a, int n, const int *b, int m, int reverse, int *out) {
    int words = (m + 63) / 64, slots = 0;
    for (int w = 0; w < words; w++) row[w] = ~UINT64_C(0);

    for (int j = 0; j < m; j++) countOf[b[j]]++;
    /* words번보다 많이 나오는 줄은 64가지 미만이므로 비트 배열을 통째로 만들어 둔다 */
    for (int j = 0; j < m; j++)
        if (countOf[b[j]] > words && slotOf[b[j]] < 0) slotOf[b[j]] = slots++;
    memset(dense, 0, (size_t)slots * (size_t)words * sizeof *dense);
    for (int j = 0; j < m; j++) {
        int id = b[reverse ? m - 1 - j : j];
        if (slotOf[id] >= 0) {
            uint64_t *bits = dense + (size_t)slotOf[id] * (size_t)words;
            bits[j >> 6] |= UINT64_C(1) << (j & 63);
        } else {
            nextPos[j] = headOf[id];
            headOf[id] = j;
        }
    }

    for (int i = 0; i < n; i++) {
        int id = a[reverse ? n - 1 - i : i];
        if (slotOf[id] >= 0) {
            advanceRow(dense + (size_t)slotOf[id] * (size_t)words, words);
        } else if (headOf[id] >= 0) {
            for (int j = headOf[id]; j >= 0; j = nextPos[j])
                sparse[j >> 6] |= UINT64_C(1) << (j & 63);
            advanceRow(sparse, words);
            for (int j = headOf[id]; j >= 0; j = nextPos[j]) sparse[j >> 6] = 0;
        }
    }

    out[0] = 0;
    for (int j = 0; j < m; j++)
        out[j + 1] = out[j] + (int)(((row[j >> 6] >> (j & 63)) & 1) ^ 1);

    for (int j = 0; j < m; j++) {
        countOf[b[j]] = 0;
        slotOf[b[j]] = -1;
        headOf[b[j]] = -1;
    }
}

/* 옛 파일 [x, x + n)과 새 파일 [y, y + m)에서 그대로 남길 줄을 표시한다 */
static void solve(int x, int n, int y, int m) {
    const int *a = oldFile.id, *b = newFile.id;
    while (n > 0 && m > 0 && a[x] == b[y]) {
        oldFile.keep[x++] = 1;
        newFile.keep[y++] = 1;
        n--;
        m--;
    }
    while (n > 0 && m > 0 && a[x + n - 1] == b[y + m - 1]) {
        oldFile.keep[x + n - 1] = 1;
        newFile.keep[y + m - 1] = 1;
        n--;
        m--;
    }
    if (n == 0 || m == 0) return;
    if (n == 1) {
        for (int j = 0; j < m; j++)
            if (a[x] == b[y + j]) {
                oldFile.keep[x] = 1;
                newFile.keep[y + j] = 1;
                return;
            }
        return;
    }
    if (m == 1) {
        for (int i = 0; i < n; i++)
            if (a[x + i] == b[y]) {
                oldFile.keep[x + i] = 1;
                newFile.keep[y] = 1;
                return;
            }
        return;
    }

    int half = n / 2;
    lastRow(a + x, half, b + y, m, 0, forwardLen);
    lastRow(a + x + half, n - half, b + y, m, 1, backwardLen);
    int best = -1, split = 0;
    for (int j = 0; j <= m; j++) {
        int total = forwardLen[j] + backwardLen[m - j];
        if (total > best) {
            best = total;
            split = j;
        }
    }
    if (best == 0) return;
    solve(x, half, y, split);
    solve(x + half, n - half, y + split, m - split);
}

static void printLine(char mark, const File *f, int i) {
    size_t len = f->start[i + 1] - f->start[i];
    putchar(mark);
    fwrite(f->text + f->start[i], 1, len, stdout);
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "사용법: %s 옛파일 새파일\n", argv[0]);
        return 2;
    }
    readFile(argv[1], &oldFile);
    readFile(argv[2], &newFile);
    int ids = numberLines();

    size_t columns = (size_t)newFile.lines;
    size_t words = (columns + 63) / 64;
    headOf = allocate((size_t)ids, sizeof *headOf);
    countOf = allocate((size_t)ids, sizeof *countOf);
    slotOf = allocate((size_t)ids, sizeof *slotOf);
    for (int i = 0; i < ids; i++) headOf[i] = slotOf[i] = -1;
    nextPos = allocate(columns, sizeof *nextPos);
    forwardLen = allocate(columns + 1, sizeof *forwardLen);
    backwardLen = allocate(columns + 1, sizeof *backwardLen);
    row = allocate(words, sizeof *row);
    sparse = allocate(words, sizeof *sparse);
    dense = allocate(words * 64, sizeof *dense);

    solve(0, oldFile.lines, 0, newFile.lines);

    int i = 0, j = 0;
    while (i < oldFile.lines || j < newFile.lines) {
        if (i < oldFile.lines && !oldFile.keep[i]) {
            printLine('-', &oldFile, i++);
        } else if (j < newFile.lines && !newFile.keep[j]) {
            printLine('+', &newFile, j++);
        } else {
            printLine(' ', &oldFile, i++);
            j++;
        }
    }
    if (fflush(stdout) != 0 || ferror(stdout)) die("출력하지 못했습니다.");
    return 0;
}
