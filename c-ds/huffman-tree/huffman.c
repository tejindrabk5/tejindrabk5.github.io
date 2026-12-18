#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXLEAF 32
#define MAXNODE (2 * MAXLEAF - 1)

typedef struct { int weight, parent, lchild, rchild; } HTNode;
typedef struct { char ch[8]; char code[16]; } Code;

static long g_scan;

/* textbook Select: find the two smallest unused nodes by scanning [1..n] */
void Select(HTNode *HT, int n, int *s1, int *s2) {
    int min1 = 0x7fffffff, min2 = 0x7fffffff;
    *s1 = *s2 = 0;
    for (int i = 1; i <= n; ++i) {
        if (HT[i].parent) continue;
        ++g_scan;
        if (HT[i].weight < min1) {
            min2 = min1; *s2 = *s1;
            min1 = HT[i].weight; *s1 = i;
        } else if (HT[i].weight < min2) {
            min2 = HT[i].weight; *s2 = i;
        }
    }
}

/* the trap: writing it as "take min1 once, then scan again" wastes a pass,
   and if you forget to reset min1 the second scan returns the same node */
void SelectBuggy(HTNode *HT, int n, int *s1, int *s2) {
    int min1 = 0x7fffffff;
    *s1 = 0;
    for (int i = 1; i <= n; ++i)
        if (!HT[i].parent && HT[i].weight < min1) { min1 = HT[i].weight; *s1 = i; }
    int min2 = 0x7fffffff;
    *s2 = 0;
    for (int i = 1; i <= n; ++i)                       /* min1 not excluded */
        if (!HT[i].parent && HT[i].weight < min2) { min2 = HT[i].weight; *s2 = i; }
}

int BuildHuffman(const int *w, int n, HTNode *HT, Code *codes, int buggy) {
    for (int i = 1; i <= 2 * n - 1; ++i) {
        HT[i].weight = 0; HT[i].parent = 0; HT[i].lchild = 0; HT[i].rchild = 0;
    }
    for (int i = 1; i <= n; ++i) HT[i].weight = w[i - 1];
    g_scan = 0;
    for (int i = n + 1; i <= 2 * n - 1; ++i) {
        int s1, s2;
        if (buggy) SelectBuggy(HT, i - 1, &s1, &s2);
        else       Select(HT, i - 1, &s1, &s2);
        if (buggy && s1 == s2) return -1;               /* same node picked twice */
        HT[s1].parent = i; HT[s2].parent = i;
        HT[i].lchild = s1; HT[i].rchild = s2;
        HT[i].weight = HT[s1].weight + HT[s2].weight;
    }

    for (int i = 1; i <= n; ++i) {
        char tmp[16];
        int len = 0, p = i;
        while (HT[p].parent) {
            int par = HT[p].parent;
            tmp[len++] = (HT[par].lchild == p) ? '0' : '1';
            p = par;
        }
        for (int k = 0; k < len; ++k) codes[i].code[k] = tmp[len - 1 - k];
        codes[i].code[len] = '\0';
    }

    int wpl = 0;
    for (int i = 1; i <= n; ++i) wpl += HT[i].weight * (int)strlen(codes[i].code);
    return wpl;
}

int main(void) {
    int w[] = { 5, 29, 7, 8, 14, 23, 3, 11 };
    int n = (int)(sizeof w / sizeof w[0]);
    const char *names[] = { "A", "B", "C", "D", "E", "F", "G", "H" };

    HTNode HT[MAXNODE + 1];
    Code codes[MAXNODE + 1];

    printf("weights:");
    for (int i = 0; i < n; ++i) printf(" %s=%d", names[i], w[i]);
    printf("\n\n");

    int wpl = BuildHuffman(w, n, HT, codes, 0);
    long scans = g_scan;

    printf("  %-4s %-6s %s\n", "ch", "weight", "code");
    for (int i = 1; i <= n; ++i)
        printf("  %-4s %-6d %s\n", names[i - 1], HT[i].weight, codes[i].code);
    printf("\n  WPL = %d, Select scanned %ld nodes in total\n", wpl, scans);

    /* the node weights the tree ended up with, in creation order */
    printf("\n  internal nodes: ");
    for (int i = n + 1; i <= 2 * n - 1; ++i) printf("%d ", HT[i].weight);
    printf("\n");

    printf("\n=== same tree, children of every internal node swapped ===\n");
    {
        HTNode HT3[MAXNODE + 1];
        Code c3[MAXNODE + 1];
        int r3 = BuildHuffman(w, n, HT3, c3, 0);
        for (int i = n + 1; i <= 2 * n - 1; ++i) {
            int t = HT3[i].lchild; HT3[i].lchild = HT3[i].rchild; HT3[i].rchild = t;
        }
        for (int i = 1; i <= n; ++i) {
            char tmp[16]; int len = 0, p = i;
            while (HT3[p].parent) {
                int par = HT3[p].parent;
                tmp[len++] = (HT3[par].lchild == p) ? '0' : '1';
                p = par;
            }
            for (int k = 0; k < len; ++k) c3[i].code[k] = tmp[len - 1 - k];
            c3[i].code[len] = '\0';
        }
        for (int i = 1; i <= n; ++i)
            printf("  %s: %-6s -> %s\n", names[i - 1], codes[i].code, c3[i].code);
        printf("  WPL still %d\n", r3);
    }

    printf("\n=== Select that does not exclude its first pick ===\n");
    HTNode HT2[MAXNODE + 1];
    int r = BuildHuffman(w, n, HT2, codes, 1);
    if (r == -1) printf("  -> picked the same node twice, tree is invalid\n");
    else         printf("  -> WPL = %d (expected %d)\n", r, wpl);
    return 0;
}
