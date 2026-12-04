#include <stdio.h>

static long g_moves;

static void Show(const char *tag, const int *a, int n) {
    printf("  %-14s", tag);
    for (int i = 0; i < n; ++i) printf("%4d", a[i]);
    printf("\n");
}

static int IsHeap(const int *a, int n) {
    for (int i = 0; i < n; ++i) {
        int c = 2 * i + 1;
        if (c < n && a[c] > a[i]) return 0;
        if (c + 1 < n && a[c + 1] > a[i]) return 0;
    }
    return 1;
}

static int IsSorted(const int *a, int n) {
    for (int i = 1; i < n; ++i) if (a[i - 1] > a[i]) return 0;
    return 1;
}

/* 0-based: children of i are 2i+1 and 2i+2 */
static void SiftDown(int *a, int i, int n) {
    int key = a[i];
    int c = 2 * i + 1;
    while (c < n) {
        if (c + 1 < n && a[c + 1] > a[c]) ++c;      /* bigger child */
        if (key >= a[c]) break;
        a[i] = a[c];
        ++g_moves;
        i = c;
        c = 2 * i + 1;
    }
    a[i] = key;
}

static void BuildHeap(int *a, int n, int lo) {
    for (int i = lo; i >= 0; --i) SiftDown(a, i, n);
}

int main(void) {
    int base[] = { 49, 38, 65, 1, 76, 13, 27, 99 };
    int n = (int)(sizeof base / sizeof base[0]);
    int a[16];
    for (int i = 0; i < n; ++i) a[i] = base[i];

    Show("input", a, n);

    g_moves = 0;
    BuildHeap(a, n, n / 2 - 1);
    printf("  sift moves while building: %ld\n", g_moves);
    Show("heap", a, n);
    printf("  heap property holds? %s   a[0] is the max: %d\n",
           IsHeap(a, n) ? "yes" : "NO", a[0]);

    printf("\n=== take the max out, one by one ===\n");
    long build_moves = g_moves, swaps = 0;
    for (int end = n - 1; end > 0; --end) {
        int t = a[0]; a[0] = a[end]; a[end] = t;
        ++swaps;
        SiftDown(a, 0, end);
        Show("after swap", a, n);
    }
    printf("  sorted? %s\n", IsSorted(a, n) ? "yes" : "no");
    long sift_moves = g_moves;
    printf("  sift moves: build %ld + take-out %ld = %ld, plus %ld heap-end swaps\n",
           build_moves, sift_moves - build_moves, sift_moves, swaps);
    printf("  a swap-based sift needs 3 assignments per level, %ld here\n",
           sift_moves * 3);
    return 0;
}
