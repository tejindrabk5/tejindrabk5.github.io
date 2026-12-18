#include <stdio.h>
#include <string.h>
#include <stdlib.h>
/* 5.4 广义表：从字符串建表，算长度/深度，复制一份 */
typedef enum { ATOM, LIST } Tag;
typedef struct GLNode {
    Tag tag;
    union { char atom; struct GLNode *hp; } v;   /* hp 指向子表 */
    struct GLNode *tp;                            /* tp 指向同层下一个 */
} GLNode, *GList;
static const char *s;
static GList parse(void);                          /* 解析一个元素（原子或子表） */
static GList parse_list(void) {                    /* 解析 "( ... )" */
    GList head = NULL, tail = NULL, node;
    s++;                                            /* 跳过 '(' */
    if (*s == ')') { s++; return NULL; }             /* 空表 */
    for (;;) {
        node = parse();
        if (!head) head = tail = node; else { tail->tp = node; tail = node; }
        if (*s == ',') { s++; continue; }
        if (*s == ')') { s++; break; }
    }
    return head;
}
static GList parse(void) {
    GList n = malloc(sizeof(GLNode));
    n->tp = NULL;
    if (*s == '(') { n->tag = LIST; n->v.hp = parse_list(); }
    else { n->tag = ATOM; n->v.atom = *s++; }
    return n;
}
static int depth(GList l) {
    int max = 1, d;
    for (; l; l = l->tp) {
        if (l->tag == LIST) { d = depth(l->v.hp) + 1; if (d > max) max = d; }
    }
    return max;
}
static int len(GList l) { int n = 0; for (; l; l = l->tp) n++; return n; }
static int atoms(GList l) {
    int n = 0;
    for (; l; l = l->tp) n += (l->tag == ATOM) ? 1 : atoms(l->v.hp);
    return n;
}
static void print(GList l) {
    printf("(");
    for (; l; l = l->tp) {
        if (l->tag == ATOM) printf("%c", l->v.atom);
        else print(l->v.hp);
        if (l->tp) printf(",");
    }
    printf(")");
}
static GList copy(GList l) {                        /* 递归复制：共享会出事 */
    GList head = NULL, tail = NULL, n;
    for (; l; l = l->tp) {
        n = malloc(sizeof(GLNode));
        n->tag = l->tag; n->tp = NULL;
        if (l->tag == ATOM) n->v.atom = l->v.atom;
        else n->v.hp = copy(l->v.hp);
        if (!head) head = tail = n; else { tail->tp = n; tail = n; }
    }
    return head;
}
int main(void) {
    GList L, C;
    s = "((a,b),c,(d,(e)))";
    L = parse_list();
    printf("原表 L = "); print(L); printf("\n");
    printf("  长度 len(L)   = %d（最外层元素个数）\n", len(L));
    printf("  深度 depth(L) = %d（括号最多套几层）\n", depth(L));
    printf("  原子个数      = %d\n", atoms(L));
    C = copy(L);
    printf("复制 C = "); print(C); printf("（新旧不共享结点，改 C 不影响 L）\n");
    C->v.hp->v.atom = 'z';                           /* 改 C 里第一个 a */
    printf("把 C 的第一个原子改成 z 后：\n  L = "); print(L);
    printf("\n  C = "); print(C); printf("\n");
    printf("\n空表 () 的长度 0、深度 1；只有一个原子的表深度也是 1。\n");
    printf("广义表的难点在“表头表尾”的递归定义：任何一个非空表都能拆成 (head, tail)，\n");
    printf("所有操作（深度、复制、遍历）都是对这个拆分做递归。\n");
    return 0;
}
