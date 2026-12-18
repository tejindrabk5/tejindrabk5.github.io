#include <stdio.h>
#include <string.h>
#include <ctype.h>
/* 4.4 文本编辑与词索引：从几行文本建“词 → 行号表” */
#define MAXW 64          /* 最多不同单词 */
#define MAXL 64          /* 每行最长 */
#define MAXLINE 6
typedef struct { char word[16]; int lines[MAXLINE]; int n; } Entry;
static Entry tab[MAXW];
static int ntab;
static char text[MAXLINE][MAXL];
/* 在表里找词，找不到就插一个新的 */
static int find_or_add(const char *w) {
    int i;
    for (i = 0; i < ntab; i++) if (!strcmp(tab[i].word, w)) return i;
    strcpy(tab[ntab].word, w); tab[ntab].n = 0; return ntab++;
}
static void add_line(int w, int ln) {            /* 同一个词在同一行只记一次 */
    int i;
    for (i = 0; i < tab[w].n; i++) if (tab[w].lines[i] == ln) return;
    tab[w].lines[tab[w].n++] = ln;
}
int main(void) {
    int i, ln, n = 3, maxlen = 0, total_words = 0;
    strcpy(text[0], "data structure is a way to organize data");
    strcpy(text[1], "the structure of data matters");
    strcpy(text[2], "a good structure saves time");
    printf("待索引的文本：\n");
    for (i = 0; i < n; i++) printf("  %d: %s\n", i + 1, text[i]);
    printf("\n逐行切词（只按空白和标点切，不分大小写）：\n");
    for (ln = 0; ln < n; ln++) {
        char buf[MAXL], *p = text[ln];
        int k = 0;
        printf("  第 %d 行：", ln + 1);
        for (;;) {
            if (*p && (isalpha((unsigned char)*p))) { buf[k++] = (char)tolower((unsigned char)*p); p++; }
            else {
                if (k > 0) {
                    int w; buf[k] = '\0';
                    w = find_or_add(buf);
                    add_line(w, ln + 1);
                    printf(" %s", buf);
                    total_words++; k = 0;
                }
                if (!*p) break;
                p++;
            }
        }
        printf("\n");
        if ((int)strlen(text[ln]) > maxlen) maxlen = (int)strlen(text[ln]);
    }
    printf("\n词索引表（%d 个不同词，共 %d 个词次）：\n", ntab, total_words);
    for (i = 0; i < ntab; i++) {
        int j;
        printf("  %-10s 出现 %d 行：", tab[i].word, tab[i].n);
        for (j = 0; j < tab[i].n; j++) printf(" %d", tab[i].lines[j]);
        printf("\n");
    }
    printf("\n按索引查词：\n");
    {   const char *qs[] = {"structure", "data", "time", "tree"};
        int q;
        for (q = 0; q < 4; q++) {
            int w, j, found = 0;
            for (w = 0; w < ntab; w++) if (!strcmp(tab[w].word, qs[q])) { found = 1; break; }
            if (found) {
                printf("  查 %-10s → 行", qs[q]);
                for (j = 0; j < tab[w].n; j++) printf(" %d", tab[w].lines[j]);
                printf("\n");
            } else printf("  查 %-10s → 表里没有，得全文本扫一遍\n", qs[q]);
        }
    }
    printf("\n索引的代价：建表要扫全文一遍，之后每次查询都是查表；\n");
    printf("如果词表本身很大（几百万词），查表也得用哈希或 B-树，不能线性扫。\n");
    return 0;
}
