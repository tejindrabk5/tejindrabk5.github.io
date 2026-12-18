#include <stdio.h>
/* 6.8 树的计数：n 个结点的二叉树形态数 = 第 n 个 Catalan 数 */
static long cat[13];
/* 枚举全部形态。一个结点写成 pre + "(" + 左 + "," + 右 + ")" + post，
   空子树写成空串（这就是为什么左右两侧都要允许 0 个结点） */
static void collect(int n, const char *pre, const char *post, char out[][96], int *cnt) {
    int L, k, rc;
    char rarr[64][96], pre2[96], post2[160];
    if (n == 0) { snprintf(out[*cnt], 96, "%s%s", pre, post); (*cnt)++; return; }
    if (n == 1) { snprintf(out[*cnt], 96, "%s*%s", pre, post); (*cnt)++; return; }
    for (L = 0; L <= n - 1; L++) {          /* 左子树 L 个，右子树 n-1-L 个，L 从 0 起 */
        rc = 0;
        snprintf(post2, sizeof post2, ")%s", post);
        collect(n - 1 - L, "", post2, rarr, &rc);
        for (k = 0; k < rc; k++) {
            snprintf(pre2, sizeof pre2, "%s(", pre);
            snprintf(post2, sizeof post2, ",%s", rarr[k]);
            collect(L, pre2, post2, out, cnt);
        }
    }
}
static long binom(int n, int k) { long r = 1; int i; for (i = 1; i <= k; i++) r = r * (n - k + i) / i; return r; }
int main(void) {
    int i, j, cnt = 0;
    char out[64][96];
    cat[0] = 1;
    for (i = 1; i <= 8; i++) { cat[i] = 0; for (j = 0; j < i; j++) cat[i] += cat[j] * cat[i - 1 - j]; }
    printf("递推 C(n) = Σ C(i)·C(n-1-i)：\n  ");
    for (i = 0; i <= 8; i++) printf("%ld ", cat[i]);
    printf("\n\n公式 C(2n,n)/(n+1)：n=4 → %ld/%d = %ld\n", binom(8, 4), 5, binom(8, 4) / 5);
    collect(4, "", "", out, &cnt);
    printf("\n枚举 4 个结点的全部 %d 种形态（* 是叶子，空括号代表空子树）：\n", cnt);
    for (i = 0; i < cnt; i++) printf("  %s\n", out[i]);
    printf("\n枚举 %d 种 vs 递推 %ld 种：%s\n", cnt, cat[4], cnt == cat[4] ? "一致" : "不一致");
    printf("\n同一件事的三种问法，答案都是 Catalan：\n");
    printf("  n 个结点的二叉树形态数   n=4 → %ld\n", cat[4]);
    printf("  n 个元素合法出栈序列数   n=4 → %ld\n", cat[4]);
    printf("  n 对括号的合法配对方式   n=4 → %ld\n", cat[4]);
    return 0;
}
