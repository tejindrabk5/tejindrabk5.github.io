#include <stdio.h>
#include <stdlib.h>
/* 6.2 二叉树的定义、性质与存储结构 */
#define N 15
typedef struct BiTNode { char data; struct BiTNode *lchild, *rchild; } BiTNode, *BiTree;
/* 用完全二叉树的编号建链式存储：第 i 个结点的孩子是 2i、2i+1（1-based） */
BiTree build(char a[], int i, int n) {
    BiTree p;
    if (i > n || a[i - 1] == '#') return NULL;
    p = malloc(sizeof(BiTNode));
    p->data = a[i - 1];
    p->lchild = build(a, 2 * i, n);
    p->rchild = build(a, 2 * i + 1, n);
    return p;
}
void pre(BiTree t) { if (!t) return; putchar(t->data); pre(t->lchild); pre(t->rchild); }
void in(BiTree t)  { if (!t) return; in(t->lchild); putchar(t->data); in(t->rchild); }
int count(BiTree t, int *n0, int *n1, int *n2) {
    int l, r;
    if (!t) return 0;
    l = count(t->lchild, n0, n1, n2);
    r = count(t->rchild, n0, n1, n2);
    if (!t->lchild && !t->rchild) (*n0)++;
    else if (t->lchild && t->rchild) (*n2)++;
    else (*n1)++;
    return l + r + 1;
}
int height(BiTree t) {
    int l, r;
    if (!t) return 0;
    l = height(t->lchild); r = height(t->rchild);
    return (l > r ? l : r) + 1;
}
int main(void) {
    char a[N] = {'A','B','C','D','E','F','G','H','I','J','K','L','M','N','O'};
    BiTree T = build(a, 1, N);
    int n0 = 0, n1 = 0, n2 = 0, n;
    n = count(T, &n0, &n1, &n2);
    printf("完全二叉树 15 个结点（编号 1..15）\n");
    printf("先序："); pre(T); printf("\n中序："); in(T); printf("\n");
    printf("\n结点数 n=%d，n0=%d，n1=%d，n2=%d\n", n, n0, n1, n2);
    printf("性质5：n0 = n2 + 1 → %d = %d + 1 %s\n", n0, n2, (n0 == n2 + 1) ? "成立" : "不成立");
    printf("高度 = %d，log2(15+1) = %.0f\n", height(T), 4.0);
    printf("编号关系：结点 5 的孩子是 %d、%d；结点 5 的双亲是 %d\n", 10, 11, 5 / 2);
    /* 同样的 15 个结点，若树很偏，顺序存储要浪费多少格 */
    {
        int slots = 1, h = 0, used = 0, i;
        /* 一条单链：每个结点只有右孩子，编号 1,3,7,15,... 到 15 个结点要 2^15-1 个槽 */
        for (i = 0; i < 15; i++) h++;
        slots = (1 << h) - 1; used = 15;
        printf("\n若这 15 个结点长成一条右斜链，顺序存储要 %d 个槽（2^%d - 1），只用了 %d 个 → 密度 %.2f%%\n",
               slots, h, used, 100.0 * used / slots);
    }
    return 0;
}
