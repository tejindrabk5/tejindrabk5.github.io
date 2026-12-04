#include <stdio.h>

#define MAXSIZE 32

/* 顺序栈最简版：top 指向栈顶元素的下一个位置 */
typedef struct {
    char data[MAXSIZE];
    int  top;
} SqStack;

void InitStack(SqStack *S) { S->top = 0; }
int  StackEmpty(SqStack *S) { return S->top == 0; }
int  Push(SqStack *S, char e) {
    if (S->top >= MAXSIZE) return 0;
    S->data[S->top++] = e;
    return 1;
}
int Pop(SqStack *S, char *e) {
    if (S->top == 0) return 0;
    *e = S->data[--S->top];
    return 1;
}

/* 版本一：只数左右括号的个数 */
int CheckByCount(const char *s) {
    int left = 0;
    for (int i = 0; s[i]; ++i) {
        if (s[i] == '(') ++left;
        else if (s[i] == ')') { if (--left < 0) return 0; }
    }
    return left == 0;
}

/* 版本二：栈，记住最后开的是哪一种 */
int CheckByStack(const char *s) {
    SqStack S;
    InitStack(&S);
    for (int i = 0; s[i]; ++i) {
        char c = s[i];
        if (c == '(' || c == '[' || c == '{') {
            Push(&S, c);
        } else if (c == ')' || c == ']' || c == '}') {
            char top;
            if (!Pop(&S, &top)) return 0;
            if ((c == ')' && top != '(') ||
                (c == ']' && top != '[') ||
                (c == '}' && top != '{')) return 0;
        }
    }
    return StackEmpty(&S);
}

int main(void) {
    const char *cases[] = {"()", "([)]", "([]{})", "(()", ")(", ""};
    int n = sizeof(cases) / sizeof(cases[0]);

    printf("%-8s | %-6s | %-6s\n", "输入", "数括号", "用栈");
    printf("---------+--------+-------\n");
    for (int i = 0; i < n; ++i) {
        printf("%-8s | %-6s | %-6s\n",
               cases[i][0] ? cases[i] : "(空)",
               CheckByCount(cases[i]) ? "合法" : "不合法",
               CheckByStack(cases[i]) ? "合法" : "不合法");
    }
    char deep[85];
    for (int i = 0; i < 40; ++i) deep[i] = '(';
    for (int i = 0; i < 40; ++i) deep[40 + i] = ')';
    deep[80] = '\0';
    printf("\n40 层嵌套: 数括号 %s，用栈 %s\n",
           CheckByCount(deep) ? "合法" : "不合法",
           CheckByStack(deep) ? "合法" : "不合法");
    return 0;
}
