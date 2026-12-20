#include <stdio.h>
/* 10.3 快速排序：枢轴选第一个元素，最坏情况有多坏 */
#define N 12
static long g_cmp, g_swap, g_depth, g_maxdepth;
static void show(const char *tag, int a[], int n) {
    int i; printf("%-10s", tag);
    for (i = 0; i < n; i++) printf(" %3d", a[i]);
    printf("\n");
}
static int partition(int a[], int low, int high) {
    int pivot = a[low];              /* 课本 10.3：取第一个元素作枢轴 */
    while (low < high) {
        while (low < high && (g_cmp++, a[high] >= pivot)) high--;
        a[low] = a[high]; g_swap++;
        while (low < high && (g_cmp++, a[low] <= pivot)) low++;
        a[high] = a[low]; g_swap++;
    }
    a[low] = pivot;
    return low;
}
static void qsort_rec(int a[], int low, int high) {
    int p;
    g_depth++;
    if (g_depth > g_maxdepth) g_maxdepth = g_depth;
    if (low < high) {
        p = partition(a, low, high);
        qsort_rec(a, low, p - 1);
        qsort_rec(a, p + 1, high);
    }
    g_depth--;
}
int main(void) {
    int rnd[N] = {49, 38, 65, 97, 76, 13, 27, 49, 55, 4, 88, 21};
    int asc[N], i;
    for (i = 0; i < N; i++) asc[i] = i + 1;
    printf("随机序列："); for (i = 0; i < N; i++) printf(" %3d", rnd[i]); printf("\n");
    g_cmp = g_swap = g_maxdepth = g_depth = 0;
    qsort_rec(rnd, 0, N - 1);
    show("排完", rnd, N);
    printf("  比较 %ld 次，移动 %ld 次，递归深度最大 %ld\n\n", g_cmp, g_swap, g_maxdepth);
    printf("已升序序列："); for (i = 0; i < N; i++) printf(" %3d", asc[i]); printf("\n");
    g_cmp = g_swap = g_maxdepth = g_depth = 0;
    qsort_rec(asc, 0, N - 1);
    show("排完", asc, N);
    printf("  比较 %ld 次，移动 %ld 次，递归深度最大 %ld\n", g_cmp, g_swap, g_maxdepth);
    printf("\n平均情况 O(n log n) ≈ %d * %.0f = %.0f 次比较；最坏 n(n-1)/2 = %d\n",
           N, 3.6, N * 3.6, N * (N - 1) / 2);
    printf("已排序时比较次数接近最坏值，说明“取第一个元素当枢轴”在有序输入上退化了\n");
    return 0;
}
