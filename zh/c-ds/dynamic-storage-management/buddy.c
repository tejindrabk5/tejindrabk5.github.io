#include <stdio.h>
/* 8.3/8.4 动态存储管理：伙伴系统的分配、回收与合并 */
#define UNITS 64                 /* 整个堆 64 个单位，2^6 */
static int used[UNITS];          /* 0 空闲，1 已分配 */
static int pow2(int n) { int s = 1; while (s < n) s <<= 1; return s; }
static void show(void) {
    int i; printf("  |");
    for (i = 0; i < UNITS; i++) printf(used[i] ? "#" : ".");
    printf("|\n");
}
/* 从 [off, off+size) 里找一个 size 对齐的空块 */
static int alloc(int n) {
    int size = pow2(n), off, i, ok;
    for (off = 0; off + size <= UNITS; off += size) {
        ok = 1;
        for (i = 0; i < size; i++) if (used[off + i]) { ok = 0; break; }
        if (!ok) continue;
        for (i = 0; i < size; i++) used[off + i] = 1;
        printf("  申请 %2d 单位 → 向上取整 %2d，落在 [%2d, %2d)\n", n, size, off, off + size);
        return off;
    }
    printf("  申请 %2d 单位失败（没有连续空间）\n", n);
    return -1;
}
/* 回收，并和伙伴反复合并 */
static void release(int off, int size) {
    int i, buddy;
    for (i = 0; i < size; i++) used[off + i] = 0;
    printf("  释放 [%2d, %2d)", off, off + size);
    while (size < UNITS) {
        buddy = off ^ size;                       /* 伙伴地址 = 按位异或 */
        for (i = 0; i < size; i++) if (used[buddy + i]) break;
        if (i < size) break;                       /* 伙伴还在用，不能并 */
        off = off & ~size; size <<= 1;             /* 合并成两倍大的块 */
        printf(" → 与伙伴合并，扩到 %d", size);
    }
    printf("\n");
}
int main(void) {
    int a, b, c, d, e;
    printf("堆大小 %d 单位，. 空闲 # 占用\n初始：\n", UNITS); show();
    printf("\n分配：\n");
    a = alloc(5); show();
    b = alloc(10); show();
    c = alloc(20); show();
    d = alloc(3); show();
    e = alloc(12); show();
    printf("\n此刻再申请 16 单位："); alloc(16); show();
    printf("\n回收 c（20 单位，实际占 32）与 a（5 单位，实际占 8）：\n");
    release(c, 32); show();
    release(a, 8); show();
    printf("\n回收 b（10 单位，实际占 16）：\n");
    release(b, 16); show();
    printf("\n结论：伙伴系统永远只合并“同大小、且地址差正好等于块大小”的两块，\n");
    printf("      所以一次释放可能连锁合并好几层，但绝不会合并出畸形块。\n");
    (void)e; (void)d;
    return 0;
}
