#include <stdio.h>
/* 6.5 树与等价问题：并查集 + 加权规则 + 路径压缩 */
#define N 12
static int parent[N], size_[N];
static long g_step = 0, g_step_pc = 0;
void uf_init(int n) { int i; for (i = 0; i < n; i++) { parent[i] = -1; size_[i] = 1; } }
/* 加权规则：小树并到大树下面（根存 -size，省掉 size 数组也能做，这里保留两份便于看） */
void uf_union(int a, int b) {
    int ra = a, rb = b;
    while (parent[ra] >= 0) ra = parent[ra];
    while (parent[rb] >= 0) rb = parent[rb];
    if (ra == rb) return;
    if (size_[ra] < size_[rb]) { int t = ra; ra = rb; rb = t; }
    parent[rb] = ra;                 /* rb 挂到 ra 下 */
    size_[ra] += size_[rb];
    parent[ra] = -size_[ra];         /* 根里存负的结点数 */
}
int uf_find(int x) {
    int r = x;
    while (parent[r] >= 0) { r = parent[r]; g_step++; }
    return r;
}
int uf_find_pc(int x) {
    int r = x, t;
    while (parent[r] >= 0) { r = parent[r]; g_step_pc++; }
    while (x != r) { t = parent[x]; parent[x] = r; x = t; }  /* 路径压缩 */
    return r;
}
int main(void) {
    int i, r;
    uf_init(N);
    printf("等价对：(0,1)(2,3)(4,5)(6,7)(0,2)(4,6)(0,4)\n");
    uf_union(0,1); uf_union(2,3); uf_union(4,5); uf_union(6,7);
    uf_union(0,2); uf_union(4,6);
    printf("并到一半时各结点所在树的根：");
    for (i = 0; i < 8; i++) { g_step = 0; r = uf_find(i); printf("%d→%d ", i, r); }
    uf_union(0,4);
    printf("\n\n最后并完，根的 parent 值（负数表示这是根，绝对值是结点数）：\n  ");
    for (i = 0; i < N; i++) printf("%3d", parent[i]);
    printf("\n\n查找 0..7 的根，累计上溯次数：\n");
    g_step = 0;
    for (i = 0; i < 8; i++) { r = uf_find(i); printf("  find(%d)=%d\n", i, r); }
    printf("加权规则后总上溯 %ld 次\n", g_step);
    g_step_pc = 0;
    for (i = 0; i < 8; i++) uf_find_pc(i);
    g_step_pc = 0;
    for (i = 0; i < 8; i++) uf_find_pc(i);   /* 第二遍走压缩后的路径 */
    printf("路径压缩后再查一遍，总上溯 %ld 次\n", g_step_pc);
    printf("\n9、10、11 没参与任何等价对，各自成集：find(9)=%d find(10)=%d find(11)=%d\n",
           uf_find_pc(9), uf_find_pc(10), uf_find_pc(11));
    return 0;
}
