#include <stdio.h>

static void show(const char *tag, const int *a, int n) {
    printf("%-6s", tag);
    for (int k = 0; k < n; k++) printf("%3d", a[k]);
    printf("\n");
}

int main(void) {
    const int src[8] = {10, 20, 30, 40, 50, 60, 70, 80};
    int ok[20], bad[20];
    const int n = 8, i = 3, e = 77;
    int p;

    for (p = 0; p < n; p++) ok[p] = bad[p] = src[p];

    /* 正确：从表尾往插入位置退 */
    for (p = n - 1; p >= i - 1; --p) ok[p + 1] = ok[p];
    ok[i - 1] = e;

    /* 反了：从插入位置往表尾走 */
    for (p = i - 1; p <= n - 1; ++p) bad[p + 1] = bad[p];
    bad[i - 1] = e;

    printf("把 %d 插到第 %d 个位置，共 %d 个元素\n\n", e, i, n);
    show("原始", src, n);
    show("正确", ok, n + 1);
    show("反了", bad, n + 1);
    return 0;
}
