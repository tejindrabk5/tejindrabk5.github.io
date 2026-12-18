#include <stdio.h>
#include <string.h>
#include <time.h>

#define MAX_N 26
#define MAX_STEP (1 << 18)

static long  g_moves;
static char  g_from[MAX_STEP], g_to[MAX_STEP];   /* 记录每一步，用来比序列 */
static int   g_record, g_print;

static void Step(char from, char to) {
    ++g_moves;
    if (g_record) { g_from[g_moves - 1] = from; g_to[g_moves - 1] = to; }
    if (g_print)  printf("  %2ld: %c -> %c\n", g_moves, from, to);
}

/* ---- 递归版 ---- */
static void hanoi_rec(int n, char from, char via, char to) {
    if (n == 1) { Step(from, to); return; }
    hanoi_rec(n - 1, from, to, via);
    Step(from, to);
    hanoi_rec(n - 1, via, from, to);
}

/* ---- 自己开栈的版本 ---- */
typedef struct { int n; char from, via, to; int stage; } Frame;
static Frame g_stack[MAX_N];

/* swap_field = 1 时复现我第一次写错的那版：展开子任务时把 via/to 传反了 */
static void hanoi_iter(int n, char from, char via, char to, int swap_field) {
    int sp = 0;
    g_stack[sp++] = (Frame){n, from, via, to, 0};

    while (sp > 0) {
        Frame *f = &g_stack[sp - 1];

        if (f->n == 1) { Step(f->from, f->to); --sp; continue; }

        if (f->stage == 0) {
            f->stage = 1;
            char a = f->from;
            char b = swap_field ? f->via : f->to;     /* 这里就是那个错 */
            char c = swap_field ? f->to  : f->via;
            g_stack[sp++] = (Frame){f->n - 1, a, b, c, 0};
        } else if (f->stage == 1) {
            Step(f->from, f->to);
            f->stage = 2;
        } else {
            --sp;
            g_stack[sp++] = (Frame){f->n - 1, f->via, f->from, f->to, 0};
        }
    }
}

static void ShowSeq(const char *tag) {
    printf("%-10s", tag);
    for (long k = 0; k < g_moves; ++k) printf("%c->%c ", g_from[k], g_to[k]);
    printf("(共 %ld 步)\n", g_moves);
}

int main(void) {
    char ref_from[MAX_STEP], ref_to[MAX_STEP];
    long ref_n;

    printf("n=3，递归版：\n");
    g_moves = 0; g_print = 1; g_record = 0;
    hanoi_rec(3, 'A', 'B', 'C');

    /* 记下递归版的序列当基准 */
    g_moves = 0; g_print = 0; g_record = 1;
    hanoi_rec(3, 'A', 'B', 'C');
    memcpy(ref_from, g_from, sizeof(char) * g_moves);
    memcpy(ref_to,   g_to,   sizeof(char) * g_moves);
    ref_n = g_moves;

    printf("n=3，用栈的版本（第一次写错的那版）：\n");
    g_moves = 0; g_print = 0; g_record = 1;
    hanoi_iter(3, 'A', 'B', 'C', 1);
    ShowSeq("  序列");

    printf("n=3，用栈的版本（把 via/to 传对）：\n");
    g_moves = 0; g_record = 1;
    hanoi_iter(3, 'A', 'B', 'C', 0);
    ShowSeq("  序列");

    printf("  基准（递归）: ");
    for (long k = 0; k < ref_n; ++k) printf("%c->%c ", ref_from[k], ref_to[k]);
    printf("\n");

    long bad_at = -1, fixed_at = -1;
    g_moves = 0; g_record = 1; hanoi_iter(3, 'A', 'B', 'C', 1);
    for (long k = 0; k < ref_n && k < g_moves; ++k)
        if (g_from[k] != ref_from[k] || g_to[k] != ref_to[k]) { bad_at = k + 1; break; }
    g_moves = 0; hanoi_iter(3, 'A', 'B', 'C', 0);
    for (long k = 0; k < ref_n && k < g_moves; ++k)
        if (g_from[k] != ref_from[k] || g_to[k] != ref_to[k]) { fixed_at = k + 1; break; }

    printf("  错的版本第一个分歧在第 %ld 步，改对后：%s\n",
           bad_at, fixed_at < 0 ? "整串一致" : "仍有分歧");

    printf("\nn=1..12，只看步数：\n");
    for (int n = 1; n <= 12; ++n) {
        long r, i;
        g_moves = 0; g_record = 0; hanoi_rec(n, 'A', 'B', 'C');  r = g_moves;
        g_moves = 0; hanoi_iter(n, 'A', 'B', 'C', 0);            i = g_moves;
        printf("  n=%-2d 递归 %-6ld 栈 %-6ld 公式 %-6ld %s\n",
               n, r, i, (1L << n) - 1, (r == i && r == (1L << n) - 1) ? "一致" : "不一致");
    }

    printf("\n关掉打印，只比时间（n=22，共 4194303 步）：\n");
    g_record = 0; g_print = 0;
    clock_t t0 = clock();
    hanoi_rec(22, 'A', 'B', 'C');
    double tr = (double)(clock() - t0) / CLOCKS_PER_SEC;
    t0 = clock();
    hanoi_iter(22, 'A', 'B', 'C', 0);
    double ti = (double)(clock() - t0) / CLOCKS_PER_SEC;
    printf("  递归 %.3f 秒，自己开栈 %.3f 秒\n", tr, ti);
    return 0;
}
