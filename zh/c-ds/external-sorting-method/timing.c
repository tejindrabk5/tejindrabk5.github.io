#include <stdio.h>
#include <stdlib.h>
#include <time.h>
/* 11.1 外部排序的时间构成：生成初始段 vs k 路归并，k 取 2 和 8 各跑一遍 */
#define N 100000
#define M 1000
#define BUFSZ 500
#define KMAX 16
static long io_r, io_w;
static double now_ms(void) { return (double)clock() * 1000.0 / CLOCKS_PER_SEC; }
static int cmpi(const void *a, const void *b) {
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}
typedef struct { FILE *f; int buf[BUFSZ]; int n, i; } Src;
static int src_next(Src *s, int *out) {
    if (s->i >= s->n) {                       /* 窗口空了，整块补一次 */
        s->n = (int)fread(s->buf, sizeof(int), BUFSZ, s->f);
        s->i = 0; io_r += s->n;
        if (s->n <= 0) return 0;
    }
    *out = s->buf[s->i++];
    return 1;
}
static void gen(const char *fn) {
    FILE *f = fopen(fn, "wb"); int i, v; unsigned s = 7411;
    for (i = 0; i < N; i++) { s = s * 1103515245u + 12345u; v = (int)((s >> 8) % 1000000u); fwrite(&v, sizeof(int), 1, f); }
    fclose(f);
}
static int make_runs(void) {
    FILE *in = fopen("in.dat", "rb"), *out; int *buf = malloc(sizeof(int) * M), n, r = 0;
    char fn[32];
    while ((n = (int)fread(buf, sizeof(int), M, in)) > 0) {
        qsort(buf, n, sizeof(int), cmpi);
        sprintf(fn, "seg%03d.dat", r); out = fopen(fn, "wb");
        fwrite(buf, sizeof(int), (size_t)n, out); io_w += n;
        fclose(out); io_r += n; r++;
    }
    fclose(in); free(buf);
    return r;
}
/* k 路归并：k 个 Src 各拿一个头，选最小的写出去，再从那个源补一条；输出也攒块 */
static void merge_k(char *const names[], int k, const char *outname) {
    Src src[KMAX];
    FILE *o = fopen(outname, "wb");
    int h[KMAX], alive[KMAX], ob[BUFSZ], on = 0, i, best;
    for (i = 0; i < k; i++) { src[i].f = fopen(names[i], "rb"); src[i].n = src[i].i = 0; }
    for (i = 0; i < k; i++) alive[i] = src_next(&src[i], &h[i]);
    for (;;) {
        best = -1;
        for (i = 0; i < k; i++) if (alive[i] && (best < 0 || h[i] < h[best])) best = i;
        if (best < 0) break;
        ob[on++] = h[best];
        if (on == BUFSZ) { fwrite(ob, sizeof(int), (size_t)on, o); io_w += on; on = 0; }
        alive[best] = src_next(&src[best], &h[best]);
    }
    if (on) { fwrite(ob, sizeof(int), (size_t)on, o); io_w += on; }
    for (i = 0; i < k; i++) fclose(src[i].f);
    fclose(o);
}
static int full_merge(int nseg, int k) {
    int pass = 0, i;
    char names[400][32], next[400][32];
    for (i = 0; i < nseg; i++) sprintf(names[i], "seg%03d.dat", i);
    while (nseg > 1) {
        int groups = (nseg + k - 1) / k;
        for (i = 0; i < groups; i++) {
            char *sel[KMAX]; int c = 0, j;
            for (j = i * k; j < (i + 1) * k && j < nseg; j++) sel[c++] = names[j];
            sprintf(next[i], "pass%d_%02d.dat", pass, i);
            merge_k(sel, c, next[i]);
            for (j = i * k; j < (i + 1) * k && j < nseg; j++) remove(names[j]);
        }
        nseg = groups;
        for (i = 0; i < nseg; i++) sprintf(names[i], "%s", next[i]);
        pass++;
    }
    return pass;
}
int main(void) {
    double t0, t1, t2, t3, t4;
    int nseg, p2, p8;
    gen("in.dat");
    t0 = now_ms(); nseg = make_runs(); t1 = now_ms();
    printf("N = %d 条，内存 %d 条 → %d 个初始段\n", N, M, nseg);
    printf("第 1 步  读 + 内部 qsort + 写回：%6.1f ms（I/O %ld 条）\n", t1 - t0, io_r + io_w);
    io_r = io_w = 0;
    t2 = now_ms(); p2 = full_merge(nseg, 2); t3 = now_ms();
    printf("第 2 步  2 路归并（%d 趟）：      %6.1f ms（I/O %ld 条）\n", p2, t3 - t2, io_r + io_w);
    gen("in.dat"); io_r = io_w = 0; nseg = make_runs();
    io_r = io_w = 0;
    t4 = now_ms(); p8 = full_merge(nseg, 8);
    printf("第 3 步  8 路归并（%d 趟）：      %6.1f ms（I/O %ld 条）\n", p8, now_ms() - t4, io_r + io_w);
    printf("\n时间构成（以 2 路那条链路为分母）：\n");
    printf("  生成初始段（内部排序为主） %.0f%%\n", 100 * (t1 - t0) / ((t1 - t0) + (t3 - t2)));
    printf("  归并阶段（外存读写为主）   %.0f%%\n", 100 * (t3 - t2) / ((t1 - t0) + (t3 - t2)));
    printf("\n2 路 %d 趟 vs 8 路 %d 趟：多路归并把 I/O 砍掉 %.0f%%，\n",
           p2, p8, 100.0 * ((t3 - t2) - (now_ms() - t4)) / (t3 - t2));
    printf("这就是“k 越大越快”的全部理由——不是比较次数变了，是趟数变了。\n");
    remove("in.dat"); remove("seg000.dat");
    return 0;
}
