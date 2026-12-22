#include <stdio.h>
#include <stdlib.h>
#include <time.h>
/* 10.7 各种内部排序方法的比较：同一批 20000 个随机数，七个算法各跑一次 */
#define N 20000
static long g_cmp, g_mov;
static int *base;
static void reset(void) { g_cmp = g_mov = 0; }
static int *copy(void) { int *a = malloc(sizeof(int) * N), i; for (i = 0; i < N; i++) a[i] = base[i]; return a; }
static void ins(int a[], int n) {
    int i, j, t;
    for (i = 1; i < n; i++) { t = a[i];
        for (j = i - 1; j >= 0 && (g_cmp++, a[j] > t); j--) { a[j + 1] = a[j]; g_mov++; }
        a[j + 1] = t; g_mov++; }
}
static void shl(int a[], int n) {
    int gap, i, j, t;
    for (gap = n / 2; gap > 0; gap /= 2)
        for (i = gap; i < n; i++) { t = a[i];
            for (j = i - gap; j >= 0 && (g_cmp++, a[j] > t); j -= gap) { a[j + gap] = a[j]; g_mov++; }
            a[j + gap] = t; g_mov++; }
}
static void bub(int a[], int n) {
    int i, j, t;
    for (i = 0; i < n - 1; i++)
        for (j = 0; j < n - 1 - i; j++)
            if (g_cmp++, a[j] > a[j + 1]) { t = a[j]; a[j] = a[j + 1]; a[j + 1] = t; g_mov += 3; }
}
static int part(int a[], int lo, int hi) {
    int p = a[lo];
    while (lo < hi) {
        while (lo < hi && (g_cmp++, a[hi] >= p)) hi--;
        if (lo < hi) { a[lo] = a[hi]; g_mov++; }
        while (lo < hi && (g_cmp++, a[lo] <= p)) lo++;
        if (lo < hi) { a[hi] = a[lo]; g_mov++; }
    }
    a[lo] = p;
    return lo;
}
static void qs(int a[], int lo, int hi) { if (lo < hi) { int p = part(a, lo, hi); qs(a, lo, p - 1); qs(a, p + 1, hi); } }
static void sel(int a[], int n) {
    int i, j, k, t;
    for (i = 0; i < n - 1; i++) { k = i;
        for (j = i + 1; j < n; j++) if (g_cmp++, a[j] < a[k]) k = j;
        if (k != i) { t = a[i]; a[i] = a[k]; a[k] = t; g_mov += 3; } }
}
static void heapify(int a[], int s, int m) {
    int t = a[s], j;
    for (j = 2 * s + 1; j <= m; j = 2 * j + 1) {
        if (j < m && (g_cmp++, a[j] < a[j + 1])) j++;
        if (g_cmp++, t >= a[j]) break;
        a[s] = a[j]; g_mov++; s = j;
    }
    a[s] = t; g_mov++;
}
static void hps(int a[], int n) {
    int i, t;
    for (i = n / 2 - 1; i >= 0; i--) heapify(a, i, n - 1);
    for (i = n - 1; i > 0; i--) { t = a[0]; a[0] = a[i]; a[i] = t; g_mov += 3; heapify(a, 0, i - 1); }
}
static int *aux;
static void mg(int a[], int lo, int hi) {
    int mid, i, j, k;
    if (lo >= hi) return;
    mid = (lo + hi) / 2; mg(a, lo, mid); mg(a, mid + 1, hi);
    i = lo; j = mid + 1; k = lo;
    while (i <= mid && j <= hi) { g_cmp++; aux[k++] = (a[i] <= a[j]) ? a[i++] : a[j++]; g_mov++; }
    while (i <= mid) { aux[k++] = a[i++]; g_mov++; }
    while (j <= hi) { aux[k++] = a[j++]; g_mov++; }
    for (i = lo; i <= hi; i++) { a[i] = aux[i]; g_mov++; }
}
static void qs_wrap(int a[], int n) { qs(a, 0, n - 1); }
static void mg_wrap(int a[], int n) { mg(a, 0, n - 1); }
static void run(const char *name, void (*f)(int *, int), int useRange) {
    int *a = copy(); clock_t c0; double ms;
    reset(); c0 = clock();
    if (useRange) qs(a, 0, N - 1); else f(a, N);
    ms = (double)(clock() - c0) * 1000 / CLOCKS_PER_SEC;
    printf("%-10s %8.1f ms %12ld %12ld\n", name, ms, g_cmp, g_mov);
    free(a);
}
int main(void) {
    int i;
    base = malloc(sizeof(int) * N); aux = malloc(sizeof(int) * N);
    srand(20261207);
    for (i = 0; i < N; i++) base[i] = rand() % 100000;
    printf("N = %d，随机数范围 0..99999\n\n", N);
    printf("%-10s %10s %12s %12s\n", "算法", "耗时", "比较", "移动");
    run("直接插入", ins, 0);
    run("希尔", shl, 0);
    run("冒泡", bub, 0);
    run("快速", qs_wrap, 1);
    run("简单选择", sel, 0);
    run("堆排序", hps, 0);
    run("归并", mg_wrap, 0);
    printf("\n比较次数 / N 的比值（看量级）：\n");
    printf("  冒泡 ≈ N²/2 = %.0f，插入 ≈ N²/4 = %.0f，快排 ≈ N·log2N = %.0f\n",
           (double)N * N / 2, (double)N * N / 4, (double)N * 14.29);
    return 0;
}
