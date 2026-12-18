#include <stdio.h>
#include <string.h>
#include <stdlib.h>
/* 9.3 哈希表：除留余数 + 线性探测 / 链地址，ASL 实测 */
#define P 13          /* 表长取质数，冲突少 */
#define N 11          /* 关键字个数，装填因子 11/13 ≈ 0.85，故意造得偏满 */
static int keys[N] = {19, 14, 23, 1, 68, 20, 84, 27, 55, 11, 10};
static int probe_tot;
static int tab[P];               /* 线性探测：-1 空 */
typedef struct Node { int key; struct Node *next; } Node;
static Node *chain[P];
int main(void) {
    int i, h, ok = 0, fail = 0;
    memset(tab, -1, sizeof tab);
    printf("关键字：");
    for (i = 0; i < N; i++) printf(" %d", keys[i]);
    printf("\nH(key) = key %% %d，装填因子 α = %d/%d = %.2f\n\n", P, N, P, (double)N / P);
    /* ---- 线性探测 ---- */
    printf("线性探测插入过程：\n");
    for (i = 0; i < N; i++) {
        int probes = 1;
        h = keys[i] % P;
        while (tab[h] != -1) { h = (h + 1) % P; probes++; }
        tab[h] = keys[i];
        printf("  %2d → H=%2d 探测 %d 次，落在 %2d\n", keys[i], keys[i] % P, probes, h);
        probe_tot += probes;
    }
    printf("  插入总探测 %d 次\n\n", probe_tot);
    /* ---- 查找：成功与失败 ---- */
    for (i = 0; i < N; i++) {
        int c = 1; h = keys[i] % P;
        while (tab[h] != keys[i]) { h = (h + 1) % P; c++; }
        ok += c;
    }
    for (i = 0; i < P; i++) {           /* 失败：从每个地址出发找到空位 */
        int c = 1; h = i;
        while (tab[h] != -1) { h = (h + 1) % P; c++; }
        fail += c;
    }
    printf("线性探测：成功 ASL = %.2f，失败 ASL = %.2f\n", (double)ok / N, (double)fail / P);
    /* ---- 链地址法 ---- */
    for (i = 0; i < N; i++) {
        Node *p = malloc(sizeof(Node)); p->key = keys[i];
        h = keys[i] % P; p->next = chain[h]; chain[h] = p;
    }
    printf("\n链地址法结构（同义词用链表挂）：\n");
    for (i = 0; i < P; i++) if (chain[i]) {
        Node *p; printf("  [%2d]:", i);
        for (p = chain[i]; p; p = p->next) printf(" %d", p->key);
        printf("\n");
    }
    {   int coll = 0; Node *p;
        for (i = 0; i < P; i++) { int c = 0; for (p = chain[i]; p; p = p->next) c++; if (c > 1) coll += c - 1; }
        printf("  冲突的关键字 %d 个（%d 个关键字落在 %d 个槽里）\n", coll, N, P);
    }
    return 0;
}
