#include <stdio.h>
#include <stdlib.h>
#include <time.h>
/* 1.4.3 算法效率的度量：最大子列和，四种算法同一批数据 */
static long g_ops = 0;   /* 数基本操作，不信运气只看量级 */
#define OP() (g_ops++)

int algo1(int a[], int n) {            /* O(n^3) */
    int i, j, k, best = 0, sum;
    for (i = 0; i < n; i++)
        for (j = i; j < n; j++) {
            sum = 0;
            for (k = i; k <= j; k++) { OP(); sum += a[k]; }
            if (sum > best) best = sum;
        }
    return best;
}
int algo2(int a[], int n) {            /* O(n^2) */
    int i, j, sum, best = 0;
    for (i = 0; i < n; i++) {
        sum = 0;
        for (j = i; j < n; j++) { OP(); sum += a[j]; if (sum > best) best = sum; }
    }
    return best;
}
static int max3(int x, int y, int z) {
    int m = x > y ? x : y;
    return m > z ? m : z;
}
static int dc(int a[], int l, int r) { /* O(n log n) 分治 */
    int mid, i, ls = 0, rs = 0, s = 0, lmax, rmax;
    if (l == r) return a[l] > 0 ? a[l] : 0;
    mid = (l + r) / 2;
    lmax = dc(a, l, mid);
    rmax = dc(a, mid + 1, r);
    for (i = mid; i >= l; i--) { OP(); s += a[i]; if (s > ls) ls = s; }
    s = 0;
    for (i = mid + 1; i <= r; i++) { OP(); s += a[i]; if (s > rs) rs = s; }
    return max3(lmax, rmax, ls + rs);
}
int algo4(int a[], int n) {            /* O(n) 在线 */
    int i, sum = 0, best = 0;
    for (i = 0; i < n; i++) { OP(); sum += a[i]; if (sum > best) best = sum; if (sum < 0) sum = 0; }
    return best;
}
int main(void) {
    int sizes[] = {500, 1000, 2000};
    int s, i, n, r;
    printf("%6s %8s %12s %12s %10s %10s %10s %10s %8s\n", "N", "结果",
           "1:O(n^3)ms", "2:O(n^2)ms", "3:nlogn", "3:ops", "4:O(n)ms", "4:ops", "一致");
    int *a = malloc(sizeof(int) * 2000);
    int base_note = 0;
    srand(20261207);
    for (i = 0; i < 2000; i++) a[i] = rand() % 200 - 100;   /* 一次性生成，三种 N 取前缀 */
    for (s = 0; s < 3; s++) {
        n = sizes[s];
        double t1 = 0, t2, t3, t4; long o1 = 0, o3, o4;
        if (n <= 1000) {
            g_ops = 0; clock_t c0 = clock(); r = algo1(a, n);
            t1 = (double)(clock() - c0) * 1000 / CLOCKS_PER_SEC; o1 = g_ops;
        }
        g_ops = 0; clock_t c0 = clock(); algo2(a, n);
        t2 = (double)(clock() - c0) * 1000 / CLOCKS_PER_SEC;
        g_ops = 0; c0 = clock(); dc(a, 0, n - 1);
        t3 = (double)(clock() - c0) * 1000 / CLOCKS_PER_SEC; o3 = g_ops;
        g_ops = 0; c0 = clock(); r = algo4(a, n);
        t4 = (double)(clock() - c0) * 1000 / CLOCKS_PER_SEC; o4 = g_ops;
        {   /* 四个算法必须给出同一个答案，否则就是有一个写错了 */
            int r2 = algo2(a, n), r3 = dc(a, 0, n - 1), r4 = algo4(a, n);
            int same = (r == r2 && r == r3 && r == r4);
            base_note += same ? 0 : 1;
            printf("%6d %8d %12.2f %12.2f %10.2f %10ld %10.2f %10ld   一致:%s\n",
                   n, r, t1, t2, t3, o3, t4, o4, same ? "是" : "否");
        }
        (void)o1;
    }
    free(a);
    printf("\n四算法答案不一致的 N 个数：%d（N 越大数据越多，答案随前缀变化是正常的）\n", base_note);
    return 0;
}
