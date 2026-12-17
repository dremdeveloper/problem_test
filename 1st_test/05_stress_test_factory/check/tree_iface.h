/* 문제 05 확인 도구와 독자의 생성기가 함께 쓰는 약속입니다.
 * 독자는 TNode *random_tree(int n)를 만듭니다. 노드 n개짜리 이진 트리를 하나 만들어 돌려주며,
 * 노드는 malloc으로 만듭니다. 확인 도구는 모양만 보고, 다 쓴 트리는 free로 풉니다.
 * 노드에 키 같은 다른 값을 붙이고 싶다면 TNode를 구조체의 첫 멤버로 두면 됩니다
 * (solution/insert_tree_ref.c 참고). */
#ifndef TREE_IFACE_H
#define TREE_IFACE_H
typedef struct TNode {
    struct TNode *left, *right;
} TNode;

TNode *random_tree(int n);
#endif
