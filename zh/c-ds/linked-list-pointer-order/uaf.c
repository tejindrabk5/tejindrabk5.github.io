/* 删除时先 free 再取值，编译能过，跑起来读的是已释放的内存 */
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
    for (int k = 1; k <= 5; ++k) {
        LNode *s = (LNode *)malloc(sizeof(LNode));
        s->data = k; s->next = NULL;
        r->next = s; r = s;
    }

    LNode *q = L->next;      /* 要删的第一个结点 */
    free(q);                 /* 先还了 */
    printf("取出的值: %d\n", q->data);   /* 再读 —— 这里出事 */
    L->next = q->next;       /* 链子也接在已释放的结点上 */

    printf("表头之后第一个: %d\n", L->next->data);
    return 0;
}
