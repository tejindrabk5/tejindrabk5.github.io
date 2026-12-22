#include <stdio.h>
#include <stdlib.h>
#include <math.h>
/* 9.1 静态查找表：顺序、折半、分块，三种 ASL 用同一批数据实测 */
#define N 1023
static long g_cmp = 0;
typedef struct { int key; } Elem;
/* 顺序查找：带哨兵，省掉 i>=0 的判断（课本 9.1.1 的写法） */
int seq_search(Elem st[], int n, int key) {
    int i; st[0].key = key; g_cmp = 0;
    for (i = n; st[i].key != key; i--) g_cmp++;
    return i;
}
int bin_search(Elem st[], int n, int key) {
    int low = 1, high = n, mid; g_cmp = 0;
    while (low <= high) {
        mid = (low + high) / 2; g_cmp++;
        if (key < st[mid].key) high = mid - 1;
        else if (key > st[mid].key) low = mid + 1;
        else return mid;
    }
    return 0;
}
/* 分块查找：索引表存每块最大关键字，块内顺序找 */
#define BLOCK 32
static int idx_max[N / BLOCK + 1], idx_start[N / BLOCK + 1];
int block_search(Elem st[], int n, int key) {
    int b, i, nb = (n + BLOCK - 1) / BLOCK; g_cmp = 0;
    for (b = 0; b < nb; b++) { g_cmp++; if (key <= idx_max[b]) break; }
    if (b == nb) return 0;
    for (i = idx_start[b]; i < idx_start[b] + BLOCK && i <= n; i++) {
        g_cmp++; if (st[i].key == key) return i;
    }
    return 0;
}
int main(void) {
    Elem st[N + 1]; int i, b, nb, key, r;
    long s1 = 0, s2 = 0, s3 = 0; int hits = 0;
    for (i = 1; i <= N; i++) st[i].key = i * 2;   /* 有序：2,4,6,... */
    nb = (N + BLOCK - 1) / BLOCK;
    for (b = 0; b < nb; b++) {
        int last = (b + 1) * BLOCK > N ? N : (b + 1) * BLOCK;
        idx_start[b] = b * BLOCK + 1;
        idx_max[b] = st[last].key;
    }
    printf("表长 N=%d，有序，块大小 %d，共 %d 块\n", N, BLOCK, nb);
    printf("查找全部 %d 个元素，累计比较次数：\n\n", N);
    for (key = 2; key <= N * 2; key += 2) {
        seq_search(st, N, key);   s1 += g_cmp;
        bin_search(st, N, key);   s2 += g_cmp;
        r = block_search(st, N, key); s3 += g_cmp;
        if (r) hits++;
    }
    printf("%-10s %12s %12s\n", "方法", "总比较", "平均 ASL");
    printf("%-10s %12ld %12.2f\n", "顺序", s1, (double)s1 / N);
    printf("%-10s %12ld %12.2f\n", "折半", s2, (double)s2 / N);
    printf("%-10s %12ld %12.2f\n", "分块", s3, (double)s3 / N);
    printf("\n课本公式：顺序成功 ASL=(n+1)/2=%.1f；折半约 log2(n+1)-1=%.1f\n",
           (N + 1) / 2.0, log2(N + 1) - 1);
    printf("分块成功 ASL 约 (b+1)/2 + (s+1)/2 = %.1f（b=%d 块，s=%d）\n",
           (nb + 1) / 2.0 + (BLOCK + 1) / 2.0, nb, BLOCK);
    printf("命中 %d 次\n", hits);
    return 0;
}
