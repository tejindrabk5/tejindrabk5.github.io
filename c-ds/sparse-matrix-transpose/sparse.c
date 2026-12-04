#include <stdio.h>
#include <string.h>

#define MAXSIZE 64

typedef struct { int i, j, e; } Triple;          /* row, col, value, all 1-based */
typedef struct { Triple data[MAXSIZE + 1]; int mu, nu, tu; } TSMatrix;

void PrintMatrix(const char *name, const TSMatrix *M) {
    printf("  %s (%d x %d, %d nonzeros)\n", name, M->mu, M->nu, M->tu);
    int k = 1;
    for (int r = 1; r <= M->mu; ++r) {
        printf("   ");
        for (int c = 1; c <= M->nu; ++c) {
            if (k <= M->tu && M->data[k].i == r && M->data[k].j == c) printf("%4d", M->data[k++].e);
            else printf("%4d", 0);
        }
        printf("\n");
    }
}

void PrintTriples(const char *name, const TSMatrix *M) {
    printf("  %s triples:\n", name);
    for (int k = 1; k <= M->tu; ++k)
        printf("    [%d] (%d,%d) = %d\n", k, M->data[k].i, M->data[k].j, M->data[k].e);
}

/* ---------- slow: scan the whole source once per column ---------- */
void TransposeSlow(const TSMatrix *M, TSMatrix *T) {
    T->mu = M->nu; T->nu = M->mu; T->tu = M->tu;
    if (T->tu == 0) return;
    int q = 1;
    for (int col = 1; col <= M->nu; ++col)
        for (int p = 1; p <= M->tu; ++p)
            if (M->data[p].j == col) {
                T->data[q].i = M->data[p].j;
                T->data[q].j = M->data[p].i;
                T->data[q].e = M->data[p].e;
                ++q;
            }
}

/* ---------- fast: count per column, prefix-sum, then place ---------- */
static int g_placed, g_moved;

void TransposeFast(const TSMatrix *M, TSMatrix *T, int trace) {
    int num[64] = {0}, cpot[64] = {0};
    T->mu = M->nu; T->nu = M->mu; T->tu = M->tu;
    if (T->tu == 0) return;

    for (int t = 1; t <= M->tu; ++t) ++num[M->data[t].j];
    cpot[1] = 1;
    for (int col = 2; col <= M->nu; ++col) cpot[col] = cpot[col - 1] + num[col - 1];

    if (trace) {
        printf("  %-6s", "col");
        for (int c = 1; c <= M->nu; ++c) printf("%4d", c);
        printf("\n  %-6s", "num");
        for (int c = 1; c <= M->nu; ++c) printf("%4d", num[c]);
        printf("\n  %-6s", "cpot");
        for (int c = 1; c <= M->nu; ++c) printf("%4d", cpot[c]);
        printf("\n");
    }

    g_placed = 0; g_moved = 0;
    for (int p = 1; p <= M->tu; ++p) {
        int col = M->data[p].j;
        int q = cpot[col];
        T->data[q].i = M->data[p].j;
        T->data[q].j = M->data[p].i;
        T->data[q].e = M->data[p].e;
        ++cpot[col];
        ++g_placed;
        if (q != p) ++g_moved;
    }
}

/* ---------- the bug: forget to bump cpot[col] ---------- */
void TransposeBuggy(const TSMatrix *M, TSMatrix *T) {
    int num[64] = {0}, cpot[64] = {0};
    T->mu = M->nu; T->nu = M->mu; T->tu = M->tu;
    for (int t = 1; t <= M->tu; ++t) ++num[M->data[t].j];
    cpot[1] = 1;
    for (int col = 2; col <= M->nu; ++col) cpot[col] = cpot[col - 1] + num[col - 1];
    for (int p = 1; p <= M->tu; ++p) {
        int col = M->data[p].j;
        int q = cpot[col];
        T->data[q].i = M->data[p].j;
        T->data[q].j = M->data[p].i;
        T->data[q].e = M->data[p].e;
        /* missing ++cpot[col]; */
    }
}

static int Same(const TSMatrix *A, const TSMatrix *B) {
    if (A->tu != B->tu || A->mu != B->mu || A->nu != B->nu) return 0;
    for (int k = 1; k <= A->tu; ++k)
        if (A->data[k].i != B->data[k].i || A->data[k].j != B->data[k].j ||
            A->data[k].e != B->data[k].e) return 0;
    return 1;
}

int main(void) {
    TSMatrix M = { .mu = 6, .nu = 7, .tu = 8,
        .data = { {0,0,0},
                  {1,2,12}, {1,3,9},  {3,1,-3}, {3,6,14},
                  {4,3,24}, {5,2,18}, {6,1,15}, {6,4,-7} } };

    PrintTriples("M", &M);

    TSMatrix T1, T2, T3;
    TransposeSlow(&M, &T1);
    TransposeFast(&M, &T2, 1);
    printf("\n  slow vs fast: %s\n", Same(&T1, &T2) ? "identical" : "DIFFERENT");

    printf("\n=== fast transpose result ===\n");
    PrintMatrix("T", &T2);
    printf("  placed %d nonzeros, %d of them landed in a different slot index\n",
           g_placed, g_moved);

    printf("\n=== same code without ++cpot[col] ===\n");
    memset(&T3, 0, sizeof T3);
    TransposeBuggy(&M, &T3);
    PrintTriples("T (buggy)", &T3);
    int filled = 0;
    for (int k = 1; k <= T3.tu; ++k) if (T3.data[k].e != 0) ++filled;
    printf("  wrote %d triples, only %d slots actually hold a value\n", T3.tu, filled);
    return 0;
}
