#include <stdio.h>
/* 6.7 回溯法与树的遍历：八皇后，把"试错"变成可数的数字 */
#define N 8
static int col[N], cnt_put = 0, cnt_back = 0, sol = 0;
static int first[N];
/* 第 k 行放在 col[k] 列，检查前 k-1 行有没有冲突 */
static int ok(int k) {
    int i;
    for (i = 0; i < k; i++)
        if (col[i] == col[k] || col[i] - col[k] == k - i || col[k] - col[i] == k - i)
            return 0;
    return 1;
}
static void show(void) {
    int i, j;
    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) putchar(col[i] == j ? 'Q' : '.');
        putchar('\n');
    }
}
static void try_row(int k) {
    int j;
    if (k == N) {                     /* 走到第 N 行，说明前 N 行都放好了 */
        sol++;
        if (sol == 1) for (j = 0; j < N; j++) first[j] = col[j];
        return;
    }
    for (j = 0; j < N; j++) {
        col[k] = j; cnt_put++;
        if (ok(k)) try_row(k + 1);
        else cnt_back++;               /* 这一格不合法，就是一次回溯 */
    }
}
int main(void) {
    int i;
    try_row(0);
    printf("八皇后：解 %d 个，放子 %d 次，剪枝（回溯）%d 次\n", sol, cnt_put, cnt_back);
    printf("第一组解（每行一个 Q，列号从 0 起）：");
    for (i = 0; i < N; i++) printf(" %d", first[i]);
    printf("\n\n");
    for (i = 0; i < N; i++) col[i] = first[i];
    show();
    printf("\n剪枝比例：%.1f%% 的尝试在放下去之前就被否掉\n",
           100.0 * cnt_back / cnt_put);
    return 0;
}
