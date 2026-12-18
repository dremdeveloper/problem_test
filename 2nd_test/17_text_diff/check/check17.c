/*
 * 문제 17 확인 도구: 변경 내역이 빠짐없고, 가장 적은 변경인지 확인합니다.
 *
 * 실행: ./check17 옛파일 새파일 변경내역파일 [최장공통부분수열길이]
 *       네 번째 값을 주면 직접 계산하지 않고 그 값과 비교합니다(10만 줄 파일은 안내 문서의 99324).
 * 변경 내역 형식: 한 줄에 하나씩, 같은 줄은 " 내용", 지운 줄은 "-내용", 추가한 줄은 "+내용"
 * 통과 조건
 *   1. " "과 "-" 줄을 차례로 이으면 옛 파일과 똑같고, " "과 "+" 줄을 이으면 새 파일과 똑같다
 *   2. 지운 줄 수 + 추가한 줄 수가 가장 적은 값(옛 줄 수 + 새 줄 수 - 2 × 최장 공통 부분 수열 길이)과 같다
 * 가장 적은 값은 마이어스(Myers)의 O((N + M) × D) 방법으로 구합니다(D는 가장 적은 변경 수).
 * 바뀐 줄이 적을수록 빠르고, 두 파일이 거의 다르면 오래 걸립니다.
 * 파일은 '\n'으로 줄을 나눕니다(마지막 줄 끝에 '\n'이 없어도 한 줄로 셉니다).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { char **text; int count; } Lines;

static char *read_file(const char *path, long *size)
{
    FILE *f = fopen(path, "rb");
    if (!f) { perror(path); exit(2); }
    fseek(f, 0, SEEK_END); *size = ftell(f); fseek(f, 0, SEEK_SET);
    char *buf = malloc(*size + 1);
    if (fread(buf, 1, *size, f) != (size_t)*size) { perror(path); exit(2); }
    buf[*size] = '\0';
    fclose(f);
    return buf;
}

static void split_lines(char *buf, long size, Lines *L, int strip_cr)
{
    int cap = 1024;
    L->text = malloc(sizeof(char *) * cap); L->count = 0;
    char *p = buf, *end = buf + size;
    while (p < end) {
        char *nl = memchr(p, '\n', end - p);
        if (!nl) nl = end;
        *nl = '\0';
        /* 윈도우에서 텍스트 모드로 쓴 변경 내역은 줄 끝에 CR이 붙으므로 떼어 냅니다. */
        if (strip_cr && nl > p && nl[-1] == '\r') nl[-1] = '\0';
        if (L->count == cap) { cap *= 2; L->text = realloc(L->text, sizeof(char *) * cap); }
        L->text[L->count++] = p;
        p = nl + 1;
    }
}

/* 내용이 같은 줄에 같은 번호를 붙입니다(해시값이 같으면 문자열까지 비교). */
#define BUCKETS (1 << 20)
typedef struct Entry { unsigned h; const char *s; int id; struct Entry *next; } Entry;
static Entry *bucket[BUCKETS];
static int next_id;
static int line_id(const char *s)
{
    unsigned h = 2166136261u;
    for (const char *p = s; *p; p++) { h ^= (unsigned char)*p; h *= 16777619u; }
    for (Entry *e = bucket[h & (BUCKETS - 1)]; e; e = e->next) if (e->h == h && strcmp(e->s, s) == 0) return e->id;
    Entry *e = malloc(sizeof *e);
    e->h = h; e->s = s; e->id = next_id++; e->next = bucket[h & (BUCKETS - 1)]; bucket[h & (BUCKETS - 1)] = e;
    return e->id;
}

/* 마이어스 방법: 지우기와 넣기만으로 A를 B로 바꾸는 가장 적은 변경 수 D */
static long min_edits(const int *A, int n, const int *B, int m)
{
    int max = n + m, off = max + 1;
    int *V = malloc(sizeof(int) * (2 * (size_t)max + 3));
    V[off + 1] = 0;
    for (int d = 0; d <= max; d++) {
        for (int k = -d; k <= d; k += 2) {
            int x = (k == -d || (k != d && V[off + k - 1] < V[off + k + 1])) ? V[off + k + 1] : V[off + k - 1] + 1;
            int y = x - k;
            while (x < n && y < m && A[x] == B[y]) { x++; y++; }
            V[off + k] = x;
            if (x >= n && y >= m) { free(V); return d; }
        }
    }
    free(V);
    return max;
}

