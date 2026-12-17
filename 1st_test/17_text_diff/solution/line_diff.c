/*
 * 문제 17: 줄 단위 텍스트 비교기(허시버그 방식)
 *
 * 1) 두 파일의 줄을 읽고, 해시 테이블로 내용이 같은 줄에 같은 번호를 붙입니다.
 *    해시값이 같으면 문자열을 한 번 더 비교합니다(--hash-only를 주면 이 확인을 빼고
 *    해시값을 그대로 번호로 씁니다. 충돌이 어떤 결과를 내는지 보여 주기 위한 옵션).
 * 2) 앞뒤에서 똑같은 줄을 잘라 냅니다.
 * 3) 남은 범위는 허시버그 방식으로 풉니다. 표를 두 줄만 쓰며 앞에서 채운 마지막 줄과
 *    뒤에서 채운 마지막 줄을 더해 최장 공통 부분 수열이 지나가는 가운데 지점을 찾고,
 *    그 지점에서 문제를 반으로 나눠 다시 풉니다.
 * 4) 지워진 줄은 "-", 추가된 줄은 "+", 같은 줄은 " "를 붙여 출력합니다.
 *
 * 사용법: ./line_diff 옛파일 새파일 [--hash-only] [--quiet]
 *   --quiet: 변경 내역 대신 요약(공통 줄, 지운 줄, 추가한 줄, 계산한 칸 수, 최대 메모리)만 출력
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>

/* ---------- 줄 읽기 ---------- */
typedef struct {
    char **text;
    int *id;
    int count;
} Lines;

static char *read_file(const char *path, long *size)
{
    FILE *f = fopen(path, "rb");
    if (!f) { perror(path); exit(1); }
    fseek(f, 0, SEEK_END);
    *size = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = malloc(*size + 1);
    if (fread(buf, 1, *size, f) != (size_t)*size) { perror("read"); exit(1); }
    buf[*size] = '\0';
    fclose(f);
    return buf;
}

static void split_lines(char *buf, long size, Lines *L)
{
    int cap = 1024;
    L->text = malloc(sizeof(char *) * cap);
    L->count = 0;
    char *p = buf, *end = buf + size;
    while (p < end) {
        char *nl = memchr(p, '\n', end - p);
        if (!nl) nl = end;
        *nl = '\0';
        if (L->count == cap) { cap *= 2; L->text = realloc(L->text, sizeof(char *) * cap); }
        L->text[L->count++] = p;
        p = nl + 1;
    }
    L->id = malloc(sizeof(int) * (L->count + 1));
}

/* ---------- 줄 번호 붙이기(13장 해시 테이블, 체이닝) ---------- */
#define BUCKETS (1 << 20)
typedef struct Entry { unsigned int hash; const char *text; int id; struct Entry *next; } Entry;
static Entry *bucket[BUCKETS];
static int next_id;
static int hash_only;
static long same_hash_diff_text;   /* 해시값은 같은데 내용이 다른 줄을 만난 횟수 */

static unsigned int hash_line(const char *s)        /* 31을 곱해 더하는 해시(32비트) */
{
    unsigned int h = 0;
    while (*s) h = h * 31 + (unsigned char)*s++;
    return h;
}

static int line_id(const char *s)
{
    unsigned int h = hash_line(s);
    if (hash_only) return (int)(h & 0x7fffffff); /* 해시값을 그대로 번호로(위험) */
    int collided = 0;
    for (Entry *e = bucket[h % BUCKETS]; e; e = e->next) {
        if (e->hash != h) continue;
        if (strcmp(e->text, s) == 0) return e->id;   /* 해시가 같으면 문자열로 확인 */
        collided = 1;
    }
    if (collided) same_hash_diff_text++;
    Entry *e = malloc(sizeof(Entry));
    e->hash = h; e->text = s; e->id = next_id++;
    e->next = bucket[h % BUCKETS];
    bucket[h % BUCKETS] = e;
    return e->id;
}

/* ---------- 허시버그 ---------- */
static int *A, *B;                  /* 줄 번호 배열 */
static int *row_tmp;                /* 표를 채울 때 쓰는 작업용 줄 하나(나머지 한 줄은 결과 배열) */
static long long cells;             /* 계산한 칸 수 */

/* 출력 대신 쌓아 두는 변경 내역: 'k'(같음), '-', '+' 와 줄 위치 */
static char *op_kind;
static int *op_line;
static long op_count;

static void emit(char kind, int line) { op_kind[op_count] = kind; op_line[op_count] = line; op_count++; }

/* A[a0..a1), B[b0..b1)에서 앞에서부터 LCS 길이의 마지막 줄을 out에 (길이 b1-b0+1) */
static void lcs_forward(int a0, int a1, int b0, int b1, int *out)
{
    int m = b1 - b0;
    int *prev = out, *cur = row_tmp;
    for (int j = 0; j <= m; j++) prev[j] = 0;
    for (int i = a0; i < a1; i++) {
        cur[0] = 0;
        for (int j = 1; j <= m; j++) {
            if (A[i] == B[b0 + j - 1]) cur[j] = prev[j - 1] + 1;
            else cur[j] = prev[j] > cur[j - 1] ? prev[j] : cur[j - 1];
        }
        cells += m;
        memcpy(prev, cur, sizeof(int) * (m + 1));
    }
}

