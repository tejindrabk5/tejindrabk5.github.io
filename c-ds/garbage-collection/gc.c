#include <stdio.h>
#include <string.h>
/* 8.5 无用单元收集：标记-清除 vs 引用计数，两条环证明后者收不掉 */
#define NOBJ 8
typedef struct { int id; int mark; int rc; int nref; int ref[3]; } Obj;
static Obj heap[NOBJ];
static int reach[NOBJ];          /* 根集合：1 表示从这里可达 */
static void init(void) {
    int i;
    /* 0→1,2  1→3  2→4  3→5  4→5  5→6  6→7  7→1（最后一条成环） */
    int refs[NOBJ][3] = {{1,2,-1},{3,-1,-1},{4,-1,-1},{5,-1,-1},
                         {5,-1,-1},{6,-1,-1},{7,-1,-1},{1,-1,-1}};
    for (i = 0; i < NOBJ; i++) {
        int j; heap[i].id = i; heap[i].mark = 0; heap[i].rc = 0;
        heap[i].nref = 0;
        for (j = 0; j < 3 && refs[i][j] >= 0; j++) heap[i].ref[heap[i].nref++] = refs[i][j];
    }
}
static void add_rc(void) {         /* 重建引用计数 */
    int i, j;
    for (i = 0; i < NOBJ; i++) heap[i].rc = 0;
    for (i = 0; i < NOBJ; i++)
        for (j = 0; j < heap[i].nref; j++) heap[heap[i].ref[j]].rc++;
}
static void mark(int id) {
    int j;
    if (id < 0 || id >= NOBJ || heap[id].mark) return;
    heap[id].mark = 1;
    for (j = 0; j < heap[id].nref; j++) mark(heap[id].ref[j]);
}
static void detail(const char *tag) {
    int i, j;
    printf("  %s\n", tag);
    printf("    对象: ");
    for (i = 0; i < NOBJ; i++) printf(" %d(rc=%d,m=%d)", i, heap[i].rc, heap[i].mark);
    printf("\n    指针: ");
    for (i = 0; i < NOBJ; i++) {
        printf(" %d→", i);
        for (j = 0; j < heap[i].nref; j++) printf("%d%s", heap[i].ref[j], j + 1 < heap[i].nref ? "," : "");
    }
    printf("\n");
}
int main(void) {
    int i, collected, still = 0;
    init();
    reach[0] = 1;                                   /* 全局变量 0 号对象，是唯一的根 */
    add_rc();
    detail("场景 1：根只有 0，环 1→3→5→6→7→1 挂在 0 下面，全部可达");
    for (i = 0; i < NOBJ; i++) heap[i].mark = 0;
    mark(0);
    collected = 0;
    for (i = 0; i < NOBJ; i++) if (!heap[i].mark) collected++;
    printf("  标记-清除：标记 %d 个，回收 %d 个（这次没有垃圾）\n\n", NOBJ - collected, collected);
    /* 断开 0 的两个指针：整条链加上环都变成垃圾 */
    printf("场景 2：把 0 的两条出边切断（模拟 0 被置空），1..7 全部不可达\n");
    heap[0].nref = 0;
    add_rc();
    for (i = 0; i < NOBJ; i++) heap[i].mark = 0;
    mark(0);
    collected = 0;
    for (i = 0; i < NOBJ; i++) if (!heap[i].mark) collected++;
    printf("  标记-清除：标记 %d 个，回收 %d 个\n", NOBJ - collected, collected);
    for (i = 1; i < NOBJ; i++) if (heap[i].rc > 0) still++;
    printf("  引用计数：仍有 %d 个对象 rc > 0（环里互相引用，谁都等对方先释放）\n", still);
    printf("  环上 rc：");
    for (i = 1; i < NOBJ; i++) printf(" %d:%d", i, heap[i].rc);
    printf("\n");
    printf("\n这就是引用计数的死穴：环。标记法从根出发“摸一遍”，摸不到的全是垃圾，\n");
    printf("环再紧也逃不过——因为它判断的是“有没有路从根走到这里”，不是“有没有人指我”。\n");
    printf("\n代价：标记要遍历所有可达对象并暂停程序（stop-the-world），\n");
    printf("清除要扫整个堆；而且 C 里没法自动找回“根”（栈上的指针编译器不收），\n");
    printf("所以 C 只能手动 free，GC 是 Java/Go/Python 才有的事。\n");
    return 0;
}
