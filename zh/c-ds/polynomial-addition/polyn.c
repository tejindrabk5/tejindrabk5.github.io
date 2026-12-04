#include <stdio.h>
#include <stdlib.h>

#define OK 1
#define ERROR 0

typedef int Status;

typedef struct {
    float coef;
    int   expn;
} term, ElemType;

typedef struct LNode {
    ElemType      data;
    struct LNode *next;
} LNode, *LinkList;

static int g_del = 0;      /* 抵消掉的结点个数，课本没有 */

void InitList(LinkList *L) {
    *L = (LinkList)malloc(sizeof(LNode));
    (*L)->next = NULL;
}

void CreatePolyn(LinkList L, const term *t, int n) {
    LNode *r = L;
    while (r->next) r = r->next;
    for (int k = 0; k < n; ++k) {
        LNode *s = (LNode *)malloc(sizeof(LNode));
        s->data = t[k];
        s->next = NULL;
        r->next = s;
        r = s;
    }
}

void PrintPolyn(const char *tag, LinkList L) {
    printf("%s", tag);
    LNode *p = L->next;
    if (!p) { printf("(空)\n"); return; }
    int first = 1;
    for (; p; p = p->next) {
        float c = p->data.coef;
        if (!first) printf(c < 0 ? " - " : " + ");
        else if (c < 0) printf("-");
        first = 0;
        if (c < 0) c = -c;
        if (p->data.expn == 0) {
            printf("%g", c);
        } else {
            if (c != 1) printf("%g", c);
            printf("x");
            if (p->data.expn != 1) printf("^%d", p->data.expn);
        }
    }
    printf("\n");
}

/* 课本 AddPolyn：把 Pb 归并进 Pa，跑完 Pb 就没了 */
void AddPolyn(LinkList *Pa, LinkList *Pb) {
    LNode *ha = *Pa, *hb = *Pb;
    LNode *qa = ha->next, *qb = hb->next;
    LNode *pre = ha;

    while (qa && qb) {
        if (qa->data.expn < qb->data.expn) {
            pre = qa;                        /* A 的结点原地留下 */
            qa  = qa->next;
        } else if (qa->data.expn > qb->data.expn) {
            LNode *t = qb->next;             /* 把 B 的结点插到 qa 前面 */
            qb->next = qa;
            pre->next = qb;
            pre = qb;
            qb = t;
        } else {
            qa->data.coef += qb->data.coef;
            LNode *tb = qb->next;
            if (qa->data.coef == 0) {        /* 系数为零，两个都删 */
                LNode *ta = qa->next;
                pre->next = ta;
                free(qa);
                qa = ta;
                g_del++;
            } else {
                pre = qa;
                qa  = qa->next;
            }
            free(qb);
            qb = tb;
        }
    }
    if (qb) pre->next = qb;                  /* B 还有剩，整段挂上去 */
    free(hb);
    *Pb = NULL;
}

int main(void) {
    /* 课本的例子：A = 7 + 3x + 9x^8 + 5x^17，B = 8x + 22x^7 - 9x^8 */
    term ta[4] = {{7, 0}, {3, 1}, {9, 8}, {5, 17}};
    term tb[3] = {{8, 1}, {22, 7}, {-9, 8}};
    LinkList Pa, Pb;

    InitList(&Pa); CreatePolyn(Pa, ta, 4);
    InitList(&Pb); CreatePolyn(Pb, tb, 3);
    PrintPolyn("A   = ", Pa);
    PrintPolyn("B   = ", Pb);

    AddPolyn(&Pa, &Pb);
    PrintPolyn("A+B = ", Pa);
    printf("抵消掉的结点: %d\n", g_del);
    printf("Pb 现在: %s\n", Pb ? "还有效" : "是 NULL，已经被 free 了");

    /* 第二组：浮点系数，分两次加，看它消不干净 */
    term tg[1] = {{0.3f, 2}};
    term th[1] = {{0.6f, 2}};
    term ti[1] = {{-0.9f, 2}};
    LinkList Pg, Ph, Pi;
    InitList(&Pg); CreatePolyn(Pg, tg, 1);
    InitList(&Ph); CreatePolyn(Ph, th, 1);
    InitList(&Pi); CreatePolyn(Pi, ti, 1);

    printf("\n--- 0.3x^2 先加 0.6x^2，再加 -0.9x^2 ---\n");
    AddPolyn(&Pg, &Ph);
    PrintPolyn("途中  ", Pg);
    AddPolyn(&Pg, &Pi);
    PrintPolyn("结果  ", Pg);
    printf("最后一项的 coef = %.9g\n", Pg->next ? Pg->next->data.coef : 0.0f);
    printf("它 == 0.0f 吗: %s\n", (Pg->next && Pg->next->data.coef == 0.0f) ? "是" : "不是");
    /* 第三组：把 A 写成降序，看前提被破坏之后的结果 */
    term tc[2] = {{5, 17}, {7, 0}};
    term td[3] = {{8, 1}, {22, 7}, {-9, 8}};
    LinkList Pc, Pd;
    InitList(&Pc); CreatePolyn(Pc, tc, 2);
    InitList(&Pd); CreatePolyn(Pd, td, 3);
    printf("\n--- 把 A 写成 5x^17 + 7（降序）---\n");
    AddPolyn(&Pc, &Pd);
    PrintPolyn("C+D = ", Pc);
    return 0;
}