int main(int argc, char **argv)
{
    if (argc != 4 && argc != 5) { fprintf(stderr, "사용법: %s 옛파일 새파일 변경내역파일 [최장공통부분수열길이]\n", argv[0]); return 2; }
    long sa, sb, sd;
    char *ba = read_file(argv[1], &sa), *bb = read_file(argv[2], &sb), *bd = read_file(argv[3], &sd);
    Lines La, Lb, Ld;
    split_lines(ba, sa, &La, 0); split_lines(bb, sb, &Lb, 0); split_lines(bd, sd, &Ld, 1);

    int ia = 0, ib = 0, ok = 1;
    long kept = 0, del = 0, add = 0;
    for (int k = 0; k < Ld.count && ok; k++) {
        char c = Ld.text[k][0];
        const char *body = Ld.text[k][0] ? Ld.text[k] + 1 : "";
        if (c == ' ') {
            if (ia >= La.count || ib >= Lb.count || strcmp(La.text[ia], body) || strcmp(Lb.text[ib], body)) {
                printf("변경 내역 %d번째 줄: 같은 줄이라고 했지만 옛 파일 %d번째 줄, 새 파일 %d번째 줄과 맞지 않습니다\n", k + 1, ia + 1, ib + 1); ok = 0;
            }
            ia++; ib++; kept++;
        } else if (c == '-') {
            if (ia >= La.count || strcmp(La.text[ia], body)) { printf("변경 내역 %d번째 줄: 지운 줄이 옛 파일 %d번째 줄과 다릅니다\n", k + 1, ia + 1); ok = 0; }
            ia++; del++;
        } else if (c == '+') {
            if (ib >= Lb.count || strcmp(Lb.text[ib], body)) { printf("변경 내역 %d번째 줄: 추가한 줄이 새 파일 %d번째 줄과 다릅니다\n", k + 1, ib + 1); ok = 0; }
            ib++; add++;
        } else { printf("변경 내역 %d번째 줄이 ' ', '-', '+'로 시작하지 않습니다\n", k + 1); ok = 0; }
    }
    if (ok && (ia != La.count || ib != Lb.count)) {
        printf("변경 내역이 빠졌습니다: 옛 파일 %d줄 중 %d줄, 새 파일 %d줄 중 %d줄만 나옵니다\n", La.count, ia, Lb.count, ib); ok = 0;
    }
    printf("옛 파일 %d줄, 새 파일 %d줄, 변경 내역: 같음 %ld, 지움 %ld, 추가 %ld\n", La.count, Lb.count, kept, del, add);
    if (ok && argc == 5) {
        long lcs = atol(argv[4]);
        printf("주어진 최장 공통 부분 수열 길이 %ld, 이 변경 내역에서 그대로 남긴 줄 %ld\n", lcs, kept);
        if (kept != lcs) { printf("그대로 남긴 줄 수가 최장 공통 부분 수열 길이와 다릅니다\n"); ok = 0; }
    } else if (ok) {
        int *A = malloc(sizeof(int) * (La.count + 1)), *B = malloc(sizeof(int) * (Lb.count + 1));
        for (int i = 0; i < La.count; i++) A[i] = line_id(La.text[i]);
        for (int j = 0; j < Lb.count; j++) B[j] = line_id(Lb.text[j]);
        long d = min_edits(A, La.count, B, Lb.count);
        printf("가장 적은 변경 수 %ld, 이 변경 내역의 변경 수 %ld\n", d, del + add);
        if (del + add != d) { printf("더 적은 변경으로 바꿀 수 있습니다\n"); ok = 0; }
    }
    printf("결과: %s\n", ok ? "통과" : "실패");
    return ok ? 0 : 1;
}
