#include <stdio.h>
/* 7.5 有向无环图：拓扑排序（AOV）与关键路径（AOE） */
#define V 6
#define A 8
typedef struct { int from, to, w; } Act;
/* AOE 图：顶点 0..5 是事件，8 项活动 */
static Act acts[A] = {{0,1,3},{0,2,2},{1,3,2},{1,4,3},{2,3,4},{2,4,3},{3,5,3},{4,5,1}};
static int indeg[V], ve[V], vl[V];
static int adj[V][V], wgt[V][V], deg[V];
int main(void) {
    int i, j, q[V], head = 0, tail = 0, cnt = 0, maxv = 0;
    for (i = 0; i < A; i++) {
        adj[acts[i].from][deg[acts[i].from]++] = acts[i].to;
        wgt[acts[i].from][acts[i].to] = acts[i].w;
        indeg[acts[i].to]++;
    }
    printf("AOV：入度 ");
    for (i = 0; i < V; i++) printf("v%d=%d ", i, indeg[i]);
    printf("\n拓扑序列：");
    for (i = 0; i < V; i++) if (!indeg[i]) q[tail++] = i;
    while (head < tail) {
        int u = q[head++]; printf("v%d ", u); cnt++;
        for (i = 0; i < deg[u]; i++) { int v = adj[u][i]; if (--indeg[v] == 0) q[tail++] = v; }
    }
    printf("\n出队 %d 个顶点（%s）\n\n", cnt, cnt == V ? "无环，拓扑排序成功" : "有环，排序失败");
    /* ---- 关键路径：先正推 ve，再逆推 vl ---- */
    for (i = 0; i < V; i++) { ve[i] = 0; indeg[i] = 0; }
    for (i = 0; i < A; i++) indeg[acts[i].to]++;
    head = tail = 0;
    for (i = 0; i < V; i++) if (!indeg[i]) q[tail++] = i;
    while (head < tail) {
        int u = q[head++];
        for (i = 0; i < deg[u]; i++) {
            int v = adj[u][i];
            if (ve[u] + wgt[u][v] > ve[v]) ve[v] = ve[u] + wgt[u][v];
            if (--indeg[v] == 0) q[tail++] = v;
        }
    }
    for (i = 0; i < V; i++) if (ve[i] > maxv) maxv = ve[i];
    printf("ve（最早开始）：");
    for (i = 0; i < V; i++) printf("v%d=%d ", i, ve[i]);
    printf("\n工程总工期 = %d\n", maxv);
    for (i = 0; i < V; i++) vl[i] = maxv;
    /* 逆拓扑序推 vl */
    for (i = V - 1; i >= 0; i--) {
        for (j = 0; j < deg[i]; j++) {
            int v = adj[i][j];
            if (vl[v] - wgt[i][v] < vl[i]) vl[i] = vl[v] - wgt[i][v];
            if (vl[i] < 0) vl[i] = 0;
        }
    }
    printf("vl（最迟开始）：");
    for (i = 0; i < V; i++) printf("v%d=%d ", i, vl[i]);
    printf("\n\n活动明细（e=最早开始，l=最迟开始，l-e=0 即关键活动）：\n");
    printf("  %-10s %3s %3s %3s %3s %s\n", "活动", "e", "l", "l-e", "权", "是否关键");
    { int crit = 0, critw = 0;
      for (i = 0; i < A; i++) {
        int e = ve[acts[i].from], l = vl[acts[i].to] - acts[i].w;
        int iscrit = (e == l);
        crit += iscrit; if (iscrit) critw += acts[i].w;
        printf("  v%d→v%d %4d %3d %3d %3d %s\n", acts[i].from, acts[i].to, e, l, l - e, acts[i].w,
               iscrit ? "★" : "");
      }
      printf("\n关键活动 %d 项 / 共 %d 项；关键活动权之和 = %d，工期 = %d，%s\n",
             crit, A, critw, maxv, critw == maxv ? "两者相等（关键路径上不能有空转）" : "不相等，说明算错了");
    }
    return 0;
}
