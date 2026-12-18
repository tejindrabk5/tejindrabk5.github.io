#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* 4.2.3 块链串：每块 CHUNKSIZE 个字符，块之间用指针串起来 */
#define CHUNKSIZE 4
typedef struct Chunk { char ch[CHUNKSIZE]; struct Chunk *next; } Chunk;
typedef struct { Chunk *head, *tail; int length; } LString;
static void StrAssign(LString *s, const char *p) {
    int n = (int)strlen(p), i, k = 0;
    Chunk *c, *pre = NULL;
    s->head = s->tail = NULL; s->length = 0;
    while (k < n || k == 0) {                       /* 空串也要留一个头块 */
        c = malloc(sizeof(Chunk));
        c->next = NULL;
        for (i = 0; i < CHUNKSIZE; i++) c->ch[i] = (k + i < n) ? p[k + i] : ' ';
        if (pre) pre->next = c; else s->head = c;
        s->tail = c; pre = c;
        k += CHUNKSIZE;
        if (n == 0) break;
    }
    s->length = n;
}
static void show(const LString *s) {
    Chunk *c; int i, shown = 0;
    printf("  %d 个块：", s->length == 0 ? 1 : (s->length + CHUNKSIZE - 1) / CHUNKSIZE);
    for (c = s->head; c; c = c->next) {
        printf(" [");
        for (i = 0; i < CHUNKSIZE; i++) {
            if (shown < s->length) { putchar(c->ch[i]); shown++; }
            else putchar('_');                       /* 块内空位 */
        }
        printf("]");
    }
    printf("  （_ 是块里没用的格子）\n");
}
/* 取第 pos 个字符（1 起）：块链串不能 O(1) 随机访问，必须走链表 */
static char charAt(const LString *s, int pos) {
    Chunk *c = s->head;
    int skip = (pos - 1) / CHUNKSIZE, i;
    if (pos < 1 || pos > s->length) return '\0';
    for (i = 0; i < skip && c; i++) c = c->next;
    return c->ch[(pos - 1) % CHUNKSIZE];
}
/* 子串定位：逐位比较，跨块由 charAt 兜住 */
static int Index(const LString *s, const char *t) {
    int n = (int)strlen(t), i, j, cmp = 0;
    if (n == 0 || n > s->length) return 0;
    for (i = 1; i <= s->length - n + 1; i++) {
        for (j = 0; j < n; j++) {
            cmp++;
            if (charAt(s, i + j) != t[j]) break;
        }
        if (j == n) { printf("  比较 %d 次", cmp); return i; }
    }
    printf("  比较 %d 次", cmp);
    return 0;
}
int main(void) {
    LString s;
    const char *text = "Data_Structure_2026";
    int pos;
    StrAssign(&s, text);
    printf("原串 \"%s\"（%d 字符）\n", text, s.length);
    show(&s);
    printf("\n存储开销：\n");
    printf("  块链串  = %d 块 × (4 字符 + 8 字节指针) = %d 字节，密度 %.0f%%\n",
           (s.length + CHUNKSIZE - 1) / CHUNKSIZE,
           (s.length + CHUNKSIZE - 1) / CHUNKSIZE * (CHUNKSIZE + 8),
           100.0 * s.length / ((s.length + CHUNKSIZE - 1) / CHUNKSIZE * (CHUNKSIZE + 8)));
    printf("  定长顺序串 = %d 字符 + 4 字节长度 = %d 字节\n", s.length, s.length + 4);
    printf("\n按位置取字符（块链不能随机访问）：\n");
    printf("  第 1 个 = '%c'，第 5 个 = '%c'，第 %d 个 = '%c'\n",
           charAt(&s, 1), charAt(&s, 5), s.length, charAt(&s, s.length));
    printf("\n子串定位：\n");
    pos = Index(&s, "Struct");
    printf("，\"Struct\" 首次出现在第 %d 位\n", pos);
    pos = Index(&s, "2026");
    printf("，\"2026\" 首次出现在第 %d 位\n", pos);
    pos = Index(&s, "tree");
    printf("，\"tree\" 没找到（返回 %d）\n", pos);
    printf("\n块链串的两头都不讨好：随机访问要顺着链表数块（O(n/CHUNKSIZE)），\n");
    printf("但插入删除只要改指针、不用搬整个串——这就是它存在的理由。\n");
    return 0;
}
