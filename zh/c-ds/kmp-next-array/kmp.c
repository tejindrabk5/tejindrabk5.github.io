#include <stdio.h>
#include <string.h>

static long g_cmp, g_back;

/* ---------- textbook, 1-based ---------- */
void GetNext(const char *t, int *next) {
    int m = (int)strlen(t);
    int i = 1, j = 0;
    next[1] = 0;
    while (i < m) {
        if (j == 0 || t[i - 1] == t[j - 1]) { ++i; ++j; next[i] = j; }
        else j = next[j];
    }
}

void GetNextVal(const char *t, int *nextval) {
    int m = (int)strlen(t);
    int i = 1, j = 0;
    nextval[1] = 0;
    while (i < m) {
        if (j == 0 || t[i - 1] == t[j - 1]) {
            ++i; ++j;
            if (t[i - 1] != t[j - 1]) nextval[i] = j;
            else nextval[i] = nextval[j];
        } else j = nextval[j];
    }
}

int IndexKMP(const char *s, const char *t, const int *next) {
    int i = 1, j = 1;
    int ls = (int)strlen(s), lt = (int)strlen(t);
    while (i <= ls && j <= lt) {
        if (j == 0) { ++i; ++j; continue; }   /* no character to compare */
        ++g_cmp;
        if (s[i - 1] == t[j - 1]) { ++i; ++j; }
        else { j = next[j]; ++g_back; }      /* i never moves back */
    }
    if (j > lt) return i - lt;
    return 0;
}

int BF(const char *s, const char *t) {
    int i = 1, j = 1;
    int ls = (int)strlen(s), lt = (int)strlen(t);
    while (i <= ls && j <= lt) {
        ++g_cmp;
        if (s[i - 1] == t[j - 1]) { ++i; ++j; }
        else { i = i - j + 2; j = 1; ++g_back; }
    }
    if (j > lt) return i - lt;
    return 0;
}

static void ShowNext(const char *t) {
    int next[64], nextval[64];
    int m = (int)strlen(t);
    GetNext(t, next);
    GetNextVal(t, nextval);
    printf("  t = %-12s j      :", t);
    for (int i = 1; i <= m; ++i) printf("%3d", i);
    printf("\n  %-19s t[j]   :", "");
    for (int i = 1; i <= m; ++i) printf("%3c", t[i - 1]);
    printf("\n  %-19s next   :", "");
    for (int i = 1; i <= m; ++i) printf("%3d", next[i]);
    printf("\n  %-19s nextval:", "");
    for (int i = 1; i <= m; ++i) printf("%3d", nextval[i]);
    printf("\n\n");
}

int main(void) {
    int next[64], nextval[64];

    printf("=== next arrays (1-based, next[1] = 0) ===\n");
    ShowNext("abaabcac");
    ShowNext("aaab");
    ShowNext("ababaaaba");

    struct { const char *s, *t; } cases[] = {
        { "ababcabcacbab", "abcac" },
        { "aaaaaaaaab",    "aaab" },
        { "aaaaaaaaaaaaaaaaaaaaab", "aaaaab" },
    };

    printf("=== BF vs KMP on the same inputs (cmp / backtrack) ===\n");
    printf("  %-24s %-7s %-5s %-11s %s\n", "s", "t", "pos", "BF", "KMP");
    for (unsigned k = 0; k < sizeof cases / sizeof cases[0]; ++k) {
        GetNext(cases[k].t, next);
        g_cmp = 0; g_back = 0;
        int pos = BF(cases[k].s, cases[k].t);
        long bf_c = g_cmp, bf_b = g_back;
        g_cmp = 0; g_back = 0;
        IndexKMP(cases[k].s, cases[k].t, next);
        printf("  %-24s %-7s %-5d %ld/%-8ld %ld/%ld\n", cases[k].s, cases[k].t, pos,
               bf_c, bf_b, g_cmp, g_back);
    }

    struct { const char *s, *t; } nv[] = {
        { "aaabaaaab", "aaaab" },
        { "aaaaaaaaaaaaaaaaaaaaab", "aaaaab" },
    };
    printf("\n=== next vs nextval ===\n");
    for (unsigned k = 0; k < sizeof nv / sizeof nv[0]; ++k) {
        GetNext(nv[k].t, next);
        GetNextVal(nv[k].t, nextval);
        g_cmp = 0; g_back = 0;
        int p1 = IndexKMP(nv[k].s, nv[k].t, next);
        long c1 = g_cmp, b1 = g_back;
        g_cmp = 0; g_back = 0;
        IndexKMP(nv[k].s, nv[k].t, nextval);
        printf("  %-24s %-7s pos %d  next %ld/%ld  nextval %ld/%ld\n",
               nv[k].s, nv[k].t, p1, c1, b1, g_cmp, g_back);
    }
    return 0;
}
