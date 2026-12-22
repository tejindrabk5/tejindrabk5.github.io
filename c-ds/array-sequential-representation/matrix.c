#include <stdio.h>
#include <stdlib.h>
/* 5.1/5.3 数组的顺序表示与特殊矩阵压缩：对称矩阵 + 三对角矩阵 */
#define N 6
/* 对称矩阵：只存下三角（含对角线），1-based，k = i(i-1)/2 + j - 1 */
static int sym_k(int i, int j) { if (i < j) { int t = i; i = j; j = t; } return i * (i - 1) / 2 + j - 1; }
/* 三对角：k = 2i + j - 3，共 3n-2 个 */
static int tri_k(int i, int j) { return 2 * i + j - 3; }
static int A[N + 1][N + 1];   /* 对称矩阵，满的 */
static int B[N + 1][N + 1];   /* 三对角矩阵，带外全 0 */
int main(void) {
    int s[N * (N + 1) / 2], t[3 * N - 2];
    int i, j, bad_s = 0, bad_t = 0;
    srand(20261207);
    for (i = 1; i <= N; i++)
        for (j = 1; j <= N; j++) {
            A[i][j] = rand() % 90 + 10;
            B[i][j] = (abs(i - j) <= 1) ? rand() % 90 + 10 : 0;
        }
    for (i = 1; i <= N; i++)
        for (j = 1; j < i; j++) A[i][j] = A[j][i] = A[i][j];   /* 下三角复制到上三角 */
    for (i = 1; i <= N; i++)
        for (j = 1; j < i; j++) A[j][i] = A[i][j];
    /* 对称压缩：存下三角 */
    for (i = 1; i <= N; i++)
        for (j = 1; j <= i; j++) s[sym_k(i, j)] = A[i][j];
    /* 三对角压缩 */
    for (i = 0; i < 3 * N - 2; i++) t[i] = -1;
    for (i = 1; i <= N; i++)
        for (j = 1; j <= N; j++)
            if (abs(i - j) <= 1) t[tri_k(i, j)] = B[i][j];

    printf("N=%d\n", N);
    printf("普通二维数组 %d 个格子；对称只存下三角 %d 个；三对角只存三条带 %d 个\n",
           N * N, N * (N + 1) / 2, 3 * N - 2);
    printf("\n对称矩阵（前 3 行，满的）：\n");
    for (i = 1; i <= 3; i++) { printf("  "); for (j = 1; j <= N; j++) printf("%3d", A[i][j]); printf("\n"); }
    printf("\n三对角矩阵（前 3 行，带外是 0）：\n");
    for (i = 1; i <= 3; i++) { printf("  "); for (j = 1; j <= N; j++) printf("%3d", B[i][j]); printf("\n"); }

    printf("\n逐个核对 get(i,j)：\n");
    for (i = 1; i <= N; i++)
        for (j = 1; j <= N; j++) {
            int vs = s[sym_k(i, j)];
            int vt = (abs(i - j) <= 1) ? t[tri_k(i, j)] : 0;
            if (vs != A[i][j]) bad_s++;
            if (vt != B[i][j]) bad_t++;
        }
    printf("对称矩阵 %d 个元素，错 %d 处；三对角矩阵 %d 个元素，错 %d 处\n",
           N * N, bad_s, N * N, bad_t);
    printf("\n三对角压缩表实际内容（长度 %d，-1 表示这个位置没被用到）：\n  ", 3 * N - 2);
    for (i = 0; i < 3 * N - 2; i++) printf("%d ", t[i]);
    printf("\n");
    return 0;
}
