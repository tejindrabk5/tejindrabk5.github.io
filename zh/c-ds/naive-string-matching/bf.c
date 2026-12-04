#include <stdio.h>
#include <string.h>
#include <time.h>

static long g_cmp;

/* textbook BF: i and j both go back when a mismatch happens */
int BF(const char *s, const char *t) {
    int i = 1, j = 1;
    int ls = (int)strlen(s), lt = (int)strlen(t);
    while (i <= ls && j <= lt) {
        ++g_cmp;
        if (s[i - 1] == t[j - 1]) { ++i; ++j; }
        else { i = i - j + 2; j = 1; }      /* i backtracks to the next start */
    }
    if (j > lt) return i - lt;              /* 1-based position in s */
    return 0;
}

int main(void) {
    struct { const char *s, *t, *note; } cases[] = {
        { "ababcabcacbab", "abcac",  "textbook example" },
        { "aaaaaaaaab",    "aaab",   "long run of a's, fails at the last char" },
        { "aaaaaaaaaaaaaaaaaaaaab", "aaaaab", "same shape, longer" },
        { "hello world",   "world",  "ordinary hit" },
        { "hello world",   "wor1d",  "one char off" },
    };

    printf("%-30s %-8s %-4s %-6s %s\n", "text s", "pattern", "pos", "cmp", "note");
    for (unsigned k = 0; k < sizeof cases / sizeof cases[0]; ++k) {
        g_cmp = 0;
        int pos = BF(cases[k].s, cases[k].t);
        printf("%-30s %-8s %-4d %-6ld %s\n",
               cases[k].s, cases[k].t, pos, g_cmp, cases[k].note);
    }

    printf("\nworst-case growth (s = a^(n-1)b, t = a^(m-1)b):\n");
    printf("  %-4s %-4s %-6s %-6s %s\n", "n", "m", "n*m", "cmp", "cmp/(n*m)");
    const char *tails[] = { "ab", "aaab", "aaaaaaab", "aaaaaaaaaaaaab" };
    for (int p = 0; p < 4; ++p) {
        int m = (int)strlen(tails[p]);
        char s[64];
        int n = 4 * m;
        for (int i = 0; i < n - 1; ++i) s[i] = 'a';
        s[n - 1] = 'b'; s[n] = '\0';
        g_cmp = 0;
        BF(s, tails[p]);
        printf("  %-4d %-4d %-6d %-6ld %.2f\n", n, m, n * m, g_cmp,
               (double)g_cmp / (n * m));
    }

    static char big[4200];
    for (int i = 0; i < 4000; ++i) big[i] = 'a';
    big[4000] = 'b'; big[4001] = '\0';

    clock_t t0 = clock();
    g_cmp = 0;
    int p1 = BF(big, "aaaaab");
    double ms1 = 1000.0 * (double)(clock() - t0) / CLOCKS_PER_SEC;

    t0 = clock();
    const char *hit = strstr(big, "aaaaab");
    double ms2 = 1000.0 * (double)(clock() - t0) / CLOCKS_PER_SEC;

    printf("\n4000 a's + b, pattern aaaaab:\n");
    printf("  BF     pos %-4d  %ld comparisons   %.3f ms\n", p1, g_cmp, ms1);
    printf("  strstr pos %-4ld  (counter is inside libc) %.3f ms\n",
           hit ? (long)(hit - big) + 1 : 0L, ms2);
    return 0;
}
