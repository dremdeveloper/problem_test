/*
 * 문제 10 확인 도구: 삽입 순서 파일을 07장 AVL 삽입 함수에 그대로 넣어 봅니다.
 *
 * 파일 형식: 정수 키를 삽입할 순서대로(빈칸이나 줄바꿈으로 구분)
 * 실행:     ./check10 파일            노드 20개, 높이 6인지 확인
 *           ./check10 파일 143 10     노드 수와 높이를 바꿔서 확인
 * 통과 조건: 서로 다른 키가 정확히 그 개수이고, 회전이 한 번도 일어나지 않으며,
 *           다 넣은 뒤 높이(노드 하나짜리 트리를 1로 셈)가 그 값입니다.
 */
#include "avl_book.h"

int main(int argc, char **argv)
{
    if (argc != 2 && argc != 4) { fprintf(stderr, "사용법: %s 파일 [노드수 높이]\n", argv[0]); return 2; }
    int want_n = argc == 4 ? atoi(argv[2]) : 20, want_h = argc == 4 ? atoi(argv[3]) : 6;
    FILE *f = fopen(argv[1], "r");
    if (!f) { perror(argv[1]); return 2; }
    Node *root = NULL;
    int key, n = 0, dup = 0, first_rot = 0, first_rot_key = 0;
    while (fscanf(f, "%d", &key) == 1) {
        n++;
        int before = rotCount;
        Node *p = root; int found = 0;
        while (p) { if (key == p->key) { found = 1; break; } p = key < p->key ? p->left : p->right; }
        if (found) dup++;
        root = insert(root, key);
        if (rotCount > before && !first_rot) { first_rot = n; first_rot_key = key; }
    }
    fclose(f);
    int height = root ? getHeight(root) + 1 : 0;
    printf("넣은 키 %d개(겹친 키 %d개), 회전 %d번, 다 넣은 뒤 높이 %d\n", n, dup, rotCount, height);
    if (first_rot) printf("첫 회전: %d번째 삽입(키 %d)\n", first_rot, first_rot_key);
    int pass = n == want_n && dup == 0 && rotCount == 0 && height == want_h;
    printf("기준: 서로 다른 키 %d개, 회전 0번, 높이 %d\n", want_n, want_h);
    printf("결과: %s\n", pass ? "통과" : "실패");
    return pass ? 0 : 1;
}
