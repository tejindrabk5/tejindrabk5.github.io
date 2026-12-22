#include <stdio.h>
#include <stdlib.h>
/* 6.1 树的类型定义：双亲表示法，验证 n = 边数 + 1 */
#define MAXN 12
typedef struct { int data; int parent; } PTNode;
typedef struct { PTNode nodes[MAXN]; int r, n; } PTree;
int main(void) {
    /* 手工造一棵树：0 是根，1..3 的孩子，4..7 挂在 1、2 下，8..11 挂在 4、5 下 */
    int par[MAXN] = {-1, 0, 0, 0, 1, 1, 2, 3, 4, 4, 5, 5};
    PTree T; int i, deg[MAXN] = {0}, leaves = 0, edges = 0, depth, maxd = 0;
    int dep[MAXN];
    T.r = 0; T.n = MAXN;
    for (i = 0; i < MAXN; i++) { T.nodes[i].data = i; T.nodes[i].parent = par[i]; }
    for (i = 1; i < MAXN; i++) { deg[par[i]]++; edges++; }
    for (i = 0; i < MAXN; i++) if (deg[i] == 0) leaves++;
    for (i = 0; i < MAXN; i++) {
        depth = 0; int p = i;
        while (p != -1) { depth++; p = par[p]; }
        dep[i] = depth - 1;
        if (dep[i] > maxd) maxd = dep[i];
    }
    printf("%-6s %-8s %-6s %-6s\n", "结点", "双亲", "度数", "层次");
    for (i = 0; i < MAXN; i++)
        printf("%-6d %-8d %-6d %-6d\n", i, T.nodes[i].parent, deg[i], dep[i]);
    printf("\n结点数 n = %d，边数 = %d，n-1 = %d\n", MAXN, edges, MAXN - 1);
    printf("度数之和 = %d（等于边数，因为每个非根结点贡献一条边）\n", edges);
    printf("叶子结点 %d 个，分支结点 %d 个\n", leaves, MAXN - leaves);
    printf("树高（根为第 0 层）= %d，按课本“层次从 1 起”是 %d\n", maxd, maxd + 1);
    return 0;
}
