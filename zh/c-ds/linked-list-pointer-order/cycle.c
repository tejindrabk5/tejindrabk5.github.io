/* 把 ListInsert 里那两行换个顺序，链表会自己咬住自己 */
#include <stdio.h>
#include <stdlib.h>

typedef struct LNode {
    int           data;
    struct LNode *next;
} LNode, *LinkList;

int main(void) {
    LinkList L = (LinkList)malloc(sizeof(LNode));
    L->next = NULL;
    LNode *r = L;
    for (int k = 1; k <= 5; ++k) {              /* 先尾插 1..5 */
        LNode *s = (LNode *)malloc(sizeof(LNode));
        s->data = k; s->next = NULL;
        r->next = s; r = s;
    }

    /* 在第 1 个位置插 99，但两行顺序反了 */
    LNode *p = L;
    LNode *s = (LNode *)malloc(sizeof(LNode));
    s->data = 99;
    p->next = s;          /* 先断前 */
    s->next = p->next;    /* 再取 p->next —— 它现在就是 s 自己 */

    printf("沿着 next 往下走，最多打印 12 个：\n");
    LNode *q = L->next;
    for (int k = 0; q && k < 12; ++k, q = q->next)
        printf("%d ", q->data);
    printf("\n");

    if (q == q->next) printf("卡住了：这个结点的 next 指着它自己\n");
    return 0;
}
