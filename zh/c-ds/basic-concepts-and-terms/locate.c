#include <stdio.h>
/* 1.2 基本概念和术语：逻辑结构一样，存储结构不一样 */
#define ROW 3
#define COL 4
/* 行优先：a[i][j] 前面排了 i 整行 + 本行 j 个 */
static int row_major(int i, int j) { return i * COL + j; }
/* 列优先：a[i][j] 前面排了 j 整列 + 本列 i 个 */
static int col_major(int i, int j) { return j * ROW + i; }
int main(void) {
    int i, j;
    int rowbuf[ROW * COL], colbuf[ROW * COL];
    for (i = 0; i < ROW; i++)
        for (j = 0; j < COL; j++) {
            rowbuf[row_major(i, j)] = i * 10 + j;
            colbuf[col_major(i, j)] = i * 10 + j;
        }
    printf("同一个 3x4 矩阵，两种存储（下标从 0 起）：\n\n");
    printf("%-8s %12s %12s\n", "元素", "行优先下标", "列优先下标");
    for (i = 0; i < ROW; i++)
        for (j = 0; j < COL; j++)
            printf("a[%d][%d]   %10d   %10d\n", i, j, row_major(i, j), col_major(i, j));
    printf("\n行优先数组实际排布：");
    for (i = 0; i < ROW * COL; i++) printf(" %02d", rowbuf[i]);
    printf("\n列优先数组实际排布：");
    for (i = 0; i < ROW * COL; i++) printf(" %02d", colbuf[i]);
    printf("\n\n按 (1,2) 找值：行优先 rowbuf[%d]=%d，列优先 colbuf[%d]=%d\n",
           row_major(1,2), rowbuf[row_major(1,2)], col_major(1,2), colbuf[col_major(1,2)]);
    return 0;
}
