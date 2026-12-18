/* 프로젝트 17: 줄 단위 텍스트 비교기
 *   ./diff 옛파일 새파일
 *
 * 1. 내용이 같은 줄에 같은 번호를 붙인다(해시가 같으면 문자열도 비교한다).
 * 2. 한쪽 파일에만 있는 줄은 공통 줄이 될 수 없으므로 먼저 삭제나 추가로 정한다.
 * 3. 남은 줄은 앞뒤의 같은 줄을 잘라 내고, 양 끝에서 동시에 탐색해 최적 경로의
 *    가운데 지점을 찾은 뒤 둘로 나눠 되풀이한다(마이어스의 선형 메모리 방법). */
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *text;
    int len;
} Line;

typedef struct {
    char *data;
    Line *line;
    int n;
    int *id;             /* 줄 번호(내용이 같으면 같은 번호) */
    unsigned char *mark; /* 1이면 공통 줄이 아님(삭제 또는 추가) */
    int *seq;            /* 2단계를 거치고 남은 줄의 id */
    int *where;          /* 남은 줄의 원래 위치 */
    int m;               /* 남은 줄 수 */
} File;

static void die(const char *msg) {
    fprintf(stderr, "diff: %s\n", msg);
    exit(2);
}

static void *xmalloc(size_t size) {
    void *p = malloc(size > 0 ? size : 1);
    if (p == NULL) die("메모리 부족");
    return p;
}

static void load(const char *path, File *f) {
    FILE *fp = fopen(path, "rb");
    if (fp == NULL) {
        perror(path);
        exit(2);
    }
    size_t cap = 1 << 16, size = 0, got;
    char *data = xmalloc(cap);
    while ((got = fread(data + size, 1, cap - size, fp)) > 0) {
        size += got;
        if (size == cap) {
            cap *= 2;
            data = realloc(data, cap);
            if (data == NULL) die("메모리 부족");
        }
    }
    if (ferror(fp)) die("파일을 읽지 못했습니다");
    fclose(fp);
    f->data = data;

    size_t lines = 0;
    for (size_t i = 0; i < size; i++) lines += data[i] == '\n';
    if (size > 0 && data[size - 1] != '\n') lines++; /* 마지막 LF가 없는 줄 */
    if (lines > INT_MAX / 4) die("줄이 너무 많습니다");
    f->n = (int)lines;
    f->line = xmalloc(lines * sizeof *f->line);
    f->id = xmalloc(lines * sizeof *f->id);
    f->mark = xmalloc(lines);
    memset(f->mark, 0, lines);
    f->seq = xmalloc(lines * sizeof *f->seq);
    f->where = xmalloc(lines * sizeof *f->where);
    f->m = 0;

    size_t begin = 0;
    for (int i = 0; i < f->n; i++) {
        size_t end = begin;
        while (end < size && data[end] != '\n') end++;
        f->line[i].text = data + begin;
        f->line[i].len = (int)(end - begin);
        begin = end + 1;
    }
}

/* ---- 해시 테이블: 줄 내용 -> 번호 ---- */

#define BUCKETS (1 << 18)

typedef struct {
    uint64_t hash;
    const Line *line;
    int next;
    unsigned char seen; /* 1: 옛 파일에 있음, 2: 새 파일에 있음 */
} Entry;

static int *bucket;
static Entry *entry;
static int entries = 0;

static uint64_t hash_line(const Line *l) {
    uint64_t h = UINT64_C(14695981039346656037); /* FNV-1a */
    for (int i = 0; i < l->len; i++) {
        h ^= (unsigned char)l->text[i];
        h *= UINT64_C(1099511628211);
    }
    return h;
}

static int intern(const Line *l, unsigned char which) {
    uint64_t h = hash_line(l);
    int b = (int)((h ^ (h >> 32)) & (BUCKETS - 1));
    for (int e = bucket[b]; e >= 0; e = entry[e].next) {
        const Line *o = entry[e].line;
        if (entry[e].hash == h && o->len == l->len &&
            memcmp(o->text, l->text, (size_t)l->len) == 0) {
            entry[e].seen |= which;
            return e;
        }
    }
    entry[entries].hash = h;
    entry[entries].line = l;
    entry[entries].next = bucket[b];
    entry[entries].seen = which;
    bucket[b] = entries;
    return entries++;
}

/* 두 파일에 모두 있는 줄만 seq에 남긴다. */
static void keep_shared(File *f) {
    for (int i = 0; i < f->n; i++) {
        if (entry[f->id[i]].seen == 3) {
            f->seq[f->m] = f->id[i];
            f->where[f->m] = i;
            f->m++;
        } else {
            f->mark[i] = 1;
        }
    }
}

/* ---- 비교 ---- */

static File oldf, newf;
static int *fd, *bd; /* 대각선 d = x - y마다 앞쪽/뒤쪽 탐색이 이른 x */

/* 최적 경로 위의 가운데 지점을 찾는다.
 * 두 구간 모두 비어 있지 않고, 앞뒤의 같은 줄은 이미 잘라 낸 상태여야 한다. */
