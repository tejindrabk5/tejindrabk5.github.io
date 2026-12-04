#include <stdio.h>
#include <stdlib.h>

#define OK 1
#define ERROR 0
#define OVERFLOW -2

typedef int Status;
typedef int ElemType;

typedef struct LNode {
    ElemType      data;
    struct LNode *next;
} LNode, *LinkList;

Status InitList(LinkList *L) {                     /* 建一个空的头结点 */
    *L = (LinkList)malloc(sizeof(LNode));
    if (!*L) exit(OVERFLOW);
    (*L)->next = NULL;
    return OK;
}

Status GetElem(LinkList L, int i, ElemType *e) {
    LNode *p = L->next;
    int j = 1;
    while (p && j < i) { p = p->next; ++j; }
    if (!p || j > i) return ERROR;
    *e = p->data;
    return OK;
}

Status ListInsert(LinkList L, int i, ElemType e) {
    LNode *p = L;
    int j = 0;
    while (p && j < i - 1) { p = p->next; ++j; }   /* 停在 i-1 */
    if (!p || j > i - 1) return ERROR;
    LNode *s = (LNode *)malloc(sizeof(LNode));
    if (!s) exit(OVERFLOW);
    s->data = e;
    s->next = p->next;                             /* 先接后 */
    p->next = s;                                   /* 再断前 */
    return OK;
}

Status ListDelete(LinkList L, int i, ElemType *e) {
    LNode *p = L, *q;
    int j = 0;
    while (p->next && j < i - 1) { p = p->next; ++j; }
    if (!p->next || j > i - 1) return ERROR;
    q = p->next;
    p->next = q->next;                             /* 先把链子接上 */
    *e = q->data;                                  /* 再取值 */
    free(q);
    return OK;
}

void CreateList_H(LinkList L, const ElemType *a, int n) {   /* 头插，逆序 */
    for (int k = 0; k < n; ++k) {
        LNode *s = (LNode *)malloc(sizeof(LNode));
        s->data = a[k];
        s->next = L->next;
        L->next = s;
    }
}

void CreateList_T(LinkList L, const ElemType *a, int n) {   /* 尾插，顺序 */
    LNode *r = L;
    for (int k = 0; k < n; ++k) {
        LNode *s = (LNode *)malloc(sizeof(LNode));
        s->data = a[k];
        s->next = NULL;
        r->next = s;
        r = s;
    }
}

void PrintList(const char *tag, LinkList L) {
    printf("[%s] ", tag);
    for (LNode *p = L->next; p; p = p->next) printf("%d -> ", p->data);
    printf("NULL\n");
}

int main(void) {
    const ElemType a[5] = {1, 2, 3, 4, 5};
    LinkList L;
    ElemType e;

    InitList(&L);
    CreateList_T(L, a, 5);
    PrintList("尾插", L);

    InitList(&L);            /* 另起一条，看头插 */
    CreateList_H(L, a, 5);
    PrintList("头插", L);

    ListInsert(L, 1, 99);
    PrintList("头部插99", L);

    ListDelete(L, 3, &e);
    printf("删第3个，取出 %d\n", e);
    PrintList("删完", L);

    if (GetElem(L, 2, &e) == OK) printf("取第2个 %d\n", e);
    if (GetElem(L, 9, &e) == ERROR) printf("取第9个 -> ERROR\n");
    return 0;
}
