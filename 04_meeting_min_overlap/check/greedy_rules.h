/*
 * 문제 04 공용 코드: 회의(반열린 구간 [시작, 끝))의 겹침 그래프와 두 가지 그리디 규칙
 *
 * 겹치는 수가 가장 적은 회의부터 고르는 기준은 두 가지로 읽을 수 있습니다.
 *  - 다시 세는 규칙: 회의 하나를 고르면 그 회의와 겹치는 회의를 지우고,
 *    남은 회의끼리 겹치는 수를 다시 센 다음 가장 적은 회의를 고릅니다.
 *  - 처음 한 번만 세는 규칙: 겹치는 수를 처음에 한 번 세어 그 순서대로 보면서,
 *    이미 고른 회의와 겹치지 않으면 고릅니다.
 * 동점일 때 어느 회의를 고르든 반례인지 보려면 모든 동점 처리 중 가장 좋은 결과를 구해
 * 그 값도 최적해보다 작은지 확인합니다.
 *
 * 회의 수는 최대 16개, 집합은 비트마스크로 다룹니다.
 */
#ifndef GREEDY_RULES_H
#define GREEDY_RULES_H

#define MAX_MEETINGS 16

typedef struct {
    int n;
    int start[MAX_MEETINGS], end[MAX_MEETINGS];
    int adj[MAX_MEETINGS];   /* adj[v]: v와 겹치는 회의들의 비트마스크 */
} Meetings;

/* 0이면 반열린 구간 [시작, 끝): 끝나는 시각에 다른 회의가 시작해도 겹치지 않습니다.
 * 1이면 닫힌 구간 [시작, 끝]: 끝나는 시각과 시작 시각이 같아도 겹친다고 봅니다(check04 --closed). */
static int g_closed = 0;

static int popcount(int x) { return __builtin_popcount(x); }

static void build_overlaps(Meetings* m) {
    for (int i = 0; i < m->n; i++) m->adj[i] = 0;
    for (int a = 0; a < m->n; a++) {
        for (int b = a + 1; b < m->n; b++) {
            int overlap = g_closed ? (m->start[a] <= m->end[b] && m->start[b] <= m->end[a])
                                   : (m->start[a] < m->end[b] && m->start[b] < m->end[a]);
            if (overlap) {
                m->adj[a] |= 1 << b;
                m->adj[b] |= 1 << a;
            }
        }
    }
}

/* 최적해: 끝나는 시각이 빠른 회의부터 고르는 15장의 그리디 */
static int optimal_count(const Meetings* m) {
    int order[MAX_MEETINGS];
    for (int i = 0; i < m->n; i++) order[i] = i;
    for (int i = 0; i < m->n; i++)
        for (int j = i + 1; j < m->n; j++)
            if (m->end[order[j]] < m->end[order[i]]) { int t = order[i]; order[i] = order[j]; order[j] = t; }
    int last_end = -1000000, count = 0;
    for (int k = 0; k < m->n; k++) {
        int v = order[k];
        if (g_closed ? m->start[v] > last_end : m->start[v] >= last_end) { count++; last_end = m->end[v]; }
    }
    return count;
}

/* 다시 세는 규칙: remaining 집합에서 동점 처리를 모두 시도해 가장 많이/적게 고르는 수 */
static int recount_rule(const Meetings* m, int remaining, int want_best) {
    if (!remaining) return 0;
    int min_deg = 1 << 20;
    for (int v = 0; v < m->n; v++)
        if ((remaining >> v) & 1) {
            int d = popcount(m->adj[v] & remaining);
            if (d < min_deg) min_deg = d;
        }
    int result = want_best ? -1 : 1 << 20;
    for (int v = 0; v < m->n; v++) {
        if (((remaining >> v) & 1) && popcount(m->adj[v] & remaining) == min_deg) {
            int r = 1 + recount_rule(m, remaining & ~(1 << v) & ~m->adj[v], want_best);
            if (want_best ? r > result : r < result) result = r;
        }
    }
    return result;
}

/* 처음 한 번만 세는 규칙: 겹치는 수가 같은 회의 묶음(group) 안에서는 순서가 자유이므로,
 * 묶음 안에서 아직 고를 수 있는 회의들의 '극대 독립 집합'(더 넣을 수 없게 고른 집합)을
 * 모두 시도하면 모든 동점 처리를 시도한 것과 같습니다. */
typedef struct {
    const Meetings* m;
    int group[MAX_MEETINGS + 1];
    int group_count;
    int best, worst;
} StaticSearch;

static void static_next_group(StaticSearch* s, int g, int chosen, int blocked);

static void static_pick_in_group(StaticSearch* s, int g, int available, int candidates, int picked,
                                 int chosen, int blocked) {
    if (!candidates) {
        /* picked가 available 안에서 극대인지 확인 */
        for (int v = 0; v < s->m->n; v++)
            if (((available >> v) & 1) && !((picked >> v) & 1) && !(s->m->adj[v] & picked)) return;
        int new_blocked = blocked | picked;
        for (int v = 0; v < s->m->n; v++) if ((picked >> v) & 1) new_blocked |= s->m->adj[v];
        static_next_group(s, g + 1, chosen + popcount(picked), new_blocked);
        return;
    }
    int v = __builtin_ctz(candidates);
    static_pick_in_group(s, g, available, candidates & ~(1 << v) & ~s->m->adj[v], picked | (1 << v), chosen, blocked);
    static_pick_in_group(s, g, available, candidates & ~(1 << v), picked, chosen, blocked);
}

static void static_next_group(StaticSearch* s, int g, int chosen, int blocked) {
    if (g == s->group_count) {
        if (chosen > s->best) s->best = chosen;
        if (chosen < s->worst) s->worst = chosen;
        return;
    }
    int available = s->group[g] & ~blocked;
    static_pick_in_group(s, g, available, available, 0, chosen, blocked);
}

static void static_rule(const Meetings* m, int* best, int* worst) {
    StaticSearch s;
    s.m = m;
    s.group_count = 0;
    for (int d = 0; d <= m->n; d++) {
        int mask = 0;
        for (int v = 0; v < m->n; v++) if (popcount(m->adj[v]) == d) mask |= 1 << v;
        if (mask) s.group[s.group_count++] = mask;
    }
    s.best = -1;
    s.worst = 1 << 20;
    static_next_group(&s, 0, 0, 0);
    *best = s.best;
    *worst = s.worst;
}

#endif
