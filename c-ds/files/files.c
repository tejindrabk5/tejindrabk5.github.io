#include <stdio.h>
#include <string.h>
/* 12.1 文件：顺序文件、索引顺序文件（稀疏索引 + 折半）、倒排文件 */
typedef struct { int id; char name[12]; char dept[8]; } Rec;
static Rec r[] = {
    {101, "gao",  "sale"}, {103, "qian", "tech"}, {105, "sun",  "sale"},
    {107, "li",   "hr"},   {109, "zhou", "tech"}, {111, "wu",   "sale"},
    {113, "zheng","hr"},   {115, "wang", "tech"},
};
#define NR (int)(sizeof r / sizeof r[0])
/* 稀疏索引：每 2 个记录取一个索引项 */
typedef struct { int key; int blk; } Idx;
static Idx idx[8];
static int nidx;
static void build_index(void) {
    int i; nidx = 0;
    for (i = 0; i < NR; i += 2) { idx[nidx].key = r[i].id; idx[nidx].blk = i; nidx++; }
}
static int search_index(int key, int *cmp) {
    int lo = 0, hi = nidx - 1, mid, i;
    *cmp = 0;
    while (lo <= hi) {                            /* 先在索引上折半 */
        mid = (lo + hi) / 2; (*cmp)++;
        if (idx[mid].key == key) break;
        if (idx[mid].key > key) hi = mid - 1; else lo = mid + 1;
    }
    if (lo > hi) mid = hi < 0 ? 0 : hi;           /* 落在哪个块 */
    for (i = idx[mid].blk; i < idx[mid].blk + 2 && i < NR; i++) {
        (*cmp)++;
        if (r[i].id == key) return i;
    }
    return -1;
}
/* 倒排文件：部门 → 记录号表 */
typedef struct { char dept[8]; int list[8]; int n; } Inv;
static Inv inv[4];
static int ninv;
static void build_inverted(void) {
    int i, j; ninv = 0;
    for (i = 0; i < NR; i++) {
        for (j = 0; j < ninv; j++) if (!strcmp(inv[j].dept, r[i].dept)) break;
        if (j == ninv) { strcpy(inv[j].dept, r[i].dept); inv[j].n = 0; ninv++; }
        inv[j].list[inv[j].n++] = i;
    }
}
static void query(const char *d) {
    int i, j;
    for (i = 0; i < ninv; i++) if (!strcmp(inv[i].dept, d)) {
        printf("  查“%s”：", d);
        for (j = 0; j < inv[i].n; j++) printf(" %d", r[inv[i].list[j]].id);
        printf("（%d 条）\n", inv[i].n);
        return;
    }
    printf("  查“%s”：无\n", d);
}
int main(void) {
    int i, cmp, p;
    printf("顺序文件（按学号递增存放）：\n");
    for (i = 0; i < NR; i++) printf("  第%d块  %3d %-6s %s\n", i, r[i].id, r[i].name, r[i].dept);
    build_index();
    printf("\n稀疏索引（每 2 条一个索引项）：\n");
    for (i = 0; i < nidx; i++) printf("  key=%3d → 块 %d\n", idx[i].key, idx[i].blk);
    printf("\n按学号查找：\n");
    int qs[] = {105, 101, 115, 110};
    for (i = 0; i < 4; i++) {
        p = search_index(qs[i], &cmp);
        if (p >= 0) printf("  查 %3d：命中第%d块 %s，比较 %d 次\n", qs[i], p, r[p].name, cmp);
        else printf("  查 %3d：没找到，比较 %d 次（顺序查找平均要 %d 次）\n", qs[i], cmp, NR / 2);
    }
    build_inverted();
    printf("\n倒排文件（部门 → 记录号）：\n");
    for (i = 0; i < ninv; i++) {
        int j; printf("  %-5s:", inv[i].dept);
        for (j = 0; j < inv[i].n; j++) printf(" %d", inv[i].list[j]);
        printf("\n");
    }
    printf("\n倒排表上做查询：\n");
    query("sale"); query("tech"); query("hr"); query("fin");
    printf("\n结论：顺序文件只能从头扫；索引顺序文件先用索引缩小范围；\n");
    printf("      倒排文件把“按属性查”变成了“查一张表”，代价是属性一多，倒排表就膨胀。\n");
    return 0;
}
