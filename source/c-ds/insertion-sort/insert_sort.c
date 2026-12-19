#include <stdio.h>
#include <stdlib.h>
/* 10.2 插入排序：直接插入、折半插入、希尔排序，数比较和移动 */
#define N 12
static long cmp_d, mov_d, cmp_b, mov_b, cmp_s, mov_s;
static void show(const char *tag, int a[], int n) {
    int i; printf("%-6s", tag);
    for (i = 0; i < n; i++) printf(" %3d", a[i]);
    printf("\n");
}
static void direct(int a[], int n) {
    int i, j, t; cmp_d = mov_d = 0;
    for (i = 1; i < n; i++) {
        t = a[i];
        for (j = i - 1; j >= 0 && (cmp_d++, a[j] > t); j--) { a[j + 1] = a[j]; mov_d++; }
        a[j + 1] = t; mov_d++;
    }
}
static void binary(int a[], int n) {
    int i, j, t, lo, hi, mid; cmp_b = mov_b = 0;
    for (i = 1; i < n; i++) {
        t = a[i];
        lo = 0; hi = i - 1;
        while (lo <= hi) {                       /* 折半找插入位置：比较次数降下来 */
            mid = (lo + hi) / 2; cmp_b++;
            if (a[mid] > t) hi = mid - 1; else lo = mid + 1;
        }
        for (j = i - 1; j >= lo; j--) { a[j + 1] = a[j]; mov_b++; }
        a[lo] = t; mov_b++;
    }
}
static void shell(int a[], int n) {
    int gap, i, j, t; cmp_s = mov_s = 0;
    for (gap = n / 2; gap > 0; gap /= 2)
        for (i = gap; i < n; i++) {
            t = a[i];
            for (j = i - gap; j >= 0 && (cmp_s++, a[j] > t); j -= gap) { a[j + gap] = a[j]; mov_s++; }
            a[j + gap] = t; mov_s++;
        }
}
int main(void) {
    int src[N] = {49, 38, 65, 97, 76, 13, 27, 49, 55, 4, 88, 21};
    int a[N], i;
    printf("原始："); for (i = 0; i < N; i++) printf(" %3d", src[i]); printf("\n\n");
    for (i = 0; i < N; i++) a[i] = src[i]; direct(a, N); show("直接", a, N);
    for (i = 0; i < N; i++) a[i] = src[i]; binary(a, N); show("折半", a, N);
    for (i = 0; i < N; i++) a[i] = src[i]; shell(a, N);  show("希尔", a, N);
    printf("\n%-6s %8s %8s\n", "算法", "比较", "移动");
    printf("%-6s %8ld %8ld\n", "直接", cmp_d, mov_d);
    printf("%-6s %8ld %8ld\n", "折半", cmp_b, mov_b);
    printf("%-6s %8ld %8ld\n", "希尔", cmp_s, mov_s);
    printf("\n直接插入的比较次数在最坏情况下是 n(n-1)/2 = %d，最好情况 n-1 = %d\n", N * (N - 1) / 2, N - 1);
    return 0;
}
