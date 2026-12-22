#include <stdio.h>
#include <stdlib.h>
/* 11.3 置换-选择排序：一段比内存还长的初始归并段；
   11.4 最佳归并树：段长不等时按哈夫曼建树，I/O 最小 */
#define N 30
#define M 6                       /* 内存工作区 6 个 */
static int a[N] = {51, 62, 2, 8, 19, 33, 4, 15, 21, 70,
                   11, 45, 3, 27, 39, 55, 1, 9, 30, 41,
                   66, 7, 18, 26, 50, 12, 35, 44, 60, 71};
static int heap[M], hn;           /* 小根堆：放“候选输出” */
static int fu[M], fn;             /* 放在“本段插不进去、留给下一段”的 */
static int ip;                    /* 输入指针 */
static int next_input(void) { return ip < N ? a[ip++] : -1; }
static void push(int *h, int *n, int v) {
    int i = (*n)++, p;
    h[i] = v;
    while (i > 0 && h[(p = (i - 1) / 2)] > h[i]) { int t = h[i]; h[i] = h[p]; h[p] = t; i = p; }
}
static int pop(int *h, int *n) {
    int top = h[0], i = 0, last = h[--(*n)];
    if (*n == 0) return top;
    h[0] = last;
    for (;;) {
        int l = 2 * i + 1, r = l + 1, m = i;
        if (l < *n && h[l] < h[m]) m = l;
        if (r < *n && h[r] < h[m]) m = r;
        if (m == i) break;
        { int t = h[i]; h[i] = h[m]; h[m] = t; }
        i = m;
    }
    return top;
}
int main(void) {
    int i, runlen = 0, runs = 0, total = 0;
    ip = 0; hn = fn = 0;
    for (i = 0; i < M; i++) { int v = next_input(); if (v >= 0) push(heap, &hn, v); }
    printf("置换-选择排序（内存 %d 个，共 %d 条记录）：\n", M, N);
    for (;;) {
        int v;
        if (hn == 0) {                                  /* 本段结束 */
            if (runlen > 0) { printf("  段 %d：%d 条\n", ++runs, runlen); total += runlen; }
            runlen = 0;
            if (fn == 0 && ip >= N) break;
            while (fn > 0) push(heap, &hn, pop(fu, &fn));   /* 把留下的提回来 */
            if (hn == 0) break;
            continue;
        }
        v = pop(heap, &hn);
        printf("%s%d", runlen == 0 ? "  " : " ", v);
        runlen++;
        {
            int nx = next_input();
            if (nx < 0) continue;
            if (nx >= v) push(heap, &hn, nx);           /* 能接在本段后面 */
            else push(fu, &fn, nx);                     /* 留给下一段 */
        }
    }
    printf("\n  共 %d 个段，合计 %d 条（朴素“读满就排”会有 %d 个段）\n",
           runs, total, (N + M - 1) / M);
    /* ---- 最佳归并树 ---- */
    {
        int len[] = {9, 7, 5, 4, 3, 2};                /* 六个段长不等的段 */
        int k = 6, w[16], wn = 0, cost = 0, j;
        printf("\n最佳归并树：6 个段，长度 9 7 5 4 3 2，2 路归并\n");
        for (i = 0; i < k; i++) push(w, &wn, len[i]);
        printf("  合并顺序：");
        while (wn > 1) {
            int x = pop(w, &wn), y = pop(w, &wn);
            printf("(%d+%d=%d) ", x, y, x + y);
            cost += x + y; push(w, &wn, x + y);
        }
        printf("\n  总 I/O = %d 条（每次合并都把两段全读写一遍）\n", cost);
        {
            int acc = len[0], seq = 0;
            for (i = 1; i < k; i++) { acc += len[i]; seq += acc; }
            printf("  对比按原顺序从左到右合并（9+7→16, +5→21, +4→25, +3→28, +2→30）：%d 条，多 %.0f%%\n",
                   seq, (double)(seq - cost) * 100 / cost);
        }
        (void)j;
    }
    return 0;
}
