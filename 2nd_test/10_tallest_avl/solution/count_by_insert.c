/* count_orders.c의 독립 대조: 07장 삽입 함수에 모든 순서를 넣되 회전이 생기면 그 가지를 버립니다.
 * 최소 노드 트리 모양이 여러 가지(높이 4는 16가지, 높이 5는 128가지)라 모양당 개수로 나눠 비교합니다. */
#include "../check/avl_book.h"
static int n, h, a[20], us[20];
static long long c;

static void fr(Node *t) {
    if (t) {
        fr(t->left);
        fr(t->right);
        free(t);
    }
}

static void go(int k) {
    Node *r = 0;
    rotCount = 0;
    for (int i = 0; i < k; i++)
        r = insert(r, a[i]);
    int g = r ? getHeight(r) + 1 : 0;
    fr(r);
    if (rotCount)
        return;
    if (k == n) {
        c += g == h;
        return;
    }
    for (int i = 0; i < n; i++)
        if (!us[i]) {
            us[i] = 1;
            a[k] = i;
            go(k + 1);
            us[i] = 0;
        }
}

int main(void) {
    int N[4] = {2, 4, 7, 12}, T[4] = {2, 4, 16, 128};
    for (int i = 0; i < 4; i++) {
        n = N[i];
        h = i + 2;
        c = 0;
        go(0);
        printf("높이 %d, 노드 %d개: 회전 없이 높이 %d가 되는 순서 %lld, 모양 %d가지로 나누면 %lld\n", h, n, h,
               c, T[i], c / T[i]);
    }
}
