#include <stdio.h>
#include <stdlib.h>
/* 3.1 栈：顺序栈和链栈，接口一样，看谁更适合"深浅不定"的场景 */
#define STACK_INIT_SIZE 4
#define STACKINCREMENT 2
typedef struct { int *base, *top; int stacksize; } SqStack;
typedef struct LNode { int data; struct LNode *next; } LNode, *LinkStack;

int sq_init(SqStack *S) {
    S->base = malloc(STACK_INIT_SIZE * sizeof(int));
    if (!S->base) return 0;
    S->top = S->base; S->stacksize = STACK_INIT_SIZE; return 1;
}
int sq_push(SqStack *S, int e) {
    if (S->top - S->base >= S->stacksize) {          /* 满则扩容，课本 3.1.2 的做法 */
        int *p = realloc(S->base, (S->stacksize + STACKINCREMENT) * sizeof(int));
        if (!p) return 0;
        S->base = p; S->top = S->base + S->stacksize; S->stacksize += STACKINCREMENT;
    }
    *S->top++ = e; return 1;
}
int sq_pop(SqStack *S, int *e) { if (S->top == S->base) return 0; *e = *--S->top; return 1; }
int sq_len(SqStack *S) { return (int)(S->top - S->base); }

void ls_init(LinkStack *S) { *S = NULL; }
int ls_push(LinkStack *S, int e) {
    LNode *p = malloc(sizeof(LNode)); if (!p) return 0;
    p->data = e; p->next = *S; *S = p; return 1;
}
int ls_pop(LinkStack *S, int *e) {
    LNode *p = *S; if (!p) return 0;
    *e = p->data; *S = p->next; free(p); return 1;
}
int main(void) {
    SqStack S; LinkStack L; int i, e, fail = 0;
    sq_init(&S); ls_init(&L);
    printf("依次压入 1..10：\n");
    for (i = 1; i <= 10; i++) {
        int a = sq_push(&S, i), b = ls_push(&L, i);
        printf("  push %2d  sq=%d ls=%d  顺序栈 stacksize=%d len=%d\n",
               i, a, b, S.stacksize, sq_len(&S));
        if (!a || !b) fail++;
    }
    printf("\n顺序栈最终 stacksize=%d（初始 4，每次 +2），链栈结点数=10\n", S.stacksize);
    printf("依次弹出：\n  seq: ");
    while (sq_pop(&S, &e)) printf("%d ", e);
    printf("\n  link:");
    while (ls_pop(&L, &e)) printf(" %d", e);
    printf("\n\n对空栈再弹一次：seq=%d link=%d（0 表示失败，不是 0 这个值）\n",
           sq_pop(&S, &e), ls_pop(&L, &e));
    printf("push 失败次数 = %d\n", fail);
    free(S.base);
    return 0;
}