/* 뒤에서부터: out[j] = A[a0..a1)과 B[b0+j..b1)의 LCS 길이 */
static void lcs_backward(int a0, int a1, int b0, int b1, int *out)
{
    int m = b1 - b0;
    int *prev = out, *cur = row_tmp;
    for (int j = 0; j <= m; j++) prev[j] = 0;
    for (int i = a1 - 1; i >= a0; i--) {
        cur[m] = 0;
        for (int j = m - 1; j >= 0; j--) {
            if (A[i] == B[b0 + j]) cur[j] = prev[j + 1] + 1;
            else cur[j] = prev[j] > cur[j + 1] ? prev[j] : cur[j + 1];
        }
        cells += m;
        memcpy(prev, cur, sizeof(int) * (m + 1));
    }
}

static void hirschberg(int a0, int a1, int b0, int b1)
{
    if (a1 - a0 == 0) { for (int j = b0; j < b1; j++) emit('+', j); return; }
    if (b1 - b0 == 0) { for (int i = a0; i < a1; i++) emit('-', i); return; }
    if (a1 - a0 == 1) {                         /* 한 줄짜리: 같은 줄이 있으면 그 줄만 남김 */
        int match = -1;
        for (int j = b0; j < b1; j++) if (B[j] == A[a0]) { match = j; break; }
        if (match < 0) { emit('-', a0); for (int j = b0; j < b1; j++) emit('+', j); return; }
        for (int j = b0; j < match; j++) emit('+', j);
        emit('k', a0);
        for (int j = match + 1; j < b1; j++) emit('+', j);
        return;
    }
    int mid = (a0 + a1) / 2, m = b1 - b0;
    int *f = malloc(sizeof(int) * (m + 1)), *g = malloc(sizeof(int) * (m + 1));
    lcs_forward(a0, mid, b0, b1, f);
    lcs_backward(mid, a1, b0, b1, g);
    int best = -1, split = 0;
    for (int j = 0; j <= m; j++)                /* 가운데 지점: 앞 + 뒤가 가장 큰 곳 */
        if (f[j] + g[j] > best) { best = f[j] + g[j]; split = j; }
    free(f); free(g);
    hirschberg(a0, mid, b0, b0 + split);
    hirschberg(mid, a1, b0 + split, b1);
}

int main(int argc, char **argv)
{
    if (argc < 3) { fprintf(stderr, "사용법: %s 옛파일 새파일 [--hash-only] [--quiet]\n", argv[0]); return 1; }
    int quiet = 0;
    for (int i = 3; i < argc; i++) {
        if (strcmp(argv[i], "--hash-only") == 0) hash_only = 1;
        if (strcmp(argv[i], "--quiet") == 0) quiet = 1;
    }
    long size_a, size_b;
    char *buf_a = read_file(argv[1], &size_a), *buf_b = read_file(argv[2], &size_b);
    Lines La, Lb;
    split_lines(buf_a, size_a, &La);
    split_lines(buf_b, size_b, &Lb);
    for (int i = 0; i < La.count; i++) La.id[i] = line_id(La.text[i]);
    for (int j = 0; j < Lb.count; j++) Lb.id[j] = line_id(Lb.text[j]);
    A = La.id; B = Lb.id;
    int n = La.count, m = Lb.count;

    op_kind = malloc(n + m + 1);
    op_line = malloc(sizeof(int) * (n + m + 1));
    row_tmp = malloc(sizeof(int) * (m + 1));

    int pre = 0;                                /* 앞에서 똑같은 줄 */
    while (pre < n && pre < m && A[pre] == B[pre]) pre++;
    int suf = 0;                                /* 뒤에서 똑같은 줄 */
    while (suf < n - pre && suf < m - pre && A[n - 1 - suf] == B[m - 1 - suf]) suf++;

    for (int i = 0; i < pre; i++) emit('k', i);
    hirschberg(pre, n - suf, pre, m - suf);
    for (int i = n - suf; i < n; i++) emit('k', i);

    /* 출력하면서 옛 파일과 새 파일이 그대로 다시 만들어지는지 확인 */
    int ia = 0, ib = 0, ok = 1;
    long common = 0, deleted = 0, added = 0;
    for (long k = 0; k < op_count; k++) {
        if (op_kind[k] == 'k') {
            if (op_line[k] != ia || strcmp(La.text[ia], Lb.text[ib]) != 0) ok = 0;
            if (!quiet) printf(" %s\n", La.text[ia]);
            ia++; ib++; common++;
        } else if (op_kind[k] == '-') {
            if (op_line[k] != ia) ok = 0;
            if (!quiet) printf("-%s\n", La.text[ia]);
            ia++; deleted++;
        } else {
            if (op_line[k] != ib) ok = 0;
            if (!quiet) printf("+%s\n", Lb.text[ib]);
            ib++; added++;
        }
    }
    if (ia != n || ib != m) ok = 0;

    struct rusage ru;
    getrusage(RUSAGE_SELF, &ru);
    fprintf(quiet ? stdout : stderr,
            "줄 %d / %d, 앞뒤에서 잘라 낸 줄 %d + %d, 공통 %ld, 지움 %ld, 추가 %ld, 계산한 칸 %lld, "
            "해시만 같고 내용이 다른 줄 %ld, 최대 메모리 %.1fMB, 두 파일 복원: %s\n",
            n, m, pre, suf, common, deleted, added, cells, same_hash_diff_text, ru.ru_maxrss / 1024.0,
            ok ? "통과" : "실패(같다고 한 줄의 내용이 다름)");
    return 0;
}
