#include <stdio.h>
/* 2.1 线性表的类型定义：课本例 2-1，把集合 B 并入 A */
#define LIST_INIT_SIZE 20
static long g_cmp = 0;
/* 在 A[0..len-1] 里找 e，找到返回下标，否则返回 -1 */
static int locate(const int A[], int len, int e) {
    int i;
    for (i = 0; i < len; i++) { g_cmp++; if (A[i] == e) return i; }
    return -1;
}
void Union(int A[], int *lenA, const int B[], int lenB) {
    int j;
    for (j = 0; j < lenB; j++)
        if (locate(A, *lenA, B[j]) < 0) {
            if (*lenA >= LIST_INIT_SIZE) { printf("表满，B[%d]=%d 放不下\n", j, B[j]); continue; }
            A[(*lenA)++] = B[j];
        }
}
static void show(const char *tag, const int a[], int n) {
    int i; printf("%s =", tag);
    for (i = 0; i < n; i++) printf(" %d", a[i]);
    printf("   (len=%d)\n", n);
}
int main(void) {
    int A[LIST_INIT_SIZE] = {7, 5, 3, 11}, B[] = {2, 6, 3, 9, 5, 11, 30};
    int lenA = 4, lenB = (int)(sizeof B / sizeof B[0]);
    show("A", A, lenA); show("B", B, lenB);
    Union(A, &lenA, B, lenB);
    show("A∪B", A, lenA);
    printf("\n比较次数 = %ld，课本给的上界 lenA*lenB = %d\n", g_cmp, 4 * 7);
    /* 反过来并：B 并到 A 的顺序不同，比较次数也不同 */
    g_cmp = 0;
    { int C[LIST_INIT_SIZE] = {2, 6, 3, 9, 5, 11, 30}, D[] = {7, 5, 3, 11};
      int lc = 7, ld = 4;
      Union(C, &lc, D, ld);
      show("同一批数据的 A'", C, lc);
      printf("比较次数 = %ld（顺序换了，次数就变了）\n", g_cmp); }
    return 0;
}
