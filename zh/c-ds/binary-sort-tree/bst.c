#include <stdio.h>
#include <stdlib.h>

typedef struct BSTNode { int key; struct BSTNode *lc, *rc; } BSTNode, *BSTree;

static int g_cmp;

BSTree Insert(BSTree T, int key) {
    if (!T) {
        T = (BSTree)malloc(sizeof(BSTNode));
        T->key = key; T->lc = T->rc = NULL;
        return T;
    }
    if (key < T->key)      T->lc = Insert(T->lc, key);
    else if (key > T->key) T->rc = Insert(T->rc, key);
    /* equal: do nothing, the textbook assumes no duplicates */
    return T;
}

BSTree Search(BSTree T, int key) {
    while (T) {
        ++g_cmp;
        if (key == T->key) return T;
        T = (key < T->key) ? T->lc : T->rc;
    }
    return NULL;
}

void InOrder(BSTree T) {
    if (!T) return;
    InOrder(T->lc);
    printf("%d ", T->key);
    InOrder(T->rc);
}

int Count(BSTree T) { return T ? 1 + Count(T->lc) + Count(T->rc) : 0; }
int Height(BSTree T) {
    if (!T) return 0;
    int a = Height(T->lc), b = Height(T->rc);
    return 1 + (a > b ? a : b);
}

BSTree DeleteBuggy(BSTree T, int key) {
    if (!T) return NULL;
    if (key < T->key) T->lc = DeleteBuggy(T->lc, key);
    else if (key > T->key) T->rc = DeleteBuggy(T->rc, key);
    else {
        if (!T->lc) { BSTree r = T->rc; free(T); return r; }
        if (!T->rc) { BSTree l = T->lc; free(T); return l; }
        BSTree s = T->rc;
        while (s->lc) s = s->lc;
        T->key = s->key;                 /* copy the successor's key */
        /* missing: T->rc = DeleteBuggy(T->rc, s->key); */
    }
    return T;
}

BSTree Delete(BSTree T, int key) {
    if (!T) return NULL;
    if (key < T->key) T->lc = Delete(T->lc, key);
    else if (key > T->key) T->rc = Delete(T->rc, key);
    else {
        if (!T->lc) { BSTree r = T->rc; free(T); return r; }
        if (!T->rc) { BSTree l = T->lc; free(T); return l; }
        BSTree s = T->rc;
        while (s->lc) s = s->lc;
        T->key = s->key;
        T->rc = Delete(T->rc, s->key);
    }
    return T;
}

static void FreeTree(BSTree T) { if (T) { FreeTree(T->lc); FreeTree(T->rc); free(T); } }

int main(void) {
    int keys[] = { 45, 24, 53, 12, 37, 93, 5, 28, 41, 60 };
    int n = (int)(sizeof keys / sizeof keys[0]);
    BSTree T = NULL;
    for (int i = 0; i < n; ++i) T = Insert(T, keys[i]);

    printf("insert order:");
    for (int i = 0; i < n; ++i) printf(" %d", keys[i]);
    printf("\n  inorder : "); InOrder(T);
    printf("\n  nodes %d, height %d\n", Count(T), Height(T));

    printf("\n=== search cost ===\n");
    int probes[] = { 41, 28, 93, 7 };
    for (int i = 0; i < 4; ++i) {
        g_cmp = 0;
        BSTree r = Search(T, probes[i]);
        printf("  key %-3d %-8s comparisons %d\n", probes[i], r ? "found" : "not found", g_cmp);
    }

    printf("\n=== delete three shapes ===\n");
    T = Delete(T, 12);
    printf("  after delete 12 (leaf)        : "); InOrder(T); printf("\n");
    T = Delete(T, 60);
    printf("  after delete 60 (one child)   : "); InOrder(T); printf("\n");
    T = Delete(T, 53);
    printf("  after delete 53 (two children): "); InOrder(T); printf("\n");
    printf("  nodes %d, height %d\n", Count(T), Height(T));
    FreeTree(T);

    printf("\n=== same tree, delete 37 but forget the recursive call ===\n");
    T = NULL;
    for (int i = 0; i < n; ++i) T = Insert(T, keys[i]);
    T = DeleteBuggy(T, 37);
    printf("  inorder: "); InOrder(T);
    printf("\n  nodes %d (was %d)\n", Count(T), n);
    return 0;
}
