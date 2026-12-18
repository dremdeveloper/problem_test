/* 프로젝트 14: 2 x 2 큐브의 모든 상태를 너비 우선 탐색한다.
 *   ./cube htm    180도도 한 번으로 센다
 *   ./cube qtm    90도만 한 번으로 센다
 *   ./cube check  회전 정의와 번호 매기기를 검증한다
 *
 * 왼쪽 아래 뒤(DBL) 조각을 고정하고 U, R, F 면만 돌린다. 나머지 조각의 자리 번호:
 *   0 URF  1 UFL  2 ULB  3 UBR  4 DFR  5 DLF  6 DRB */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define NP 5040            /* 7! */
#define NO 729             /* 3^6, 일곱째 방향은 합이 3의 배수라는 조건으로 정해진다 */
#define NS (NP * NO)       /* 3,674,160 */
#define UNSEEN 255

/* 시계 방향 90도: 새 i번 자리에는 옛 from[i]번 자리의 조각이 twist[i]만큼 돌아서 온다 */
static const int from[3][7] = {
    {3, 0, 1, 2, 4, 5, 6}, /* U */
    {4, 1, 2, 0, 6, 5, 3}, /* R */
    {1, 5, 2, 3, 0, 4, 6}, /* F */
};
static const int twist[3][7] = {
    {0, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 1, 1, 0, 2},
    {1, 2, 0, 0, 2, 1, 0},
};

static uint8_t dist[NS];    /* 방문 기록 겸 거리: 3,674,160바이트 */
static uint32_t queue[NS];  /* 대기열: 14,696,640바이트 (제한에서 제외) */
static uint16_t permMove[NP][3];
static uint16_t oriMove[NO][3];

static int permToNum(const int p[7]) {
    int num = 0;
    for (int i = 0; i < 7; i++) {
        int smaller = 0;
        for (int j = i + 1; j < 7; j++)
            if (p[j] < p[i]) smaller++;
        num = num * (7 - i) + smaller;
    }
    return num;
}

static void numToPerm(int num, int p[7]) {
    int digit[7], used[7] = {0};
    for (int i = 6; i >= 0; i--) {
        digit[i] = num % (7 - i);
        num /= 7 - i;
    }
    for (int i = 0; i < 7; i++) {
        int k = digit[i], v = 0;
        for (;; v++) {
            if (used[v]) continue;
            if (k == 0) break;
            k--;
        }
        used[v] = 1;
        p[i] = v;
    }
}

static int oriToNum(const int o[7]) {
    int num = 0;
    for (int i = 0; i < 6; i++) num = num * 3 + o[i];
    return num;
}

static void numToOri(int num, int o[7]) {
    int sum = 0;
    for (int i = 5; i >= 0; i--) {
        o[i] = num % 3;
        num /= 3;
        sum += o[i];
    }
    o[6] = (3 - sum % 3) % 3;
}

static void buildTables(void) {
    int old[7], now[7];
    for (int n = 0; n < NP; n++) {
        numToPerm(n, old);
        for (int f = 0; f < 3; f++) {
            for (int i = 0; i < 7; i++) now[i] = old[from[f][i]];
            permMove[n][f] = (uint16_t)permToNum(now);
        }
    }
    for (int n = 0; n < NO; n++) {
        numToOri(n, old);
        for (int f = 0; f < 3; f++) {
            for (int i = 0; i < 7; i++) now[i] = (old[from[f][i]] + twist[f][i]) % 3;
            oriMove[n][f] = (uint16_t)oriToNum(now);
        }
    }
}

static void bfs(int halfTurnIsOne) {
    long long count[UNSEEN] = {0};
    int head = 0, tail = 0, last = 0;
    memset(dist, UNSEEN, sizeof dist);
    dist[0] = 0; /* 완성 상태의 번호는 0 */
    queue[tail++] = 0;
    while (head < tail) {
        int s = (int)queue[head++];
        int d = dist[s];
        count[d]++;
        last = d;
        for (int f = 0; f < 3; f++) {
            int p = s / NO, o = s % NO;
            for (int turn = 1; turn <= 3; turn++) {
                p = permMove[p][f];
                o = oriMove[o][f];
                if (turn == 2 && !halfTurnIsOne) continue;
                int t = p * NO + o;
                if (dist[t] == UNSEEN) {
                    dist[t] = (uint8_t)(d + 1);
                    queue[tail++] = (uint32_t)t;
                }
            }
        }
    }
    for (int d = 0; d <= last; d++) printf("%d %lld\n", d, count[d]);
}

