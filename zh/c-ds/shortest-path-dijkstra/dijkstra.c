#include <stdio.h>

#define NV  6
#define INF 0x7fffffff

static int W[NV][NV];

static void Build(void) {
    for (int i = 0; i < NV; ++i)
        for (int j = 0; j < NV; ++j)
            W[i][j] = (i == j) ? 0 : INF;
    int e[][3] = {
        {0,1,10},{0,4,5},{1,2,1},{1,4,2},{2,3,4},{3,0,7},{3,4,6}
    };
    for (unsigned k = 0; k < sizeof e / sizeof e[0]; ++k) {
        W[e[k][0]][e[k][1]] = e[k][2];
        W[e[k][1]][e[k][0]] = e[k][2];
    }
}

static void Row(const char *tag, const int *dist, const int *S) {
    printf("  %-9s", tag);
    for (int i = 0; i < NV; ++i) {
        if (dist[i] == INF) printf("  %6s", "INF");
        else                printf("  %6d", dist[i]);
    }
    printf("   S={");
    for (int i = 0; i < NV; ++i) if (S[i]) printf("v%d ", i + 1);
    printf("}\n");
}

void Dijkstra(int v0, int *dist, int *path, int *S, int trace) {
    for (int i = 0; i < NV; ++i) {
        dist[i] = W[v0][i];
        path[i] = (dist[i] == INF) ? -1 : v0;
        S[i] = 0;
    }
    dist[v0] = 0; S[v0] = 1; path[v0] = -1;   /* without this the walk never ends */
    if (trace) Row("init", dist, S);

    for (int round = 1; round < NV; ++round) {
        int best = -1, bestd = INF;
        for (int i = 0; i < NV; ++i)
            if (!S[i] && dist[i] < bestd) { bestd = dist[i]; best = i; }
        if (best < 0) break;                    /* nothing reachable left */
        S[best] = 1;
        for (int i = 0; i < NV; ++i) {
            if (S[i] || W[best][i] == INF) continue;
            int cand = dist[best] + W[best][i];
            if (cand < dist[i]) { dist[i] = cand; path[i] = best; }
        }
        if (trace) {
            char tag[16];
            snprintf(tag, sizeof tag, "add v%d", best + 1);
            Row(tag, dist, S);
        }
    }
}

static void ShowPath(int dst, const int *path, const int *dist) {
    if (dist[dst] == INF) { printf("  v1 -> v%d: unreachable\n", dst + 1); return; }
    int stack[NV], top = 0, p = dst;
    while (p != -1 && top < NV) { stack[top++] = p; p = path[p]; }
    printf("  v1 -> v%d: ", dst + 1);
    while (top) {
        int v = stack[--top];
        printf("v%d", v + 1);
        if (top) printf(" -> ");
    }
    printf("\n");
}

int main(void) {
    int dist[NV], path[NV], S[NV];
    Build();

    printf("=== Dijkstra from v1, trace every round ===\n");
    Dijkstra(0, dist, path, S, 1);

    printf("\n=== shortest paths ===\n");
    for (int i = 1; i < NV; ++i) ShowPath(i, path, dist);

    printf("\n=== check by hand ===\n");
    printf("  v1-v4: direct 7, or v1-v2-v3-v4 = 10+1+4 = 15   -> got %d\n", dist[3]);
    printf("  v1-v3: v1-v5-v2-v3 = 5+2+1 = 8, or v1-v2-v3 = 11 -> got %d\n", dist[2]);
    return 0;
}
