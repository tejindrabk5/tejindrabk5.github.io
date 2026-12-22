#include <stdio.h>
#include <stdlib.h>
/* 2.3.2 循环链表 + 2.3.3 双向链表：插入、删除、正反遍历、约瑟夫环 */
typedef struct DNode { int data; struct DNode *prior, *next; } DNode;
static DNode *head;
static DNode *build(int a[], int n) {           /* 带头结点的双向循环链表 */
    DNode *h = malloc(sizeof(DNode)), *p = h, *q; int i;
    h->data = 0; h->prior = h; h->next = h;
    for (i = 0; i < n; i++) {
        q = malloc(sizeof(DNode)); q->data = a[i];
        q->prior = p; q->next = h;
        p->next = q; h->prior = q; p = q;
    }
    return h;
}
static void forward(DNode *h) {
    DNode *p = h->next;
    printf("  正向：");
    while (p != h) { printf(" %d", p->data); p = p->next; }
    printf("\n");
}
static void backward(DNode *h) {
    DNode *p = h->prior;
    printf("  反向：");
    while (p != h) { printf(" %d", p->data); p = p->prior; }
    printf("\n");
}
static int insert(DNode *h, int pos, int v) {    /* 在第 pos 个位置前插 */
    DNode *p = h->next, *q; int i;
    for (i = 1; i < pos && p != h; i++) p = p->next;
    q = malloc(sizeof(DNode)); q->data = v;
    q->prior = p->prior; q->next = p;
    p->prior->next = q; p->prior = q;             /* 四步，顺序不能乱 */
    return 1;
}
static int del(DNode *h, int v) {                 /* 按值删第一个 */
    DNode *p = h->next;
    while (p != h && p->data != v) p = p->next;
    if (p == h) return 0;
    p->prior->next = p->next;
    p->next->prior = p->prior;                    /* 双向链表删除只要两行 */
    free(p);
    return 1;
}
int main(void) {
    int a[] = {1, 2, 3, 4, 5}, n = 5;
    head = build(a, n);
    printf("建表 1..5（带头结点的双向循环链表）：\n"); forward(head); backward(head);
    printf("\n在第 3 个位置前插 99：\n"); insert(head, 3, 99); forward(head); backward(head);
    printf("\n删掉值 2：\n"); del(head, 2); forward(head); backward(head);
    printf("\n约瑟夫环（n=5，报数到 3 出列，循环链表的经典用法）：\n");
    {
        DNode *h = build(a, 5), *p = h->next, *q;
        int cnt = 0;
        printf("  出列顺序：");
        while (h->next != h) {
            cnt++;
            if (cnt == 3) {                        /* 走到第 3 个就摘掉 */
                printf(" %d", p->data);
                q = p->next;
                p->prior->next = p->next;
                p->next->prior = p->prior;
                free(p); p = q; cnt = 0;
            } else p = p->next;
            if (p == h) p = p->next;
        }
        printf("（最后剩 %d）\n", h->next->data);
    }
    printf("\n双向链表的价值：删除一个结点要改两条链，但有 prior 就能 O(1) 删掉\n");
    printf("手里握着的任意结点；单向链表得先找到前驱，O(n)。\n");
    return 0;
}
