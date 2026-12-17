/*
 * 문제 10 확인 도구: 삽입 순서 파일을 07장 AVL 삽입 함수에 그대로 넣어 봅니다.
 *
 * 파일 형식: 정수 키를 삽입할 순서대로(빈칸이나 줄바꿈으로 구분)
 * 실행:     ./check10 파일            노드 20개, 높이 6인지 확인
 *           ./check10 파일 143 10     노드 수와 높이를 바꿔서 확인
 * 통과 조건: 1부터 노드 수까지의 키가 정확히 한 번씩 나오고, 회전이 한 번도 일어나지 않으며,
 *           다 넣은 뒤 높이(노드 하나짜리 트리를 1로 셈)가 그 값입니다.
 * 삽입할 때마다 중위 순회 순서, 저장된 높이, 두 자식의 높이 차도 아래에서부터 다시 계산해 봅니다.
 */
#include "avl_book.h"

/* 아래에서부터 높이를 다시 계산합니다(빈 트리 0). 저장값과 다르거나 높이 차가 1을 넘으면 *bad를 1로 만듭니다. */
static int recount(Node *t, int *bad)
{
    if (!t) return 0;
    int a = recount(t->left, bad), b = recount(t->right, bad), h = 1 + (a > b ? a : b);
    if (a - b > 1 || b - a > 1 || h != t->height + 1) *bad = 1;
    return h;
}
static void inorder(Node *t, int *prev, int *count, int *bad)
{
    if (!t) return;
    inorder(t->left, prev, count, bad);
    if (*count > 0 && t->key <= *prev) *bad = 1;
    *prev = t->key; (*count)++;
    inorder(t->right, prev, count, bad);
}

int main(int argc, char **argv)
{
    if (argc != 2 && argc != 4) { fprintf(stderr, "사용법: %s 파일 [노드수 높이]\n", argv[0]); return 2; }
    int want_n = argc == 4 ? atoi(argv[2]) : 20, want_h = argc == 4 ? atoi(argv[3]) : 6;
    FILE *f = fopen(argv[1], "r");
    if (!f) { perror(argv[1]); return 2; }
    Node *root = NULL;
    int key, n = 0, dup = 0, first_rot = 0, first_rot_key = 0, out_of_range = 0, bad_step = 0;
    while (fscanf(f, "%d", &key) == 1) {
        n++;
        int before = rotCount;
        Node *p = root; int found = 0;
        while (p) { if (key == p->key) { found = 1; break; } p = key < p->key ? p->left : p->right; }
        if (found) dup++;
        if (key < 1 || key > want_n) out_of_range++;
        root = insert(root, key);
        int bad = 0, prev = 0, count = 0;
        recount(root, &bad); inorder(root, &prev, &count, &bad);
        if (count != n - dup) bad = 1;
        if (bad && !bad_step) bad_step = n;
        printf("%d번째 삽입: 키 %d, 회전 %d번, 높이 %d\n", n, key, rotCount - before, getHeight(root) + 1);
        if (rotCount > before && !first_rot) { first_rot = n; first_rot_key = key; }
    }
    fclose(f);
    int height = root ? getHeight(root) + 1 : 0;
    printf("넣은 키 %d개(겹친 키 %d개), 회전 %d번, 다 넣은 뒤 높이 %d\n", n, dup, rotCount, height);
    if (first_rot) printf("첫 회전: %d번째 삽입(키 %d)\n", first_rot, first_rot_key);
    if (out_of_range) printf("1~%d를 벗어난 키 %d개\n", want_n, out_of_range);
    printf("삽입마다 순서, 높이, 균형 검사: %s\n", bad_step ? "어긋남" : "모두 정상");
    int pass = n == want_n && dup == 0 && out_of_range == 0 && !bad_step && rotCount == 0 && height == want_h;
    printf("기준: 키 1~%d를 한 번씩, 회전 0번, 높이 %d\n", want_n, want_h);
    printf("결과: %s\n", pass ? "통과" : "실패");
    return pass ? 0 : 1;
}
