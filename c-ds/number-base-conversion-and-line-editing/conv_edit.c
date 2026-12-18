#include <stdio.h>
#include <string.h>
/* 3.2.1 数制转换（栈） + 3.2.3 行编辑（# 退格 / @ 退行） */
#define MAXS 64
/* ---------- 数制转换 ---------- */
typedef struct { int d[MAXS]; int top; } SqStack;
static void init(SqStack *s) { s->top = 0; }
static void push(SqStack *s, int v) { s->d[s->top++] = v; }
static int pop(SqStack *s) { return s->d[--s->top]; }
static const char *DIGITS = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
/* 十进制 n 转 base 进制，负数单独处理符号 */
static void convert(long n, int base, char *out) {
    SqStack s; int neg = 0, i = 0; long m = n;
    init(&s);
    if (n < 0) { neg = 1; m = -n; }
    if (m == 0) push(&s, 0);
    while (m > 0) { push(&s, (int)(m % base)); m /= base; }
    if (neg) out[i++] = '-';
    while (s.top > 0) out[i++] = DIGITS[pop(&s)];
    out[i] = '\0';
}
/* ---------- 行编辑 ---------- */
/* 返回这一行的有效字符数；bs 记 # 次数，at 记 @ 次数 */
static int line_edit(const char *src, char *dst, int *bs, int *at) {
    int n = 0, i; *bs = *at = 0;
    for (i = 0; src[i]; i++) {
        if (src[i] == '#') { (*bs)++; if (n > 0) n--; }      /* 退一格：删掉上一个字符 */
        else if (src[i] == '@') { (*at)++; n = 0; }           /* 退一行：清空缓冲 */
        else dst[n++] = src[i];
    }
    dst[n] = '\0';
    return n;
}
int main(void) {
    char buf[64]; int i, bs, at, n;
    char *cases[] = {"whli##ilr#e(s#*s)",
                     "outcha@putchar(*s=#++)",
                     "abc##de#f#g"};
    printf("== 3.2.1 数制转换（栈：余数倒着出来，所以要用栈） ==\n");
    printf("  1348 → 八进制：");
    { char o[64]; convert(1348, 8, o); printf("%s\n", o); }
    printf("  1348 → 二进制：");
    { char o[64]; convert(1348, 2, o); printf("%s（共 %d 位）\n", o, (int)strlen(o)); }
    printf("  1348 → 十六进制：");
    { char o[64]; convert(1348, 16, o); printf("%s\n", o); }
    printf("  255  → 三十六进制：");
    { char o[64]; convert(255, 36, o); printf("%s\n", o); }
    printf("  -97  → 四进制：");
    { char o[64]; convert(-97, 4, o); printf("%s\n", o); }
    printf("\n== 3.2.3 行编辑（# 退格、@ 退行，都是栈的“撤销”） ==\n");
    for (i = 0; i < 3; i++) {
        n = line_edit(cases[i], buf, &bs, &at);
        printf("  输入 %-24s → %-12s （# %d 次、@ %d 次，有效 %d 字符）\n", cases[i], buf, bs, at, n);
    }
    printf("\n为什么用栈：退格删的是“最近输入的字符”，正是后进先出；\n");
    printf("退行把整个缓冲清掉，相当于一次 pop 到空。数制转换同理——余数先算出来的是低位，\n");
    printf("输出却要高位在前，栈正好把顺序倒过来。\n");
    return 0;
}
