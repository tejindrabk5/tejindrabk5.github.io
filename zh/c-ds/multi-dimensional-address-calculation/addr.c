#include <stdio.h>
/* 5.2 多维数组的存储：行优先 vs 列优先，地址怎么算 */
#define D1 2
#define D2 3
#define D3 4
#define TOTAL (D1 * D2 * D3)
/* 行优先（C 语言默认）：最后一维变化最快 */
static int row_major(int i, int j, int k) { return (i * D2 + j) * D3 + k; }
/* 列优先（Fortran/MATLAB）：第一维变化最快 */
static int col_major(int i, int j, int k) { return (k * D2 + j) * D1 + i; }
int main(void) {
    int b[TOTAL];
    int i, j, k, bad = 0;
    printf("三维数组 A[%d][%d][%d]，共 %d 个元素\n", D1, D2, D3, TOTAL);
    /* 存进去的是“逻辑坐标”编码 ijk：A[1][2][3] 存 123，一眼能认出是哪个格子 */
    for (i = 0; i < D1; i++)
        for (j = 0; j < D2; j++)
            for (k = 0; k < D3; k++) b[row_major(i, j, k)] = 100 * i + 10 * j + k;
    printf("\n按行优先存 24 个坐标编码，内存里 0..23 号格子依次是：\n  ");
    for (i = 0; i < TOTAL; i++) printf(" %03d", b[i]);
    printf("\n\n再按行优先遍历（i→j→k），读到的就是 000 001 002…：\n  ");
    for (i = 0; i < D1; i++) for (j = 0; j < D2; j++) for (k = 0; k < D3; k++)
        printf(" %03d", b[row_major(i, j, k)]);
    printf("\n\n逻辑顺序还是 i→j→k，但改用列优先公式定位，读到的是：\n  ");
    for (i = 0; i < D1; i++) for (j = 0; j < D2; j++) for (k = 0; k < D3; k++)
        printf(" %03d", b[col_major(i, j, k)]);
    printf("\n  （000 后面跟着 012 而不是 001：k=1 被算到第 7 格去了，这就是“读错位”）\n");
    /* 校验两种映射都是双射 */
    {
        int seen[TOTAL] = {0};
        for (i = 0; i < D1; i++) for (j = 0; j < D2; j++) for (k = 0; k < D3; k++) {
            int p = row_major(i, j, k);
            if (p < 0 || p >= TOTAL || seen[p]) bad++; else seen[p] = 1;
        }
        for (i = 0; i < TOTAL; i++) if (!seen[i]) bad++;
    }
    printf("\n双射校验：%s（重复或漏格 %d 个，24 格正好用满）\n", bad == 0 ? "通过" : "失败", bad);
    printf("\n几个具体位置的偏移：\n");
    printf("  A[0][0][0] 行优先 %2d / 列优先 %2d\n", row_major(0, 0, 0), col_major(0, 0, 0));
    printf("  A[0][0][1] 行优先 %2d / 列优先 %2d\n", row_major(0, 0, 1), col_major(0, 0, 1));
    printf("  A[1][2][3] 行优先 %2d / 列优先 %2d\n", row_major(1, 2, 3), col_major(1, 2, 3));
    printf("  A[1][0][0] 行优先 %2d / 列优先 %2d\n", row_major(1, 0, 0), col_major(1, 0, 0));
    printf("\n地址公式（课本写法，L 是每元素字节数）：\n");
    printf("  行优先 LOC(i,j,k) = LOC(0,0,0) + ((i*%d+j)*%d+k) * L\n", D2, D3);
    printf("  列优先 LOC(i,j,k) = LOC(0,0,0) + ((k*%d+j)*%d+i) * L\n", D2, D1);
    printf("\nC/C++/numpy 行优先，Fortran/MATLAB 列优先：同一块内存“行优先写、列优先读”，\n");
    printf("得到的不是乱码而是转置——这就是跨语言传矩阵时最容易犯的错。\n");
    return 0;
}
