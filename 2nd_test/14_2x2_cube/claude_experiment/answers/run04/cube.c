/* 프로젝트 14 2x2 큐브의 최장 거리
 *   ./cube htm    180도도 한 번으로 셀 때
 *   ./cube qtm    90도만 한 번으로 셀 때
 *   ./cube check  회전표를 스티커 24개짜리 모델과 대조
 *
 * 왼쪽 아래 뒤(DBL) 조각을 고정하고 윗면(U), 오른쪽 면(R), 앞면(F)만 돌린다.
 * 자리 번호: 0 URF, 1 UFL, 2 ULB, 3 UBR, 4 DFR, 5 DLF, 6 DRB
 * 상태 번호 = 순열 번호(0..5039) * 729 + 방향 번호(0..728) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PIECES 7
#define NPERM 5040
#define NORI 729
#define NSTATE (NPERM * NORI)   /* 3,674,160 */
#define UNSEEN 0xFF

/* 시계 방향 90도: 회전 뒤 자리 i에는 자리 CP[m][i]에 있던 조각이 오고,
 * 방향은 CO[m][i]만큼 더해진다 */
static const int CP[3][PIECES] = {
    {3, 0, 1, 2, 4, 5, 6},      /* U */
    {4, 1, 2, 0, 6, 5, 3},      /* R */
    {1, 5, 2, 3, 0, 4, 6}       /* F */
};
static const int CO[3][PIECES] = {
    {0, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 1, 1, 0, 2},
    {1, 2, 0, 0, 2, 1, 0}
};

static unsigned short permMove[3][NPERM], oriMove[3][NORI];

/* 방문 기록과 거리를 겸하는 유일한 배열: 3,674,160바이트 */
static unsigned char dist[NSTATE];

/* ---------- 번호 매기기 ---------- */
static int rankPerm(const int p[]) {
    int r = 0;
    for (int i = 0; i < PIECES; i++) {
        int smaller = 0;
        for (int j = i + 1; j < PIECES; j++)
            if (p[j] < p[i]) smaller++;
        r = r * (PIECES - i) + smaller;
    }
    return r;
}