static void find_middle(int xoff, int xlim, int yoff, int ylim, int *xmid, int *ymid) {
    const int *xv = oldf.seq, *yv = newf.seq;
    int dmin = xoff - ylim, dmax = xlim - yoff;
    int fmid = xoff - yoff, bmid = xlim - ylim;
    int fmin = fmid, fmax = fmid, bmin = bmid, bmax = bmid;
    int odd = (fmid - bmid) & 1;
    fd[fmid] = xoff;
    bd[bmid] = xlim;
    for (;;) {
        /* 앞쪽 탐색을 편집 한 번만큼 늘린다 */
        if (fmin > dmin) { fmin--; fd[fmin - 1] = -1; } else fmin++;
        if (fmax < dmax) { fmax++; fd[fmax + 1] = -1; } else fmax--;
        for (int d = fmax; d >= fmin; d -= 2) {
            int lo = fd[d - 1], hi = fd[d + 1];
            int x = lo < hi ? hi : lo + 1;
            int y = x - d;
            while (x < xlim && y < ylim && xv[x] == yv[y]) { x++; y++; }
            fd[d] = x;
            if (odd && bmin <= d && d <= bmax && bd[d] <= x) {
                *xmid = x;
                *ymid = y;
                return;
            }
        }
        /* 뒤쪽 탐색을 편집 한 번만큼 늘린다 */
        if (bmin > dmin) { bmin--; bd[bmin - 1] = INT_MAX; } else bmin++;
        if (bmax < dmax) { bmax++; bd[bmax + 1] = INT_MAX; } else bmax--;
        for (int d = bmax; d >= bmin; d -= 2) {
            int lo = bd[d - 1], hi = bd[d + 1];
            int x = lo < hi ? lo : hi - 1;
            int y = x - d;
            while (xoff < x && yoff < y && xv[x - 1] == yv[y - 1]) { x--; y--; }
            bd[d] = x;
            if (!odd && fmin <= d && d <= fmax && x <= fd[d]) {
                *xmid = x;
                *ymid = y;
                return;
            }
        }
    }
}

static void compare(int xoff, int xlim, int yoff, int ylim) {
    const int *xv = oldf.seq, *yv = newf.seq;
    while (xoff < xlim && yoff < ylim && xv[xoff] == yv[yoff]) { xoff++; yoff++; }
    while (xoff < xlim && yoff < ylim && xv[xlim - 1] == yv[ylim - 1]) { xlim--; ylim--; }
    if (xoff == xlim) {
        for (int y = yoff; y < ylim; y++) newf.mark[newf.where[y]] = 1;
    } else if (yoff == ylim) {
        for (int x = xoff; x < xlim; x++) oldf.mark[oldf.where[x]] = 1;
    } else {
        int x, y;
        find_middle(xoff, xlim, yoff, ylim, &x, &y);
        compare(xoff, x, yoff, y);
        compare(x, xlim, y, ylim);
    }
}

static void put_line(char sign, const Line *l) {
    putchar(sign);
    fwrite(l->text, 1, (size_t)l->len, stdout);
    putchar('\n');
}

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "사용법: %s 옛파일 새파일\n", argv[0]);
        return 2;
    }
    load(argv[1], &oldf);
    load(argv[2], &newf);

    bucket = xmalloc(BUCKETS * sizeof *bucket);
    for (int i = 0; i < BUCKETS; i++) bucket[i] = -1;
    entry = xmalloc(((size_t)oldf.n + (size_t)newf.n) * sizeof *entry);
    for (int i = 0; i < oldf.n; i++) oldf.id[i] = intern(&oldf.line[i], 1);
    for (int j = 0; j < newf.n; j++) newf.id[j] = intern(&newf.line[j], 2);
    keep_shared(&oldf);
    keep_shared(&newf);
    free(bucket);
    free(entry);

    /* 대각선 번호는 -(새 줄 수) - 1부터 (옛 줄 수) + 1까지 쓴다 */
    size_t diagonals = (size_t)oldf.m + (size_t)newf.m + 3;
    int *fbuf = xmalloc(diagonals * sizeof *fbuf);
    int *bbuf = xmalloc(diagonals * sizeof *bbuf);
    fd = fbuf + newf.m + 1;
    bd = bbuf + newf.m + 1;
    compare(0, oldf.m, 0, newf.m);
    free(fbuf);
    free(bbuf);

    int i = 0, j = 0;
    while (i < oldf.n || j < newf.n) {
        if (i < oldf.n && oldf.mark[i]) {
            put_line('-', &oldf.line[i++]);
        } else if (j < newf.n && newf.mark[j]) {
            put_line('+', &newf.line[j++]);
        } else {
            put_line(' ', &oldf.line[i]);
            i++;
            j++;
        }
    }
    if (fflush(stdout) != 0 || ferror(stdout)) die("출력하지 못했습니다");
    return 0;
}
