#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* 11.2 外部排序：多路平衡归并，数磁盘读写次数 */
#define N 200          /* 待排记录总数 */
#define M 20           /* 内存工作区能放 M 个 */
#define KMAX 64
static long io_r, io_w;
static char name[KMAX][32];
static int rd(FILE *f, int *x) { if (fread(x, sizeof(int), 1, f) == 1) { io_r++; return 1; } return 0; }
static void wr(FILE *f, int x) { fwrite(&x, sizeof(int), 1, f); io_w++; }
static int cmpi(const void *a, const void *b) { int x = *(const int *)a, y = *(const int *)b; return (x > y) - (x < y); }
static void make_input(const char *fn) {
    FILE *f = fopen(fn, "wb"); int i, v;
    srand(11);
    for (i = 0; i < N; i++) { v = rand() % 1000; wr(f, v); }
    fclose(f);
}
/* 第一趟：读 M 个、内部排序、写成一个初始归并段 */
static int make_runs(void) {
    FILE *in = fopen("in.dat", "rb"), *out; int buf[M], n, i, r = 0;
    while ((n = (int)fread(buf, sizeof(int), M, in)) > 0) {
        io_r += n;
        qsort(buf, n, sizeof(int), cmpi);          /* 内存里排好 */
        sprintf(name[r], "run_%02d.dat", r);
        out = fopen(name[r], "wb");
        for (i = 0; i < n; i++) wr(out, buf[i]);
        fclose(out); r++;
    }
    fclose(in);
    printf("  第 1 趟：生成 %d 个初始归并段，每段 %d 个\n", r, M);
    return r;
}
/* 归并 k 个段到 out */
static void merge_k(int k, FILE *out) {
    FILE *f[KMAX]; int h[KMAX], alive[KMAX], i, best, cnt = 0;
    for (i = 0; i < k; i++) { f[i] = fopen(name[i], "rb"); alive[i] = rd(f[i], &h[i]); }
    for (;;) {
        best = -1;
        for (i = 0; i < k; i++) if (alive[i] && (best < 0 || h[i] < h[best])) best = i;
        if (best < 0) break;
        wr(out, h[best]); cnt++;
        alive[best] = rd(f[best], &h[best]);
    }
    for (i = 0; i < k; i++) fclose(f[i]);
    (void)cnt;
}
/* 跑一趟完整的外部排序，返回总 I/O 记录数 */
static void external(int k) {
    static char names[KMAX][32], next[KMAX][32];
    int nr, i, g, j, pass = 1;
    io_r = io_w = 0;
    nr = make_runs();
    for (i = 0; i < nr; i++) strcpy(names[i], name[i]);
    printf("    初始段写完：读 %ld 写 %ld\n", io_r, io_w);
    while (nr > 1) {
        int groups = (nr + k - 1) / k, cnt;
        for (g = 0; g < groups; g++) {
            FILE *out;
            char outn[32];
            cnt = 0;
            for (j = g * k; j < (g + 1) * k && j < nr; j++) strcpy(name[cnt++], names[j]);
            sprintf(outn, "p%d_%d.dat", pass, g);
            out = fopen(outn, "wb");
            merge_k(cnt, out);
            fclose(out);
            for (j = g * k; j < (g + 1) * k && j < nr; j++) remove(names[j]);
            strcpy(next[g], outn);
        }
        nr = groups;
        for (g = 0; g < nr; g++) strcpy(names[g], next[g]);
        printf("    %d 路第 %d 趟后剩 %d 段（累计读 %ld 写 %ld）\n", k, pass, nr, io_r, io_w);
        pass++;
    }
    for (g = 0; g < nr; g++) remove(names[g]);
    printf("    总 I/O：读 %ld + 写 %ld = %ld 条记录，共 %d 趟\n", io_r, io_w, io_r + io_w, pass - 1);
}
int main(void) {
    long t2, t5;
    setvbuf(stdout, NULL, _IONBF, 0);
    make_input("in.dat");
    printf("待排 %d 条，内存只能放 %d 条 → 至少 %d 个初始归并段\n\n", N, M, (N + M - 1) / M);
    printf("【2 路平衡归并】\n"); external(2); t2 = io_r + io_w;
    printf("\n【5 路平衡归并】\n"); external(5); t5 = io_r + io_w;
    printf("\n比较：2 路 %ld 条 I/O，5 路 %ld 条 I/O，少 %.0f%%\n",
           t2, t5, (double)(t2 - t5) * 100 / t2);
    printf("结论：k 越大归并趟数越少（log_k m 趟），但 k 大时 k 个输入缓冲区吃掉内存，\n");
    printf("      所以 k 不能无限大——这就是书上说的“k 与缓冲区个数的权衡”。\n");
    return 0;
}
