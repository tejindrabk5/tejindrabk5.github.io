#include <stdio.h>
/* 12.3 ISAM：主索引（稀疏）→ 索引集 → 数据块 → 溢出区 */
#define BLK 3                 /* 每块 3 条记录 */
#define NBLK 3                /* 3 个数据块 = 9 条主区记录 */
#define NOVF 6                /* 溢出区 6 条 */
typedef struct { int key; char name[8]; } Rec;
static Rec data[NBLK][BLK];   /* 数据块 */
static int cnt[NBLK];         /* 每块有效条数 */
static Rec ovf[NOVF]; static int novf;
static int blkmax[NBLK];      /* 索引集：每块的最大关键字 */
static void build(void) {
    int i, j, k = 101;
    for (i = 0; i < NBLK; i++) {
        cnt[i] = BLK;
        for (j = 0; j < BLK; j++) {
            data[i][j].key = k;
            data[i][j].name[0] = (char)('A' + i * BLK + j); data[i][j].name[1] = 0;
            k += 2;
        }
        blkmax[i] = data[i][BLK - 1].key;
    }
}
/* 查：先折半找块，再块内顺序，最后扫溢出区 */
static int search(int key, int *blocks) {
    int lo = 0, hi = NBLK - 1, mid = 0, i;
    *blocks = 0;
    while (lo <= hi) {                            /* 主索引/索引集折半 */
        mid = (lo + hi) / 2; (*blocks)++;
        if (blkmax[mid] == key) break;
        if (blkmax[mid] > key) hi = mid - 1; else lo = mid + 1;
    }
    if (lo > hi) mid = (lo >= NBLK) ? NBLK - 1 : lo;   /* 第一个 max>=key 的块 */
    for (i = 0; i < cnt[mid]; i++) { (*blocks)++; if (data[mid][i].key == key) return mid * 10 + i; }
    for (i = 0; i < novf; i++) { (*blocks)++; if (ovf[i].key == key) return 100 + i; }
    return -1;
}
/* 插：块里还有空位就插块内（保持块内有序），否则进溢出区 */
static int insert(int key, const char *nm) {
    int lo = 0, hi = NBLK - 1, mid = 0, i;
    while (lo <= hi) { mid = (lo + hi) / 2; if (blkmax[mid] >= key) hi = mid - 1; else lo = mid + 1; }
    mid = (lo >= NBLK) ? NBLK - 1 : lo;           /* 第一个 blkmax >= key 的块 */
    if (cnt[mid] < BLK) {
        for (i = cnt[mid]; i > 0 && data[mid][i - 1].key > key; i--) data[mid][i] = data[mid][i - 1];
        data[mid][i].key = key; snprintf(data[mid][i].name, 8, "%s", nm); cnt[mid]++;
        if (key > blkmax[mid]) blkmax[mid] = key;
        printf("  插入 %3d(%s) → 数据块 %d 的位置 %d\n", key, nm, mid, i);
        return 1;
    }
    if (novf >= NOVF) { printf("  插入 %3d → 溢出区满了，失败\n", key); return 0; }
    ovf[novf].key = key; snprintf(ovf[novf].name, 8, "%s", nm); novf++;
    printf("  插入 %3d(%s) → 块 %d 已满，进溢出区第 %d 条\n", key, nm, mid, novf - 1);
    return 1;
}
static void dump(void) {
    int i, j;
    printf("  数据块:\n");
    for (i = 0; i < NBLK; i++) {
        printf("    块%d(max=%3d):", i, blkmax[i]);
        for (j = 0; j < cnt[i]; j++) printf(" %d(%s)", data[i][j].key, data[i][j].name);
        printf("\n");
    }
    printf("  溢出区:");
    for (i = 0; i < novf; i++) printf(" %d(%s)", ovf[i].key, ovf[i].name);
    if (!novf) printf(" 空");
    printf("\n");
}
int main(void) {
    int keys[] = {103, 101, 115, 112, 900};
    int i, pos, blocks;
    build();
    printf("建好的 ISAM（每块 %d 条，3 个块）：\n", BLK);
    dump();
    printf("\n查找：\n");
    for (i = 0; i < 5; i++) {
        pos = search(keys[i], &blocks);
        if (pos >= 0) printf("  查 %3d：访问 %d 个记录位，命中 %s\n", keys[i], blocks,
                             pos >= 100 ? ovf[pos - 100].name : data[pos / 10][pos % 10].name);
        else printf("  查 %3d：访问 %d 个记录位，没有\n", keys[i], blocks);
    }
    printf("\n再插三条（块全满，只能进溢出区）：\n");
    insert(104, "X"); insert(108, "Y"); insert(120, "Z");
    dump();
    printf("\n查刚插进溢出区的 108：\n");
    pos = search(108, &blocks);
    printf("  查 108：访问 %d 个记录位，命中 %s（先扫完块 1 的 3 条，再扫溢出区）\n",
           blocks, pos >= 0 ? ovf[pos - 100].name : "无");
    printf("\nISAM 的三层：主索引（稀疏，只留每块的第一个）/ 索引集（每块最大键）/ 数据块。\n");
    printf("溢出区是它的软肋：插得越多，溢出链越长，查找退化成“块内扫完再扫溢出”。\n");
    printf("B+ 树把“溢出”变成了“分裂”，所以才是今天数据库的选择。\n");
    return 0;
}
