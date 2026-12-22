#include <stdio.h>
#include <stdlib.h>
/* 9.2.2 B-树：3 阶（每个结点最多 2 个关键字），插入 + 分裂 + 查找 */
#define M 3                      /* 阶 m：最多 m-1 个关键字，m 个孩子 */
typedef struct Node {
    int n;                       /* 当前关键字个数 */
    int k[M];                    /* 关键字，k[0..n-1] */
    struct Node *c[M + 1];       /* 孩子，c[0..n] */
} Node;
static Node *root;
static int splits = 0;
static Node *new_node(void) {
    Node *p = malloc(sizeof(Node)); int i;
    p->n = 0;
    for (i = 0; i <= M; i++) p->c[i] = NULL;
    return p;
}
/* 在子树里找 key 该去的位置（返回 -1 表示找到了，*pos 给出下标） */
static int find_pos(Node *p, int key) {
    int i = 0;
    while (i < p->n && key > p->k[i]) i++;
    return (i < p->n && key == p->k[i]) ? -1 : i;
}
static int search(Node *p, int key, int *cmp) {
    while (p) {
        int i = find_pos(p, key);
        (*cmp)++;
        if (i < 0) return 1;
        p = p->c[i];
    }
    return 0;
}
/* 插入：返回分裂出来的“上移关键字”，*up 是新右兄弟 */
static int insert(Node *p, int key, Node **up) {
    int i, j, pos;
    *up = NULL;
    if (!p) return key;                       /* 空树：直接把 key 上交 */
    pos = find_pos(p, key);
    if (pos < 0) return -1;                   /* 已存在 */
    if (!p->c[pos]) {                         /* 叶子：直接插 */
        for (j = p->n; j > pos; j--) p->k[j] = p->k[j - 1];
        p->k[pos] = key; p->n++;
    } else {
        int mid = insert(p->c[pos], key, up);
        if (mid < 0) return -1;
        if (!*up) return -1;                  /* 下层没分裂 */
        for (j = p->n; j > pos; j--) { p->k[j] = p->k[j - 1]; p->c[j + 1] = p->c[j]; }
        p->k[pos] = mid; p->c[pos + 1] = *up; p->n++; *up = NULL;
    }
    if (p->n < M) return -1;                  /* 没满，不用分裂 */
    /* 分裂：中间关键字上移 */
    splits++;
    Node *r = new_node();
    int midk = p->k[M / 2];
    r->n = M - 1 - M / 2;
    for (i = 0; i < r->n; i++) r->k[i] = p->k[M / 2 + 1 + i];
    for (i = 0; i <= r->n; i++) r->c[i] = p->c[M / 2 + 1 + i];
    p->n = M / 2;
    for (i = p->n + 1; i <= M; i++) p->c[i] = NULL;
    *up = r;
    return midk;
}
static void add(int key) {
    Node *up = NULL;
    int mid = insert(root, key, &up);
    if (mid >= 0 && up) {                     /* 根分裂：长高一层 */
        Node *nr = new_node();
        nr->k[0] = mid; nr->c[0] = root; nr->c[1] = up; nr->n = 1;
        root = nr;
        printf("  插入 %2d → 根分裂，树高 +1\n", key);
    } else printf("  插入 %2d\n", key);
}
static void dump(Node *p, int lv) {
    int i;
    if (!p) return;
    printf("  ");
    for (i = 0; i < lv; i++) printf("    ");
    printf("[");
    for (i = 0; i < p->n; i++) printf("%d%s", p->k[i], i + 1 < p->n ? "|" : "");
    printf("]\n");
    for (i = 0; i <= p->n; i++) dump(p->c[i], lv + 1);
}
int main(void) {
    int keys[] = {45, 24, 53, 90, 3, 37, 50, 61, 70, 100};
    int i, cmp;
    root = new_node();
    printf("3 阶 B-树，结点最多 2 个关键字\n");
    for (i = 0; i < 10; i++) add(keys[i]);
    printf("\n树形（缩进表示层）：\n"); dump(root, 0);
    printf("\n分裂次数 %d，树高变化看缩进层数\n", splits);
    printf("\n查找：\n");
    int q[] = {37, 61, 99};
    for (i = 0; i < 3; i++) {
        cmp = 0;
        if (search(root, q[i], &cmp)) printf("  %3d：找到，访问 %d 个结点\n", q[i], cmp);
        else printf("  %3d：没找到，访问 %d 个结点\n", q[i], cmp);
    }
    printf("\nB-树的规矩：每个结点存多个关键字以便一次 I/O 读一大块，\n");
    printf("关键字 n 个则孩子 n+1 个，所有叶子在同一层——这三条保证了树高是 log_m(n)。\n");
    return 0;
}
