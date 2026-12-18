#include <stdio.h>
#include <string.h>
#include <stdlib.h>
/* 1.1 什么是数据结构：同一批书目，两种组织方式 */
typedef struct { int no; char name[24]; char author[16]; } Book;
static Book shelf[8] = {
    {1,"高等数学","樊映川"},{2,"理论力学","罗远祥"},{3,"高等数学","华罗庚"},
    {4,"线性代数","栾汝书"},{5,"数据结构","严蔚敏"},{6,"概率论","盛骤"},
    {7,"离散数学","左孝凌"},{8,"操作系统","汤子瀛"}
};
/* 方式一：按登录号排，查书名只能顺序扫 */
int seq_search(const char *key, int *cmp) {
    int i;
    *cmp = 0;
    for (i = 0; i < 8; i++) {
        (*cmp)++;
        if (strcmp(shelf[i].name, key) == 0) return shelf[i].no;
    }
    return 0;
}
/* 索引表：存的是登录号，按书名排序后用折半查找 */
static int idx_pinyin[8] = {5, 8, 6, 1, 3, 2, 7, 4}; /* 我按拼音手排 */
static int idx_strcmp[8] = {5, 8, 6, 1, 3, 2, 7, 4}; /* qsort 用同一比较函数重建 */
static int by_name(const void *a, const void *b) {
    return strcmp(shelf[*(const int *)a].name, shelf[*(const int *)b].name);
}
int bin_search(const int *tab, const char *key, int *cmp) {
    int lo = 0, hi = 7, mid, c;
    *cmp = 0;
    while (lo <= hi) {
        mid = (lo + hi) / 2;
        (*cmp)++;
        c = strcmp(shelf[tab[mid]].name, key);
        if (c == 0) return shelf[tab[mid]].no;
        if (c < 0) lo = mid + 1; else hi = mid - 1;
    }
    return 0;
}
int main(void) {
    const char *keys[] = {"线性代数", "数据结构", "概率论"};
    int i, c1, c2, c3, r1, r2, r3;
    printf("书架（按登录号）：\n");
    for (i = 0; i < 8; i++) printf("  %d %-10s %s\n", shelf[i].no, shelf[i].name, shelf[i].author);
    printf("\n手排索引（拼音序）  ：");
    for (i = 0; i < 8; i++) printf(" %d", idx_pinyin[i]);
    qsort(idx_strcmp, 8, sizeof idx_strcmp[0], by_name);
    printf("\nqsort 索引（strcmp 序）：");
    for (i = 0; i < 8; i++) printf(" %d", idx_strcmp[i]);
    printf("\n\n%-10s %9s %18s %18s\n", "查书名", "顺序", "折半/拼音索引", "折半/strcmp索引");
    for (i = 0; i < 3; i++) {
        r1 = seq_search(keys[i], &c1);
        r2 = bin_search(idx_pinyin, keys[i], &c2);
        r3 = bin_search(idx_strcmp, keys[i], &c3);
        printf("%-10s %8d/%d号 %12d次/%d号 %12d次/%d号\n", keys[i], c1, r1, c2, r2, c3, r3);
    }
    return 0;
}
