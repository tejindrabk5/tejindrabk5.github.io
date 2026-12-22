#include <stdio.h>
#include <string.h>
/* 12.5 多重表文件 + 12.6 杂凑文件：两种“按非主键快速找”的组织方式 */
#define NR 9
#define NBUCKET 5
#define BUCKETSZ 2
typedef struct { int id; char dept[8]; int next; } Rec;   /* next 指向同系的下一条 */
static Rec r[NR];
static int head[4];                                      /* 系别表头 */
static char depts[4][8] = {"sale", "tech", "hr", "fin"};
/* ---------- 多重表 ---------- */
static void build_multi(void) {
    int i, d;
    int ids[NR] = {101, 102, 103, 104, 105, 106, 107, 108, 109};
    int ds[NR] = {0, 1, 0, 2, 1, 0, 3, 1, 2};            /* 0 sale 1 tech 2 hr 3 fin */
    for (d = 0; d < 4; d++) head[d] = -1;
    for (i = 0; i < NR; i++) {
        r[i].id = ids[i];
        snprintf(r[i].dept, 8, "%s", depts[ds[i]]);
        r[i].next = head[ds[i]];                          /* 头插：新记录指向上一条同系记录 */
        head[ds[i]] = i;
    }
}
static void query_multi(const char *d, int *hits, int *steps) {
    int i, p = -1;
    for (i = 0; i < 4; i++) if (!strcmp(depts[i], d)) p = i;
    *hits = 0; *steps = 0;
    if (p < 0) return;
    for (i = head[p]; i >= 0; i = r[i].next) { (*steps)++; (*hits)++; }
}
/* ---------- 杂凑文件 ---------- */
typedef struct { int key; int used; int next; } Slot;    /* next：桶满后的溢出链 */
static Slot b[NBUCKET][BUCKETSZ];
static Slot ovf[NR]; static int novf;
static int h(int k) { return k % NBUCKET; }
static void build_hash(void) {
    int i, k;
    int keys[12] = {12, 25, 37, 41, 52, 63, 74, 85, 96, 107, 118, 129};
    for (i = 0; i < NBUCKET; i++) { b[i][0].used = b[i][1].used = 0; b[i][0].next = b[i][1].next = -1; }
    novf = 0;
    for (k = 0; k < 12; k++) {
        int x = keys[k], bk = h(x), slot = -1, j;
        for (j = 0; j < BUCKETSZ; j++) if (!b[bk][j].used) { slot = j; break; }
        if (slot >= 0) { b[bk][slot].key = x; b[bk][slot].used = 1; }
        else {                                     /* 桶满：挂到该桶的溢出链 */
            int t = novf;
            ovf[novf].key = x; ovf[novf].next = -1; novf++;
            if (b[bk][BUCKETSZ - 1].next < 0) b[bk][BUCKETSZ - 1].next = t;
            else { int p = b[bk][BUCKETSZ - 1].next; while (ovf[p].next >= 0) p = ovf[p].next; ovf[p].next = t; }
        }
    }
}
static int hash_search(int x, int *cmp) {
    int bk = h(x), j, p;
    *cmp = 0;
    for (j = 0; j < BUCKETSZ; j++) {
        (*cmp)++;
        if (b[bk][j].used && b[bk][j].key == x) return 1;
    }
    for (p = b[bk][BUCKETSZ - 1].next; p >= 0; p = ovf[p].next) {
        (*cmp)++;
        if (ovf[p].key == x) return 1;
    }
    return 0;
}
int main(void) {
    int i, j, hits, steps;
    char *qs[] = {"tech", "sale", "hr", "fin"};
    build_multi();
    printf("多重表：%d 条记录，4 个系，每个记录多一个 next 指向同系的下一条\n", NR);
    for (i = 0; i < NR; i++) printf("  %d %-5s next=%-3d\n", r[i].id, r[i].dept, r[i].next);
    printf("\n按系别查（顺链走）：\n");
    for (i = 0; i < 4; i++) {
        query_multi(qs[i], &hits, &steps);
        printf("  %-5s：%d 条，走 %d 步 ——", qs[i], hits, steps);
        { int p = -1, d;
          for (d = 0; d < 4; d++) if (!strcmp(depts[d], qs[i])) p = d;
          for (j = head[p]; j >= 0; j = r[j].next) printf(" %d", r[j].id);
        }
        printf("\n");
    }
    build_hash();
    printf("\n杂凑文件：12 个关键字，5 个桶、每桶 2 槽，h(k)=k%%%d\n", NBUCKET);
    for (i = 0; i < NBUCKET; i++) {
        printf("  桶%d:", i);
        for (j = 0; j < BUCKETSZ; j++) {
            if (b[i][j].used) printf(" [%d]", b[i][j].key);
            else printf(" [ ]");
        }
        if (b[i][BUCKETSZ - 1].next >= 0) {
            int p; printf(" → 溢出:");
            for (p = b[i][BUCKETSZ - 1].next; p >= 0; p = ovf[p].next) printf(" %d", ovf[p].key);
        }
        printf("\n");
    }
    printf("  溢出区共 %d 条\n", novf);
    printf("\n杂凑查找（比较次数）：\n");
    { int ks[] = {12, 63, 129, 7, 41, 96}; int q;
      for (q = 0; q < 6; q++) { int c, ok = hash_search(ks[q], &c);
        printf("  %3d：%s，比较 %d 次\n", ks[q], ok ? "找到" : "没找到", c); } }
    printf("\n两种结构的分工：\n");
    printf("  多重表 —— 按“属性”查（系别、班级），链的长度 = 该属性的记录数；\n");
    printf("  杂凑文件 —— 按“主键”查，O(1) 定位到桶，桶满才走溢出链；\n");
    printf("  真正的数据库两者都用：B+ 树做索引，倒排/多重表做非主键检索。\n");
    return 0;
}