/* ---- 검증: 좌표로 스티커를 직접 돌리는 별도의 모형 ----
 * x는 오른쪽, y는 위, z는 앞. 고정 조각을 뺀 스티커 21개만 본다.
 * 스티커 3i + n은 i번 자리의 n번째 면(위나 아래 면부터 시계 방향)이다. */
static const int corner[7][3] = {
    {1, 1, 1}, {-1, 1, 1}, {-1, 1, -1}, {1, 1, -1}, {1, -1, 1}, {-1, -1, 1}, {1, -1, -1}};
static const char *const faces[7] = {"URF", "UFL", "ULB", "UBR", "DFR", "DLF", "DRB"};

static void normalOf(char face, int v[3]) {
    v[0] = (face == 'R') - (face == 'L');
    v[1] = (face == 'U') - (face == 'D');
    v[2] = (face == 'F') - (face == 'B');
}

static void rotate(int f, const int v[3], int w[3]) {
    int x = v[0], y = v[1], z = v[2];
    if (f == 0) { w[0] = -z; w[1] = y; w[2] = x; }       /* U: 앞 -> 왼쪽 */
    else if (f == 1) { w[0] = x; w[1] = z; w[2] = -y; }  /* R: 앞 -> 위 */
    else { w[0] = y; w[1] = -x; w[2] = z; }              /* F: 위 -> 오른쪽 */
}

static int findSticker(const int pos[3], const int normal[3]) {
    for (int i = 0; i < 7; i++) {
        if (memcmp(corner[i], pos, sizeof corner[i]) != 0) continue;
        for (int n = 0; n < 3; n++) {
            int v[3];
            normalOf(faces[i][n], v);
            if (memcmp(v, normal, sizeof v) == 0) return 3 * i + n;
        }
    }
    return -1;
}

static void toStickers(int s, int st[21]) {
    int p[7], o[7];
    numToPerm(s / NO, p);
    numToOri(s % NO, o);
    for (int i = 0; i < 7; i++)
        for (int n = 0; n < 3; n++) st[3 * i + (n + o[i]) % 3] = 3 * p[i] + n;
}

static int check(void) {
    int dest[3][21];
    long long bad = 0;
    for (int f = 0; f < 3; f++) {
        int axis = f == 0 ? 1 : f == 1 ? 0 : 2; /* U는 y, R은 x, F는 z */
        for (int k = 0; k < 21; k++) {
            int v[3], pos[3], normal[3];
            dest[f][k] = k;
            if (corner[k / 3][axis] != 1) continue;
            normalOf(faces[k / 3][k % 3], v);
            rotate(f, corner[k / 3], pos);
            rotate(f, v, normal);
            dest[f][k] = findSticker(pos, normal);
            if (dest[f][k] < 0) {
                printf("스티커 모형 오류\n");
                return 1;
            }
        }
    }
    for (int s = 0; s < NS; s++) {
        int p[7], o[7], st[21], moved[21], expect[21];
        numToPerm(s / NO, p);
        numToOri(s % NO, o);
        if (permToNum(p) * NO + oriToNum(o) != s) bad++; /* 번호 왕복 */
        toStickers(s, st);
        for (int f = 0; f < 3; f++) {
            int a = permMove[s / NO][f], b = oriMove[s % NO][f];
            toStickers(a * NO + b, expect);
            for (int k = 0; k < 21; k++) moved[dest[f][k]] = st[k];
            if (memcmp(moved, expect, sizeof moved) != 0) bad++; /* 두 모형 대조 */
            for (int r = 0; r < 3; r++) { /* 역회전(세 번 더 돌리기) 뒤 제자리 */
                a = permMove[a][f];
                b = oriMove[b][f];
            }
            if (a * NO + b != s) bad++;
        }
    }
    printf("검증 %s (어긋난 횟수 %lld)\n", bad == 0 ? "통과" : "실패", bad);
    return bad != 0;
}

int main(int argc, char **argv) {
    if (argc == 2) {
        buildTables();
        if (strcmp(argv[1], "htm") == 0) { bfs(1); return 0; }
        if (strcmp(argv[1], "qtm") == 0) { bfs(0); return 0; }
        if (strcmp(argv[1], "check") == 0) return check();
    }
    fprintf(stderr, "사용법: %s htm|qtm|check\n", argv[0]);
    return 1;
}
