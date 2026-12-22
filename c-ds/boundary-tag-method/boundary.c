#include <stdio.h>
/* 8.3 边界标识法：块头块尾都存 size，回收时靠“脚”往回找上一块 */
#define HEAP 40
#define FREE 0
#define USED 1
static int mem[HEAP];       /* 用 int 数组当堆：头占 2 格（tag,size），脚占 1 格 */
static int nalloc, nfree, nmerge;
/* 打印整个堆：块区间 + 一条 40 格的字符带 */
static void dump(void) {
    int off = 0, p;
    printf("  块:");
    while (off < HEAP) {
        int tag = mem[off], size = mem[off + 1];
        if (size <= 0 || off + size > HEAP) { printf(" <坏块>"); break; }
        printf(" [%d,%d)%c", off, off + size, tag == FREE ? '.' : '#');
        off += size;
    }
    printf("\n  带:");
    for (p = 0; p < HEAP; p++) {
        int o = 0, c = 0;
        while (o < HEAP) {
            int size = mem[o + 1];
            if (size <= 0) { c = '?'; break; }
            if (p >= o && p < o + size) { c = mem[o] == FREE ? '.' : '#'; break; }
            o += size;
        }
        putchar(c);
    }
    printf("\n");
}
/* 首次适配：从头扫，第一个放得下的空闲块就切 */
static int alloc(int need) {
    int off = 0;
    while (off < HEAP) {
        int tag = mem[off], size = mem[off + 1];
        if (tag == FREE && size >= need) {
            int rest = size - need;
            if (rest >= 2) {                        /* 剩下的够一块才切，否则整块给出 */
                mem[off + need] = FREE;
                mem[off + need + 1] = rest;
                mem[off + need + rest - 1] = rest;
                mem[off + 1] = need;
                mem[off + need - 1] = need;
            }
            mem[off] = USED;
            nalloc++;
            if (rest >= 2) printf("  分配 %2d → [%d,%d)，切下 %d 留给后面\n", need, off, off + need, rest);
            else printf("  分配 %2d → [%d,%d) 整块给出，内部碎片 %d\n", need, off, off + size, rest);
            return off;
        }
        off += size;
    }
    printf("  分配 %2d → 失败\n", need);
    return -1;
}
/* 回收：先并后邻，再靠“脚”找到前邻并 */
static void release(int off) {
    int size = mem[off + 1], prev, orig = off, origsize = size, total = size, merged = 0;
    mem[off] = FREE;
    if (off + size < HEAP && mem[off + size] == FREE) {
        total += mem[off + size + 1];
        merged++;
    }
    if (off > 0) {                                  /* 脚在 off-1，存的就是前一块的 size */
        prev = mem[off - 1];
        if (mem[off - prev] == FREE) {
            total += prev;
            off -= prev;
            merged++;
        }
    }
    mem[off] = FREE;
    mem[off + 1] = total;
    mem[off + total - 1] = total;
    nfree++; nmerge += merged;
    printf("  回收 [%d,%d) → 合并 %d 次，变成 [%d,%d)，共 %d 单位\n",
           orig, orig + origsize, merged, off, off + total, total);
}
int main(void) {
    int a, b, c, d;
    mem[0] = FREE; mem[1] = HEAP; mem[HEAP - 1] = HEAP;
    printf("初始堆 %d 单位（头 2 格 + 脚 1 格）\n", HEAP);
    dump();
    printf("\n四次分配，每次都切开第一块够大的空闲块：\n");
    a = alloc(8);  dump();
    b = alloc(6);  dump();
    c = alloc(9);  dump();
    d = alloc(7);  dump();
    printf("\n注意空闲块只剩 [30,40) 一块，但总空闲 10 单位散不成 12 的请求——这就是外部碎片。\n");
    printf("\n回收（b 夹在两块占用中间，先只还自己）：\n");
    release(b); dump();
    printf("\n回收 d（后邻是空闲的 [30,40)，能并）：\n");
    release(d); dump();
    printf("\n回收 c（前后都是空闲，两边一起并）：\n");
    release(c); dump();
    printf("\n回收 a（和 [8,40) 并成整块）：\n");
    release(a); dump();
    printf("\n统计：分配 %d 次、回收 %d 次、合并 %d 次\n", nalloc, nfree, nmerge);
    printf("\n块尾那个 size 就是回收时的“路标”：只拿到块的起点，靠 off-1 处的脚才能知道\n");
    printf("上一块有多长、从哪开始。没有脚，每次回收都得从堆头扫一遍。\n");
    return 0;
}
