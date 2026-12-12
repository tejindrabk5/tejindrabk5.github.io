#include <stdio.h>
#include <string.h>
#include <stdlib.h>
/* 4.1/4.2 串：定长顺序存储（ch[0] 存长度）与堆分配存储，同一种操作两种存法 */
#define MAXSTRLEN 16
typedef unsigned char SString[MAXSTRLEN + 1];
/* 课本 4.2.1 的 Concat：T 放得下就直接接，放不下就截断 */
int Concat(SString T, SString S1, SString S2) {
    int i, uncut = 1;
    if (S1[0] + S2[0] <= MAXSTRLEN) {
        for (i = 1; i <= S1[0]; i++) T[i] = S1[i];
        for (i = 1; i <= S2[0]; i++) T[S1[0] + i] = S2[i];
        T[0] = (unsigned char)(S1[0] + S2[0]);
    } else {
        for (i = 1; i <= S1[0]; i++) T[i] = S1[i];
        for (i = 1; i <= MAXSTRLEN - S1[0]; i++) T[S1[0] + i] = S2[i];
        T[0] = MAXSTRLEN; uncut = 0;
    }
    return uncut;
}
/* 堆分配串 */
typedef struct { char *ch; int length; } HString;
void HStrAssign(HString *T, const char *chars) {
    int i, len = (int)strlen(chars);
    T->ch = malloc(len + 1); T->length = len;
    for (i = 0; i < len; i++) T->ch[i] = chars[i];
    T->ch[len] = '\0';
}
int main(void) {
    SString a, b, c; int i, full;
    const char *s1 = "data", *s2 = "_structure";
    a[0] = (unsigned char)strlen(s1); for (i = 1; i <= a[0]; i++) a[i] = (unsigned char)s1[i-1];
    b[0] = (unsigned char)strlen(s2); for (i = 1; i <= b[0]; i++) b[i] = (unsigned char)s2[i-1];
    printf("MAXSTRLEN=%d, S1=\"%s\"(%d), S2=\"%s\"(%d)\n", MAXSTRLEN, s1, a[0], s2, b[0]);
    full = Concat(c, a, b);
    printf("Concat 返回 %d（0 = 被截断），T[0]=%d\n", full, c[0]);
    printf("按 ch[0] 长度打印：");
    for (i = 1; i <= c[0]; i++) putchar(c[i]);
    printf("\n");
    printf("从 ch+1 当成 C 字符串打印：%s\n", (char *)c + 1);
    printf("从 ch 直接打印（第一个字节是长度 14）：");
    printf("%s\n", (char *)c);
    printf("用 strlen 量 SString：%zu（长度字节被当成了串的一部分）\n", strlen((char *)c + 1));
    HString h; HStrAssign(&h, "data_structure");
    printf("\n堆串：length=%d, ch=%s, strlen=%zu\n", h.length, h.ch, strlen(h.ch));
    free(h.ch);
    printf("\n两者差在哪：定长串长度封顶 %d，堆串只受内存限制；但定长串不用 free\n", MAXSTRLEN);
    return 0;
}
