#include <stdio.h>
#include <string.h>

#define N 8

static const char *name[N] = { "v1","v2","v3","v4","v5","v6","v7","v8" };

/* v1-v2 v1-v3 v2-v4 v2-v5 v3-v6 v3-v7 v4-v8 v5-v8 v6-v8 v7-v8 */
static int M[N][N];
static int adj[N][N], deg[N];

static char seq[64];
static int  seqlen;
static void Rec(char c) { seq[seqlen++] = c; }

static void BuildGraph(void) {
    int edges[][2] = {
        {0,1},{0,2},{1,3},{1,4},{2,5},{2,6},{3,7},{4,7},{5,7},{6,7}
    };
    for (unsigned e = 0; e < sizeof edges / sizeof edges[0]; ++e) {
        int a = edges[e][0], b = edges[e][1];
        M[a][b] = M[b][a] = 1;
        adj[a][deg[a]++] = b;
        adj[b][deg[b]++] = a;
    }
}

static void PrintMatrix(void) {
    printf("  adjacency matrix:\n     ");
    for (int i = 0; i < N; ++i) printf("%3s", name[i]);
    printf("\n");
    for (int i = 0; i < N; ++i) {
        printf("  %-3s", name[i]);
        for (int j = 0; j < N; ++j) printf("%3d", M[i][j]);
        printf("\n");
    }
    printf("  adjacency list:\n");
    for (int i = 0; i < N; ++i) {
        printf("  %-3s ->", name[i]);
        for (int k = 0; k < deg[i]; ++k) printf(" %s", name[adj[i][k]]);
        printf("\n");
    }
}

/* ---------- DFS, recursive, matrix ---------- */
static int vis[N];
static void DFS_Rec(int u) {
    vis[u] = 1; Rec(name[u][1]);
    for (int v = 0; v < N; ++v)
        if (M[u][v] && !vis[v]) DFS_Rec(v);
}

/* ---------- DFS, explicit stack, matrix ---------- */
static void DFS_Stack(void) {
    int st[N * 4], top = 0;
    memset(vis, 0, sizeof vis);
    st[top++] = 0;
    while (top) {
        int u = st[--top];
        if (vis[u]) continue;
        vis[u] = 1; Rec(name[u][1]);
        for (int v = N - 1; v >= 0; --v)          /* push in reverse so v1..v8 pops in order */
            if (M[u][v] && !vis[v]) st[top++] = v;
    }
}

/* same thing but pushed in natural order -> neighbours come out reversed */
static void DFS_StackNaive(void) {
    int st[N * 4], top = 0;
    memset(vis, 0, sizeof vis);
    st[top++] = 0;
    while (top) {
        int u = st[--top];
        if (vis[u]) continue;
        vis[u] = 1; Rec(name[u][1]);
        for (int v = 0; v < N; ++v)
            if (M[u][v] && !vis[v]) st[top++] = v;
    }
}

/* ---------- BFS, queue, adjacency list ---------- */
static void BFS(void) {
    int q[N * 4], front = 0, rear = 0;
    memset(vis, 0, sizeof vis);
    vis[0] = 1; Rec(name[0][1]); q[rear++] = 0;
    while (front != rear) {
        int u = q[front++];
        for (int k = 0; k < deg[u]; ++k) {
            int v = adj[u][k];
            if (!vis[v]) { vis[v] = 1; Rec(name[v][1]); q[rear++] = v; }
        }
    }
}

static void Run(const char *tag, void (*fn)(void)) {
    seqlen = 0; seq[0] = 0;
    fn();
    seq[seqlen] = 0;
    printf("  %-28s %s\n", tag, seq);
}

int main(void) {
    BuildGraph();
    PrintMatrix();

    printf("\n  traversal order (numbers only):\n");
    seqlen = 0; memset(vis, 0, sizeof vis);
    for (int i = 0; i < N; ++i) if (!vis[i]) DFS_Rec(i);
    seq[seqlen] = 0; printf("  %-28s %s\n", "DFS recursive (matrix)", seq);

    Run("DFS stack, reversed push", DFS_Stack);
    Run("DFS stack, natural push", DFS_StackNaive);
    Run("BFS queue (adjacency list)", BFS);
    return 0;
}
