/*
 * 문제 13: 배치를 문자열로 저장하고 해시 테이블(체이닝)에 넣는 방법의 메모리
 * 원고가 "이 방법으로는 1MB를 지키기 어렵다"고 한 것을 직접 재어 봅니다.
 * malloc으로 요청한 바이트를 모두 더합니다(대기열 제외, 해시 테이블만).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BUCKETS 262144

typedef struct Entry {
    char board[10];          /* "123456780" + 끝 문자 */
    unsigned char dist;
    struct Entry *next;
} Entry;

static Entry *table[BUCKETS];
static size_t bytes_requested = sizeof(table);

static unsigned int hash_string(const char *s)
{
    unsigned int h = 0;
    while (*s) h = h * 31 + (unsigned char)*s++;
    return h % BUCKETS;
}

static Entry *find(const char *s)
{
    for (Entry *e = table[hash_string(s)]; e; e = e->next)
        if (strcmp(e->board, s) == 0) return e;
    return NULL;
}

static void add(const char *s, int dist)
{
    Entry *e = malloc(sizeof(Entry));
    bytes_requested += sizeof(Entry);
    strcpy(e->board, s);
    e->dist = (unsigned char)dist;
    unsigned int h = hash_string(s);
    e->next = table[h];
    table[h] = e;
}

/* 대기열은 이 측정에서 빼므로 넉넉한 배열을 씁니다. */
static char queue[181440][10];

int main(void)
{
    int head = 0, tail = 0, count = 0, max_d = 0;
    add("123456780", 0);
    strcpy(queue[tail++], "123456780");
    count = 1;
    while (head < tail) {
        char cur[10];
        strcpy(cur, queue[head++]);
        int d = find(cur)->dist;
        int blank = (int)(strchr(cur, '0') - cur);
        int row = blank / 3, col = blank % 3;
        int dr[4] = { -1, 1, 0, 0 }, dc[4] = { 0, 0, -1, 1 };
        for (int k = 0; k < 4; k++) {
            int nr = row + dr[k], nc = col + dc[k];
            if (nr < 0 || nr > 2 || nc < 0 || nc > 2) continue;
            char nxt[10];
            strcpy(nxt, cur);
            nxt[blank] = nxt[nr * 3 + nc];
            nxt[nr * 3 + nc] = '0';
            if (find(nxt)) continue;
            add(nxt, d + 1);
            if (d + 1 > max_d) max_d = d + 1;
            strcpy(queue[tail++], nxt);
            count++;
        }
    }
    printf("도달한 배치 %d개, 가장 먼 거리 %d\n", count, max_d);
    printf("항목 하나 크기 %zu바이트, 해시 테이블 전체 %zu바이트(약 %.2fMB)\n",
           sizeof(Entry), bytes_requested, bytes_requested / 1048576.0);
    return 0;
}
