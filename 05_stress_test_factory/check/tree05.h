/* 문제 05 확인 도구와 독자의 코드가 함께 쓰는 약속입니다.
 * 독자는 TreeNode* random_tree(int n)를 만듭니다. 노드 n개짜리 이진 트리를 하나 만들어 돌려주며,
 * 노드는 malloc으로 만들고 키 값은 아무것이나 넣어도 됩니다(확인 도구는 모양만 봅니다).
 * 확인 도구가 다 쓴 트리는 free로 풉니다. */
#ifndef TREE05_H
#define TREE05_H
typedef struct TreeNode {
    int key;
    struct TreeNode *left, *right;
} TreeNode;

TreeNode *random_tree(int n);
#endif
