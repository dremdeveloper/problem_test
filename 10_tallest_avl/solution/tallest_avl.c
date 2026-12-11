/*
 * 문제 10: 노드 수에 비해 가장 높은 AVL 트리 만들기
 *
 * 1) 높이 h인 AVL 트리의 최소 노드 수 m(h) = m(h-1) + m(h-2) + 1 을 구하고
 *    피보나치 수 F(h+2) - 1 과 비교합니다(노드 하나짜리 트리의 높이를 1로 봅니다).
 * 2) 최소 노드 AVL 트리 모양을 만들고, 중위 순서로 키 1, 2, 3, ...을 붙입니다.
 * 3) 그 키를 레벨 순서로 07장 insert( )에 넣으며 매번 회전 횟수와 높이를 출력합니다.
 * 4) 그럴듯하지만 틀린 순서(전위 순서, 오름차순)도 넣어 어디서 회전이 일어나는지 봅니다.
 */
#include "avl_book.h"

/* 모양만 담는 트리(키는 나중에 중위 순서로 붙임) */
typedef struct Shape {
    int key;
    struct Shape *left, *right;
} Shape;

/* 높이 h인 최소 노드 AVL 모양: 왼쪽은 높이 h-1, 오른쪽은 높이 h-2 */
static Shape *make_min_shape(int h)
{
    if (h <= 0) return NULL;
    Shape *s = malloc(sizeof(Shape));
    s->left = make_min_shape(h - 1);
    s->right = make_min_shape(h - 2);
    return s;
}

static int next_key;
static void assign_inorder(Shape *s)
{
    if (s == NULL) return;
    assign_inorder(s->left);
    s->key = ++next_key;
    assign_inorder(s->right);
}

static int count_nodes(Shape *s) { return s ? 1 + count_nodes(s->left) + count_nodes(s->right) : 0; }

/* 레벨 순서(위에서 아래로, 왼쪽에서 오른쪽으로) */
static int level_order(Shape *root, int out[])
{
    Shape *queue[1000];
    int head = 0, tail = 0, n = 0;
    queue[tail++] = root;
    while (head < tail) {
        Shape *s = queue[head++];
        out[n++] = s->key;
        if (s->left) queue[tail++] = s->left;
        if (s->right) queue[tail++] = s->right;
    }
    return n;
}

static int preorder(Shape *s, int out[], int n)
{
    if (s == NULL) return n;
    out[n++] = s->key;
    n = preorder(s->left, out, n);
    return preorder(s->right, out, n);
}

/* 순서대로 넣고 회전 횟수를 돌려줍니다. verbose면 삽입마다 출력합니다.
   첫 회전이 일어난 삽입 번호는 *first_rotation에 담습니다(없으면 0). */
static int insert_all(const int order[], int n, int verbose, int *final_height, int *first_rotation)
{
    Node *root = NULL;
    rotCount = 0;
    *first_rotation = 0;
    for (int i = 0; i < n; i++) {
        int before = rotCount;
        root = insert(root, order[i]);
        if (rotCount > before && *first_rotation == 0) *first_rotation = i + 1;
        if (verbose)
            printf("  %2d번째 삽입 %3d: 누적 회전 %d, getHeight %d (높이 %d)\n",
                   i + 1, order[i], rotCount, getHeight(root), getHeight(root) + 1);
    }
    *final_height = getHeight(root) + 1;   /* 07장 기준 값에 1을 더해 문제의 높이로 */
    return rotCount;
}

int main(void)
{
    int fib[20] = { 0, 1 };
    for (int i = 2; i < 20; i++) fib[i] = fib[i - 1] + fib[i - 2];

    printf("[1] 높이 h인 AVL 트리의 최소 노드 수\n");
    int m[12] = { 0, 1 };
    for (int h = 2; h <= 10; h++) m[h] = m[h - 1] + m[h - 2] + 1;
    for (int h = 1; h <= 10; h++)
        printf("  h=%2d: 최소 노드 %3d, F(h+2)-1 = %3d %s\n", h, m[h], fib[h + 2] - 1,
               m[h] == fib[h + 2] - 1 ? "일치" : "불일치");

    printf("\n[2] 높이 6, 노드 20개: 레벨 순서로 삽입\n");
    Shape *shape = make_min_shape(6);
    next_key = 0;
    assign_inorder(shape);
    int order[1000], n = level_order(shape, order);
    printf("  삽입 순서:");
    for (int i = 0; i < n; i++) printf(" %d", order[i]);
    printf("\n");
    int height, first;
    int rot = insert_all(order, n, 1, &height, &first);
    printf("  결과: 노드 %d개, 회전 %d번, 높이 %d\n", n, rot, height);

    printf("\n[3] h = 1 ~ 10 전부 레벨 순서로 확인\n");
    for (int h = 1; h <= 10; h++) {
        Shape *s = make_min_shape(h);
        next_key = 0;
        assign_inorder(s);
        int ord[1000], cnt = level_order(s, ord);
        int r = insert_all(ord, cnt, 0, &height, &first);
        printf("  h=%2d: 노드 %3d개, 회전 %d번, 만들어진 높이 %2d\n", h, count_nodes(s), r, height);
    }

    printf("\n[4] 그럴듯하지만 틀린 순서\n");
    int pre[1000], pn = preorder(shape, pre, 0);
    rot = insert_all(pre, pn, 0, &height, &first);
    printf("  전위 순서:");
    for (int i = 0; i < pn; i++) printf(" %d", pre[i]);
    printf("\n    회전 %d번, 첫 회전은 %d번째 삽입(%d)에서, 높이 %d\n", rot, first, pre[first - 1], height);
    int asc[20];
    for (int i = 0; i < 20; i++) asc[i] = i + 1;
    rot = insert_all(asc, 20, 0, &height, &first);
    printf("  오름차순 1~20: 회전 %d번, 첫 회전은 %d번째 삽입에서, 높이 %d\n", rot, first, height);
    return 0;
}
