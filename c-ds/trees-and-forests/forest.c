#include <stdio.h>
#include <stdlib.h>
/* 6.4 树和森林：孩子兄弟表示法，以及“树的后根 = 二叉树的中序”这条对应关系 */
#define N 10
typedef struct CSNode { char data; struct CSNode *firstchild, *nextsibling; } CSNode, *CSTree;
static CSTree node[N];
/* 先根遍历（树自己的遍历） */
void pre_root(CSTree t) {
    CSTree c;
    if (!t) return;
    putchar(t->data);
    for (c = t->firstchild; c; c = c->nextsibling) pre_root(c);
}
/* 后根遍历 */
void post_root(CSTree t) {
    CSTree c;
    if (!t) return;
    for (c = t->firstchild; c; c = c->nextsibling) post_root(c);
    putchar(t->data);
}
/* 同一棵结构，按二叉树来遍历：左孩子 = firstchild，右孩子 = nextsibling */
void pre_bin(CSTree t) { if (!t) return; putchar(t->data); pre_bin(t->firstchild); pre_bin(t->nextsibling); }
void in_bin(CSTree t)  { if (!t) return; in_bin(t->firstchild); putchar(t->data); in_bin(t->nextsibling); }
int main(void) {
    /* 0 是根 A，孩子 B C D；B 的孩子 E F；C 的孩子 G；E 的孩子 H I J */
    int par[N] = {-1, 0, 0, 0, 1, 1, 2, 4, 4, 4};
    char name[N] = {'A','B','C','D','E','F','G','H','I','J'};
    int i;
    for (i = 0; i < N; i++) {
        node[i] = calloc(1, sizeof(CSNode));
        node[i]->data = name[i];
    }
    /* 从后往前挂：先挂的孩子最后指向 NULL，正好保持输入顺序 */
    for (i = N - 1; i >= 0; i--) {
        if (par[i] < 0) continue;
        node[i]->nextsibling = node[par[i]]->firstchild;
        node[par[i]]->firstchild = node[i];
    }
    printf("树（0=A 为根）：父数组 ");
    for (i = 0; i < N; i++) printf("%d ", par[i]);
    printf("\n\n孩子兄弟表示后：\n");
    for (i = 0; i < N; i++)
        printf("  %c  firstchild=%c  nextsibling=%c\n", node[i]->data,
               node[i]->firstchild ? node[i]->firstchild->data : '-',
               node[i]->nextsibling ? node[i]->nextsibling->data : '-');
    printf("\n树的先根："); pre_root(node[0]);
    printf("\n树的后根："); post_root(node[0]);
    printf("\n\n当二叉树看，先序："); pre_bin(node[0]);
    printf("\n当二叉树看，中序："); in_bin(node[0]);
    printf("\n\n先根 vs 二叉树先序：%s\n", "上面两行应当逐字相同");
    printf("后根 vs 二叉树中序：%s\n", "同上");
    return 0;
}
