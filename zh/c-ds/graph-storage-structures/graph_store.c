#include <stdio.h>
#include <stdlib.h>
/* 7.1/7.2 图的定义与存储结构：邻接矩阵、邻接表，同一张图两种存法 */
#define V 6
typedef struct ArcNode { int adjvex; struct ArcNode *nextarc; } ArcNode;
typedef struct VNode { char data; ArcNode *firstarc; } VNode, AdjList[V];
typedef struct { AdjList vertices; int vexnum, arcnum; } ALGraph;
/* 无向图的边：顶点用 0..5 表示 */
static int edges[][2] = {{0,1},{0,2},{1,2},{1,3},{2,4},{3,4},{3,5},{4,5}};
#define E (int)(sizeof edges / sizeof edges[0])
static int M[V][V];
int main(void) {
    ALGraph G; int i, j, deg[V] = {0};
    char name[V] = {'A','B','C','D','E','F'};
    G.vexnum = V; G.arcnum = E;
    for (i = 0; i < V; i++) { G.vertices[i].data = name[i]; G.vertices[i].firstarc = NULL; }
    for (i = 0; i < E; i++) {
        int u = edges[i][0], v = edges[i][1];
        M[u][v] = M[v][u] = 1;                   /* 邻接矩阵：对称 */
        ArcNode *p = malloc(sizeof(ArcNode));
        p->adjvex = v; p->nextarc = G.vertices[u].firstarc; G.vertices[u].firstarc = p;
        p = malloc(sizeof(ArcNode));
        p->adjvex = u; p->nextarc = G.vertices[v].firstarc; G.vertices[v].firstarc = p;
        deg[u]++; deg[v]++;
    }
    printf("无向图：%d 个顶点，%d 条边\n\n", V, E);
    printf("邻接矩阵（%d x %d = %d 个格子，其中 %d 个是 1）：\n    ", V, V, V * V, 2 * E);
    for (j = 0; j < V; j++) printf("%2c", name[j]);
    printf("\n");
    for (i = 0; i < V; i++) {
        printf("  %c ", name[i]);
        for (j = 0; j < V; j++) printf("%2d", M[i][j]);
        printf("\n");
    }
    printf("\n邻接表（头插法，所以每个顶点的链是反的）：\n");
    for (i = 0; i < V; i++) {
        ArcNode *p; printf("  %c(%d) →", name[i], deg[i]);
        for (p = G.vertices[i].firstarc; p; p = p->nextarc) printf(" %c", name[p->adjvex]);
        printf(" ^\n");
    }
    printf("\n度数（无向图：矩阵该行 1 的个数 = 邻接表链长）：");
    for (i = 0; i < V; i++) printf(" %c=%d", name[i], deg[i]);
    printf("\n度数之和 = %d = 2 * 边数 %d\n", 2 * E, E);
    printf("\n空间对比：矩阵 %d 个 int（%zu 字节）；邻接表 %d 个边结点（每点 %zu 字节）+ %d 个头\n",
           V * V, V * V * sizeof(int), 2 * E, sizeof(ArcNode), V);
    return 0;
}
