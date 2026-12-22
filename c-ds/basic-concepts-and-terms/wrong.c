#include <stdio.h>
#define ROW 3
#define COL 4
static int col_wrong(int i, int j) { return j * COL + i; }  /* 错：拿列数当行数用 */
int main(void) {
    int i, j, b[ROW * COL] = {0};
    for (i = 0; i < ROW; i++)
        for (j = 0; j < COL; j++)
            b[col_wrong(i, j)] = i * 10 + j;
    printf("col 数组：");
    for (i = 0; i < ROW * COL; i++) printf(" %02d", b[i]);
    printf("\n(1,0) 与 (0,1) 抢同一个格子：b[%d] 和 b[%d]\n", col_wrong(1,0), col_wrong(0,1));
    return 0;
}
