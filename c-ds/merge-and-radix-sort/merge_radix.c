#include <stdio.h>
#include <stdlib.h>
/* 10.5 归并排序 + 10.6 基数排序，同一批三位数 */
#define N 10
static long cmp_m;
static int tmp[N];
static void show(const char *tag, int a[], int n) {
    int i; printf("%-12s", tag);
    for (i = 0; i < n; i++) printf(" %3d", a[i]);
    printf("\n");
}
static void msort(int a[], int lo, int hi) {
    int mid, i, j, k;
    if (lo >= hi) return;
    mid = (lo + hi) / 2;
    msort(a, lo, mid);
    msort(a, mid + 1, hi);
    i = lo; j = mid + 1; k = lo;
    while (i <= mid && j <= hi) { cmp_m++; tmp[k++] = (a[i] <= a[j]) ? a[i++] : a[j++]; }
    while (i <= mid) tmp[k++] = a[i++];
    while (j <= hi) tmp[k++] = a[j++];
    for (i = lo; i <= hi; i++) a[i] = tmp[i];
}
/* 链式基数排序：按个位、十位、百位依次分配-收集 */
typedef struct Node { int key; struct Node *next; } Node;
static void radix(int a[], int n, int digits) {
    Node *bucket[10], *tail[10], *list = NULL, *p, *q;
    int d, i, div = 1;
    for (i = n - 1; i >= 0; i--) {                 /* 先串成一条链 */
        p = malloc(sizeof(Node)); p->key = a[i]; p->next = list; list = p;
    }
    for (d = 0; d < digits; d++, div *= 10) {
        for (i = 0; i < 10; i++) { bucket[i] = tail[i] = NULL; }
        for (p = list; p; p = q) {                 /* 分配 */
            q = p->next;
            i = (p->key / div) % 10;
            p->next = NULL;
            if (!bucket[i]) bucket[i] = tail[i] = p; else { tail[i]->next = p; tail[i] = p; }
        }
        list = NULL;                                /* 收集 */
        for (i = 9; i >= 0; i--) if (bucket[i]) { tail[i]->next = list; list = bucket[i]; }
        printf("  第 %d 趟（%s位）后：", d + 1, d == 0 ? "个" : d == 1 ? "十" : "百");
        for (p = list; p; p = p->next) printf(" %3d", p->key);
        printf("\n");
    }
    for (i = 0, p = list; p; p = p->next, i++) a[i] = p->key;
}
int main(void) {
    int src[N] = {278, 109, 63, 930, 589, 184, 505, 269, 8, 83};
    int a[N], i;
    printf("原始："); for (i = 0; i < N; i++) printf(" %3d", src[i]); printf("\n\n");
    for (i = 0; i < N; i++) a[i] = src[i];
    cmp_m = 0; msort(a, 0, N - 1); show("归并排完", a, N);
    printf("  归并比较 %ld 次（理论约 n·log2(n) = %.0f）\n\n", cmp_m, N * 3.32);
    for (i = 0; i < N; i++) a[i] = src[i];
    printf("基数排序三趟：\n");
    radix(a, N, 3); show("基数排完", a, N);
    printf("\n基数排序比较次数 = 0：它不做关键字比较，只做“分配 + 收集”\n");
    return 0;
}
