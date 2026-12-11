#include <stdio.h>
#include <string.h>
/* 3.2.4 迷宫求解（DFS + 栈） 与 3.2.5 表达式求值（算符优先） */
#define ROW 6
#define COL 6
static int maze[ROW + 2][COL + 2] = {   /* 0 墙 1 可走，外面一圈全是 0 */
    {0,0,0,0,0,0,0,0},
    {0,1,1,1,1,1,1,0},
    {0,0,1,0,0,1,0,0},
    {0,0,1,1,1,1,0,0},
    {0,0,0,1,0,0,0,0},
    {0,1,1,1,0,1,1,0},
    {0,0,0,1,1,1,1,0},
    {0,0,0,0,0,0,0,0},
};typedef struct { int r, c, d; } Pos;      /* 行列 + 方向 0..3 */
static Pos st[64]; static int top = -1;
static int dir[4][2] = {{0,1},{1,0},{0,-1},{-1,0}};  /* 东 南 西 北 */
static void solve(int sr, int sc) {
    int r = sr, c = sc, d = 0, i;
    maze[r][c] = 2;                       /* 2 = 走过 */
    st[++top] = (Pos){r, c, d};
    while (top >= 0) {
        Pos *p = &st[top];
        if (p->r == 6 && p->c == 6) break;
        if (p->d > 3) { maze[p->r][p->c] = -1; top--; continue; }   /* 死路回退 */
        r = p->r + dir[p->d][0]; c = p->c + dir[p->d][1]; p->d++;
        if (maze[r][c] == 1) { maze[r][c] = 2; st[++top] = (Pos){r, c, 0}; }
    }
    printf("迷宫（* 路径，· 未走，× 死路）：\n");
    for (r = 0; r < ROW + 2; r++) {
        printf("  ");
        for (c = 0; c < COL + 2; c++) printf("%s", maze[r][c] == 2 ? " *" : maze[r][c] == -1 ? " x" : maze[r][c] ? " ." : " #");
        printf("\n");
    }
    printf("  栈内路径 %d 步：", top + 1);
    for (i = 0; i <= top; i++) printf("(%d,%d)", st[i].r, st[i].c);
    printf("\n");
}
/* ---- 表达式求值：两个栈，算符优先 ---- */
static char op[32]; static int ot = -1;
static int num[32]; static int nt = -1;
static int prec(char c) { return c == '+' || c == '-' ? 1 : c == '*' || c == '/' ? 2 : 0; }
static void apply(void) {
    int b = num[nt--], a = num[nt--], r = 0;
    switch (op[ot--]) { case '+': r = a + b; break; case '-': r = a - b; break;
                        case '*': r = a * b; break; case '/': r = a / b; break; }
    num[++nt] = r;
}
static int eval(const char *s) {
    int i = 0, v;
    ot = nt = -1;
    while (s[i]) {
        if (s[i] >= '0' && s[i] <= '9') {
            v = 0; while (s[i] >= '0' && s[i] <= '9') v = v * 10 + (s[i++] - '0');
            num[++nt] = v;
        } else if (s[i] == '(') { op[++ot] = '('; i++; }
        else if (s[i] == ')') {
            while (ot >= 0 && op[ot] != '(') apply();
            ot--; i++;
        } else {
            while (ot >= 0 && op[ot] != '(' && prec(op[ot]) >= prec(s[i])) apply();
            op[++ot] = s[i++];
        }
    }
    while (ot >= 0) apply();
    return num[0];
}
int main(void) {
    printf("== 3.2.4 迷宫求解 ==\n");
    solve(1, 1);
    printf("\n== 3.2.5 表达式求值 ==\n");
    const char *e[] = {"3+4*2", "(3+4)*2", "10-2*3+1", "100/7"};
    int i;
    for (i = 0; i < 4; i++) printf("  %-12s = %d\n", e[i], eval(e[i]));
    printf("\n算符优先的关键：遇到运算符先和栈顶比优先级，栈顶不低于它就先把栈顶算掉，\n");
    printf("这样 3+4*2 里的 * 不会被 + 提前算成 14。\n");
    return 0;
}
