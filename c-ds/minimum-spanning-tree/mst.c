#include <stdio.h>
#include <limits.h>
/* 7.4 图的连通性与最小生成树：Prim 和 Kruskal 用同一张带权图 */
#define V 6
#define INF 99999
static int W[V][V];      /* 邻接矩阵，0 表示无边 */
static const char *nm = "ABCDEF";
typedef struct { int u, v, w; } Edge;
static Edge E[32]; static int en = 0;
static int uf[V];
static int find(int x) { while (uf[x] >= 0) x = uf[x]; return x; }
static void add(int u, int v, int w) { W[u][v] = W[v][u] = w; E[en].u = u; E[en].v = v; E[en].w = w; en++; }
int main(void) {
    int i, j, k, total = 0, cnt = 0, lowcost[V], near[V], min, minid;
    int picked[V] = {0};
    add(0,1,6); add(0,2,1); add(0,3,5); add(1,2,5); add(1,4,3);
    add(2,3,5); add(2,4,6); add(2,5,4); add(3,5,2); add(4,5,6);
    /* ---- Prim：从顶点 0 出发，每次挑一条连到已选集合的最小边 ---- */
    for (i = 0; i < V; i++) { lowcost[i] = W[0][i] ? W[0][i] : INF; near[i] = 0; }
    picked[0] = 1;
    printf("Prim（从 A 出发）：\n");
    for (k = 1; k < V; k++) {
        min = INF; minid = -1;
        for (i = 1; i < V; i++) if (!picked[i] && lowcost[i] < min) { min = lowcost[i]; minid = i; }
        picked[minid] = 1; total += min;
        printf("  加入 %c-%c 权 %d\n", nm[near[minid]], nm[minid], min);
        for (i = 1; i < V; i++)
            if (!picked[i] && W[minid][i] && W[minid][i] < lowcost[i]) { lowcost[i] = W[minid][i]; near[i] = minid; }
    }
    printf("  Prim 总权 %d\n\n", total);
    /* ---- Kruskal：边排序，能并就并 ---- */
    for (i = 0; i < V; i++) uf[i] = -1;
    for (i = 0; i < en; i++) for (j = i + 1; j < en; j++) if (E[j].w < E[i].w) { Edge t = E[i]; E[i] = E[j]; E[j] = t; }
    total = 0; cnt = 0;
    printf("Kruskal（边按权排序后逐条试）：\n");
    for (i = 0; i < en && cnt < V - 1; i++) {
        int ru = find(E[i].u), rv = find(E[i].v);
        if (ru == rv) { printf("  跳过 %c-%c 权 %d（两端已连通，加了成环）\n", nm[E[i].u], nm[E[i].v], E[i].w); continue; }
        uf[ru] = rv; total += E[i].w; cnt++;
        printf("  加入 %c-%c 权 %d\n", nm[E[i].u], nm[E[i].v], E[i].w);
    }
    printf("  Kruskal 总权 %d，选了 %d 条边\n", total, cnt);
    return 0;
}
