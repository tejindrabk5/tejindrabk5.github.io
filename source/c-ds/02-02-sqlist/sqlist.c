/* 严蔚敏《数据结构（C语言版）》2.2 线性表的顺序表示和实现
 * 编译：clang -std=c99 -Wall -Wextra -o sqlist sqlist.c
 */
#include <stdio.h>
#include <stdlib.h>

#define OK            1
#define ERROR         0
#define TRUE          1
#define FALSE         0
#define OVERFLOW     -2
#define LIST_INIT_SIZE 20    /* 线性表存储空间的初始分配量 */
#define LISTINCREMENT 10     /* 存储空间分配增量 */

typedef int Status;          /* 函数结果状态代码 */
typedef int ElemType;

typedef struct {
    ElemType *elem;          /* 存储空间基址 */
    int       length;        /* 当前长度 */
    int       listsize;      /* 当前分配的存储容量（以 sizeof(ElemType) 为单位） */
} SqList;

static long g_move = 0;      /* 元素移动次数，仅用于观察 O(n) 的来源 */

Status InitList_Sq(SqList *L) {
    L->elem = (ElemType *)malloc(LIST_INIT_SIZE * sizeof(ElemType));
    if (!L->elem) exit(OVERFLOW);
    L->length   = 0;
    L->listsize = LIST_INIT_SIZE;
    return OK;
}

/* 在第 i 个位置之前插入 e，合法范围 1 <= i <= length+1 */
Status ListInsert_Sq(SqList *L, int i, ElemType e) {
    if (i < 1 || i > L->length + 1) return ERROR;   /* i 值不合法 */

    if (L->length >= L->listsize) {                 /* 当前存储空间已满，增加分配 */
        ElemType *newbase = (ElemType *)realloc(
            L->elem, (L->listsize + LISTINCREMENT) * sizeof(ElemType));
        if (!newbase) exit(OVERFLOW);
        L->elem      = newbase;
        L->listsize += LISTINCREMENT;
        printf("  [扩容] listsize: %d\n", L->listsize);
    }

    ElemType *q = &(L->elem[i - 1]);                /* q 指向插入位置 */
    ElemType *p;
    for (p = &(L->elem[L->length - 1]); p >= q; --p) {
        *(p + 1) = *p;                              /* 插入位置及之后的元素右移一位 */
        g_move++;
    }
    *q = e;
    ++L->length;
    return OK;
}

/* 删除第 i 个元素，用 e 返回其值 */
Status ListDelete_Sq(SqList *L, int i, ElemType *e) {
    if (i < 1 || i > L->length) return ERROR;

    ElemType *p = &(L->elem[i - 1]);                /* p 指向被删元素 */
    *e = *p;
    ElemType *q = L->elem + L->length - 1;          /* q 指向表尾元素 */
    for (++p; p <= q; ++p) {
        *(p - 1) = *p;                              /* 被删元素之后的元素左移一位 */
        g_move++;
    }
    --L->length;
    return OK;
}

void PrintList(const char *tag, const SqList *L) {
    printf("%-12s length=%-2d listsize=%-2d : ", tag, L->length, L->listsize);
    for (int i = 0; i < L->length; ++i) printf("%d ", L->elem[i]);
    printf("\n");
}

int main(void) {
    SqList L;
    ElemType e;
    Status st;

    InitList_Sq(&L);
    PrintList("初始", &L);

    for (int i = 1; i <= 8; ++i) ListInsert_Sq(&L, i, i * 10);
    PrintList("插入8个", &L);

    g_move = 0; st = ListInsert_Sq(&L, 1, 5);
    printf("[头插 i=1]    st=%d 移动 %ld 次\n", st, g_move);
    PrintList("头插后", &L);

    g_move = 0; st = ListInsert_Sq(&L, L.length + 1, 99);
    printf("[尾插 i=n+1]  st=%d 移动 %ld 次\n", st, g_move);
    PrintList("尾插后", &L);

    g_move = 0; st = ListInsert_Sq(&L, 3, 77);
    printf("[中插 i=3]    st=%d 移动 %ld 次\n", st, g_move);
    PrintList("中插后", &L);

    g_move = 0; st = ListDelete_Sq(&L, 1, &e);
    printf("[删 i=1]      st=%d 移动 %ld 次 删掉 %d\n", st, g_move, e);
    PrintList("删头后", &L);

    g_move = 0; st = ListDelete_Sq(&L, L.length, &e);
    printf("[删 i=n]      st=%d 移动 %ld 次 删掉 %d\n", st, g_move, e);
    PrintList("删尾后", &L);

    printf("---- 边界检查 ----\n");
    printf("插入 i=0         -> %s\n", ListInsert_Sq(&L, 0, 1) ? "OK" : "ERROR");
    printf("插入 i=n+2       -> %s\n", ListInsert_Sq(&L, L.length + 2, 1) ? "OK" : "ERROR");
    printf("删除 i=0         -> %s\n", ListDelete_Sq(&L, 0, &e) ? "OK" : "ERROR");

    printf("---- 填满 20 再插，看扩容 ----\n");
    while (L.length < LIST_INIT_SIZE) ListInsert_Sq(&L, L.length + 1, 1);
    printf("填满后 length=%d listsize=%d\n", L.length, L.listsize);
    ListInsert_Sq(&L, 1, 8);
    printf("再插一个后 length=%d\n", L.length);
    while (L.length < L.listsize) ListInsert_Sq(&L, L.length + 1, 2);
    ListInsert_Sq(&L, 1, 9);
    printf("再来一次后 length=%d\n", L.length);

    free(L.elem);
    return 0;
}