static void unrankPerm(int r, int p[]) {
    int digit[PIECES], used[PIECES] = {0};
    for (int i = PIECES - 1; i >= 0; i--) {
        digit[i] = r % (PIECES - i);
        r /= PIECES - i;
    }
    for (int i = 0; i < PIECES; i++) {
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

static int rankOri(const int o[]) {
    int r = 0;
    for (int i = 0; i < PIECES - 1; i++) r = r * 3 + o[i];
    return r;
}

static void unrankOri(int r, int o[]) {
    int sum = 0;
    for (int i = PIECES - 2; i >= 0; i--) {
        o[i] = r % 3;
        r /= 3;
        sum += o[i];
    }
    o[PIECES - 1] = (3 - sum % 3) % 3;  /* 방향의 합은 늘 3의 배수 */
}

static void buildTables(void) {
    int a[PIECES], b[PIECES];
    for (int m = 0; m < 3; m++) {
        for (int r = 0; r < NPERM; r++) {
            unrankPerm(r, a);
            for (int i = 0; i < PIECES; i++) b[i] = a[CP[m][i]];
            permMove[m][r] = (unsigned short)rankPerm(b);
        }
        for (int r = 0; r < NORI; r++) {
            unrankOri(r, a);
            for (int i = 0; i < PIECES; i++) b[i] = (a[CP[m][i]] + CO[m][i]) % 3;
            oriMove[m][r] = (unsigned short)rankOri(b);
        }
    }
}

static int applyMove(int state, int m) {
    return permMove[m][state / NORI] * NORI + oriMove[m][state % NORI];
}

/* ---------- 너비 우선 탐색 ---------- */
static int bfs(int halfTurn) {
    long long count[UNSEEN] = {0};
    int *queue = malloc(sizeof(int) * NSTATE);  /* 대기열: 14,696,640바이트 */
    if (queue == NULL) {
        fprintf(stderr, "메모리 부족\n");
        return EXIT_FAILURE;
    }
    memset(dist, UNSEEN, sizeof(dist));

    int head = 0, tail = 0;
    dist[0] = 0;                /* 완성 상태의 번호는 0 */
    queue[tail++] = 0;
    while (head < tail) {
        int s = queue[head++];
        count[dist[s]]++;
        for (int m = 0; m < 3; m++) {
            int t = s;
            for (int k = 1; k <= 3; k++) {      /* 90도, 180도, 270도 */
                t = applyMove(t, m);
                if (k == 2 && !halfTurn) continue;
                if (dist[t] == UNSEEN) {
                    dist[t] = (unsigned char)(dist[s] + 1);
                    queue[tail++] = t;
                }
            }
        }
    }
    free(queue);

    for (int d = 0; d < UNSEEN && count[d] > 0; d++)
        printf("%d %lld\n", d, count[d]);
    if (tail != NSTATE) {
        fprintf(stderr, "상태 수가 다릅니다: %d\n", tail);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

/* ---------- 스티커 모델: CP, CO를 쓰지 않고 좌표 회전만으로 만든다 ---------- */
/* x는 오른쪽, y는 위, z는 앞 */
static const char FACES[] = "URFDLB";
static const int NORMAL[6][3] = {
    {0, 1, 0}, {1, 0, 0}, {0, 0, 1}, {0, -1, 0}, {-1, 0, 0}, {0, 0, -1}
};
/* 자리마다 스티커 세 개를 밖에서 볼 때 시계 방향으로 적는다. 마지막은 고정 조각 */
static const char *CORNER[8] = {
    "URF", "UFL", "ULB", "UBR", "DFR", "DLF", "DRB", "DBL"
};
static int stickerTo[3][24];    /* 회전 m에서 스티커 s가 옮겨 가는 곳 */

static int faceIndex(char c) {
    return (int)(strchr(FACES, c) - FACES);
}

/* 조각의 위치 pos, 바라보는 방향 nrm인 스티커의 번호 */
static int findSticker(const int pos[3], const int nrm[3]) {
    for (int s = 0; s < 24; s++) {
        int q[3] = {0, 0, 0}, same = 1;
        for (int k = 0; k < 3; k++)
            for (int x = 0; x < 3; x++) q[x] += NORMAL[faceIndex(CORNER[s / 3][k])][x];
        const int *f = NORMAL[faceIndex(CORNER[s / 3][s % 3])];
        for (int x = 0; x < 3; x++)
            if (q[x] != pos[x] || f[x] != nrm[x]) same = 0;
        if (same) return s;
    }
    return -1;
}

/* 면 m(U, R, F)을 밖에서 볼 때 시계 방향으로 90도 */
static void rotateVec(int m, const int v[3], int w[3]) {
    if (m == 0) { w[0] = -v[2]; w[1] = v[1]; w[2] = v[0]; }
    else if (m == 1) { w[0] = v[0]; w[1] = v[2]; w[2] = -v[1]; }
    else { w[0] = v[1]; w[1] = -v[0]; w[2] = v[2]; }
}

static void buildStickers(void) {
    static const int axis[3] = {1, 0, 2};
    for (int m = 0; m < 3; m++) {
        for (int s = 0; s < 24; s++) {
            int pos[3] = {0, 0, 0}, pos2[3], nrm2[3];
            for (int k = 0; k < 3; k++)
                for (int x = 0; x < 3; x++) pos[x] += NORMAL[faceIndex(CORNER[s / 3][k])][x];
            if (pos[axis[m]] != 1) {
                stickerTo[m][s] = s;
                continue;
            }
            rotateVec(m, pos, pos2);
            rotateVec(m, NORMAL[faceIndex(CORNER[s / 3][s % 3])], nrm2);
            stickerTo[m][s] = findSticker(pos2, nrm2);
        }
    }
}

/* 상태 번호를 스티커 24개의 색으로 바꾼다 */
static void paint(int state, char color[24]) {
    int p[PIECES], o[PIECES];
    unrankPerm(state / NORI, p);
    unrankOri(state % NORI, o);
    for (int i = 0; i < PIECES; i++)
        for (int k = 0; k < 3; k++)
            color[i * 3 + (k + o[i]) % 3] = CORNER[p[i]][k];
    for (int k = 0; k < 3; k++) color[21 + k] = CORNER[7][k];
}

static int check(void) {
    buildStickers();
    for (int m = 0; m < 3; m++)
        for (int s = 0; s < 24; s++)
            if (stickerTo[m][s] < 0) {
                printf("스티커 회전 오류\n");
                return EXIT_FAILURE;
            }
    for (int s = 0; s < NSTATE; s++) {
        int p[PIECES], o[PIECES];
        char before[24], moved[24], expect[24];
        unrankPerm(s / NORI, p);
        unrankOri(s % NORI, o);
        if (rankPerm(p) * NORI + rankOri(o) != s) {
            printf("번호 왕복 오류: %d\n", s);
            return EXIT_FAILURE;
        }
        paint(s, before);
        for (int m = 0; m < 3; m++) {
            int t = applyMove(s, m);
            for (int k = 0; k < 24; k++) moved[stickerTo[m][k]] = before[k];
            paint(t, expect);
            if (memcmp(moved, expect, 24) != 0) {
                printf("스티커 모델과 다름: 상태 %d, 회전 %c\n", s, FACES[m]);
                return EXIT_FAILURE;
            }
            /* 90도 뒤에 역회전(270도)을 하면 제자리 */
            for (int k = 0; k < 3; k++) t = applyMove(t, m);
            if (t != s) {
                printf("역회전 오류: 상태 %d, 회전 %c\n", s, FACES[m]);
                return EXIT_FAILURE;
            }
        }
    }
    printf("모든 상태에서 일치\n");
    return EXIT_SUCCESS;
}

int main(int argc, char *argv[]) {
    if (argc == 2) {
        buildTables();
        if (strcmp(argv[1], "htm") == 0) return bfs(1);
        if (strcmp(argv[1], "qtm") == 0) return bfs(0);
        if (strcmp(argv[1], "check") == 0) return check();
    }
    fprintf(stderr, "사용법: %s htm|qtm|check\n", argv[0]);
    return EXIT_FAILURE;
}
