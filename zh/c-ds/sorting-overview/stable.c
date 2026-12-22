#include <stdio.h>
/* 10.1 排序概述：稳定性、多关键字排序（LSD/MSD），以及比较/移动的度量口径 */
typedef struct { int key; char tag; } Rec;      /* tag 用来看出相等关键字有没有被打乱 */
#define N 8
static int g_cmp, g_mov;
static void show(const char *s, Rec a[], int n) {
    int i;
    printf("  %-14s", s);
    for (i = 0; i < n; i++) printf(" %d%c", a[i].key, a[i].tag);
    printf("\n");
}
static void copy(Rec dst[], const Rec src[], int n) { int i; for (i = 0; i < n; i++) dst[i] = src[i]; }
/* 直接插入：相等就停下（a[j] > t 用严格大于），所以稳定 */
static void insert_sort(Rec a[], int n) {
    int i, j; Rec t;
    g_cmp = g_mov = 0;
    for (i = 1; i < n; i++) {
        t = a[i];
        for (j = i - 1; j >= 0 && (g_cmp++, a[j].key > t.key); j--) { a[j + 1] = a[j]; g_mov++; }
        a[j + 1] = t; g_mov++;
    }
}
/* 简单选择：交换会把远处的元素搬到前面，可能跨过相等元素 → 不稳定 */
static void select_sort(Rec a[], int n) {
    int i, j, k; Rec t;
    g_cmp = g_mov = 0;
    for (i = 0; i < n - 1; i++) {
        k = i;
        for (j = i + 1; j < n; j++) if (g_cmp++, a[j].key < a[k].key) k = j;
        if (k != i) { t = a[i]; a[i] = a[k]; a[k] = t; g_mov += 3; }
    }
}
/* 计数排序：不比较关键字，只统计每个值出现几次，天然稳定（从后往前放） */
static void counting_sort(Rec a[], int n) {
    int cnt[10] = {0}, i;
    Rec out[N];
    g_cmp = g_mov = 0;
    for (i = 0; i < n; i++) cnt[a[i].key]++;
    for (i = 1; i < 10; i++) cnt[i] += cnt[i - 1];          /* 前缀和 → 结束位置 */
    for (i = n - 1; i >= 0; i--) { out[--cnt[a[i].key]] = a[i]; g_mov++; }  /* 倒着放才稳定 */
    for (i = 0; i < n; i++) a[i] = out[i];
}
int main(void) {
    Rec base[N] = {{5,'a'},{3,'b'},{5,'c'},{2,'d'},{5,'e'},{3,'f'},{1,'g'},{3,'h'}};
    Rec a[N];
    printf("原始记录（key 相同的看 tag 的先后）：\n");
    show("原始", base, N);
    printf("\n1) 直接插入（稳定）：\n");
    copy(a, base, N); insert_sort(a, N); show("排完", a, N);
    printf("     比较 %d 次，移动 %d 次；三个 5 的 tag 仍是 a,c,e\n", g_cmp, g_mov);
    printf("\n2) 简单选择（不稳定）：\n");
    copy(a, base, N); select_sort(a, N); show("排完", a, N);
    printf("     比较 %d 次，移动 %d 次；注意 tag 顺序变了\n", g_cmp, g_mov);
    printf("\n3) 计数排序（不比较关键字）：\n");
    copy(a, base, N); counting_sort(a, N); show("排完", a, N);
    printf("     比较 %d 次，移动 %d 次；tag 仍是 a,c,e\n", g_cmp, g_mov);
    /* 多关键字：先按分数、再按系别（LSD，从次要关键字往主要关键字做） */
    printf("\n4) 多关键字排序（LSD：先排分数，再排系别，两趟都稳定）：\n");
    {
        struct M { int score; char dept; char name; } r[6] = {
            {85,'C','A'},{92,'A','B'},{85,'A','C'},{70,'C','D'},{92,'C','E'},{85,'C','F'}};
        int m, j;
        printf("     原始: ");
        for (m = 0; m < 6; m++) printf(" %c%d(%c)", r[m].dept, r[m].score, r[m].name);
        printf("\n");
        for (m = 1; m < 6; m++) {                     /* 第一趟：按分数插入排序 */
            struct M t = r[m];
            for (j = m - 1; j >= 0 && r[j].score > t.score; j--) r[j + 1] = r[j];
            r[j + 1] = t;
        }
        printf("     按分数: ");
        for (m = 0; m < 6; m++) printf(" %c%d(%c)", r[m].dept, r[m].score, r[m].name);
        printf("\n");
        for (m = 1; m < 6; m++) {                     /* 第二趟：按系别插入排序（稳定） */
            struct M t = r[m];
            for (j = m - 1; j >= 0 && r[j].dept > t.dept; j--) r[j + 1] = r[j];
            r[j + 1] = t;
        }
        printf("     按系别: ");
        for (m = 0; m < 6; m++) printf(" %c%d(%c)", r[m].dept, r[m].score, r[m].name);
        printf("\n     结果：A 组 85、92 递增，C 组 70、85、85、92 递增——主关键字（系别）在前，\n     次关键字（分数）在组内仍然有序\n");
    }
    printf("\n稳定性的定义：关键字相等的两个记录，排序前后的相对次序不变。\n");
    printf("它不是“学术洁癖”——先按分数排、再按系别排这种两趟排序，第二趟不稳定就全乱了。\n");
    return 0;
}
