#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct BTNode { char data; struct BTNode *lchild, *rchild; } BTNode, *BiTree;

#define MAXN 64

static char g_buf[64];
static int  g_n;
#define OUT(c) (g_buf[g_n++] = (c))

/* build from a preorder string with '#' for empty */
static const char *g_in;
BiTree Create(void) {
    char c = *g_in++;
    if (c == '#' || c == '\0') return NULL;
    BiTree t = (BiTree)malloc(sizeof(BTNode));
    t->data = c;
    t->lchild = Create();
    t->rchild = Create();
    return t;
}

void PreOrder(BiTree T)  { if (!T) return; OUT(T->data); PreOrder(T->lchild); PreOrder(T->rchild); }
void InOrder(BiTree T)   { if (!T) return; InOrder(T->lchild); OUT(T->data); InOrder(T->rchild); }
void PostOrder(BiTree T) { if (!T) return; PostOrder(T->lchild); PostOrder(T->rchild); OUT(T->data); }



/* non-recursive inorder, textbook shape */
void InOrderIter(BiTree T) {
    BiTree st[MAXN];
    int top = 0;
    BiTree p = T;
    while (p || top > 0) {
        if (p) { st[top++] = p; p = p->lchild; }
        else { p = st[--top]; OUT(p->data); p = p->rchild; }
    }
}

/* the version I wrote first: print when pushing */
void InOrderWrong(BiTree T) {
    BiTree st[MAXN];
    int top = 0;
    BiTree p = T;
    while (p || top > 0) {
        if (p) { st[top++] = p; OUT(p->data); p = p->lchild; }
        else { p = st[--top]; p = p->rchild; }
    }
}

void LevelOrder(BiTree T) {
    BiTree q[MAXN];
    int front = 0, rear = 0;
    if (T) q[rear++ % MAXN] = T;
    while (front != rear) {
        BiTree p = q[front++ % MAXN];
        OUT(p->data);
        if (p->lchild) q[rear++ % MAXN] = p->lchild;
        if (p->rchild) q[rear++ % MAXN] = p->rchild;
    }
}

int CountLeaf(BiTree T) {
    if (!T) return 0;
    if (!T->lchild && !T->rchild) return 1;
    return CountLeaf(T->lchild) + CountLeaf(T->rchild);
}

int Height(BiTree T) {
    if (!T) return 0;
    int a = Height(T->lchild), b = Height(T->rchild);
    return 1 + (a > b ? a : b);
}

static void Shape(BiTree T, int depth) {
    if (!T) return;
    Shape(T->rchild, depth + 1);
    for (int i = 0; i < depth; ++i) printf("    ");
    printf("%c\n", T->data);
    Shape(T->lchild, depth + 1);
}

int main(void) {
    g_in = "ABD##E##CF###";
    BiTree T = Create();

    printf("preorder string: ABD##E##CF###\n");
    printf("tree shape (rotated 90 degrees):\n");
    Shape(T, 0);

    static char pre[64], ino[64];
    g_n = 0; PreOrder(T);  printf("\n  preorder  : "); g_buf[g_n] = 0; printf("%s\n", g_buf); snprintf(pre, sizeof pre, "%s", g_buf);
    g_n = 0; InOrder(T);   g_buf[g_n] = 0; printf("  inorder   : %s\n", g_buf); snprintf(ino, sizeof ino, "%s", g_buf);
    g_n = 0; PostOrder(T); g_buf[g_n] = 0; printf("  postorder : %s\n", g_buf);
    g_n = 0; LevelOrder(T); g_buf[g_n] = 0; printf("  level     : %s\n", g_buf);
    printf("  leaves %d, height %d\n", CountLeaf(T), Height(T));

    printf("\n=== non-recursive inorder ===\n");
    g_n = 0; InOrderIter(T);  g_buf[g_n] = 0;
    printf("  textbook (visit after pop)  : %s  matches recursive inorder: %s\n",
           g_buf, strcmp(g_buf, ino) == 0 ? "yes" : "no");
    g_n = 0; InOrderWrong(T); g_buf[g_n] = 0;
    printf("  my first try (visit on push): %s  matches preorder: %s\n",
           g_buf, strcmp(g_buf, pre) == 0 ? "yes" : "no");

    /* nodes leak here on purpose, the process exits */
    return 0;
}
