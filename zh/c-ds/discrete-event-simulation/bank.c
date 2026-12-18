#include <stdio.h>
/* 3.5 离散事件模拟：单窗口银行，按时间顺序处理到达/离开事件 */
#define NC 20
static unsigned seed = 20261208;
/* 自己写 LCG：不同平台 rand() 实现不同，要可复现就不能用 rand */
static int rnd_range(int lo, int hi) {
    seed = seed * 1103515245u + 12345u;
    return lo + (int)((seed >> 16) % (unsigned)(hi - lo + 1));
}
typedef struct { int arrive, service, start, finish, wait; } Cust;
typedef struct { int q[NC]; int head, tail; } Queue;
static void qinit(Queue *q) { q->head = q->tail = 0; }
static void qpush(Queue *q, int v) { q->q[q->tail++] = v; }
static int qpop(Queue *q) { return q->q[q->head++]; }
static int qempty(Queue *q) { return q->head == q->tail; }
int main(void) {
    Cust c[NC]; Queue q;
    int i, now = 0, busy_until = 0, maxq = 0, total_wait = 0, idle = 0;
    qinit(&q);
    /* 第 1 步：先把 20 个客户的到达时刻和服务时长造出来 */
    c[0].arrive = 0;
    for (i = 1; i < NC; i++) c[i].arrive = c[i - 1].arrive + rnd_range(2, 14);
    for (i = 0; i < NC; i++) c[i].service = rnd_range(2, 10);
    printf("客户  到达  服务  开始  离开  等待\n");
    /* 第 2 步：事件循环。两个“事件源”：下一位到达、当前客户离开 */
    for (i = 0, now = 0; i < NC || !qempty(&q); ) {
        if (qempty(&q) && i < NC && now < c[i].arrive) {
            idle += c[i].arrive - now;                 /* 柜台空转 */
            now = c[i].arrive;
        }
        while (i < NC && c[i].arrive <= now) {         /* 同一时刻到达的都入队 */
            qpush(&q, i);
            if (q.tail - q.head > maxq) maxq = q.tail - q.head;
            i++;
        }
        if (!qempty(&q) && busy_until <= now) {        /* 柜台空，接一位 */
            int k = qpop(&q);
            c[k].start = now;
            c[k].wait = now - c[k].arrive;
            c[k].finish = now + c[k].service;
            busy_until = c[k].finish;
            total_wait += c[k].wait;
            printf("%4d %5d %5d %5d %5d %5d\n", k + 1, c[k].arrive, c[k].service,
                   c[k].start, c[k].finish, c[k].wait);
        }
        now = busy_until;                              /* 跳到下一个事件时刻 */
        if (i < NC && now > c[i].arrive && qempty(&q)) now = c[i].arrive;
    }
    printf("\n平均等待 %.2f 分钟，最长队列 %d 人，空转 %d 分钟\n",
           (double)total_wait / NC, maxq, idle);
    printf("营业时长 %d 分钟，柜台利用率 %.1f%%\n",
           busy_until, 100.0 * (busy_until - idle) / busy_until);
    printf("\n离散事件模拟的骨架只有三步：造事件 → 每次取最早的事件 → 处理时可能再生新事件。\n");
    printf("这里只有“到达”和“离开”两种事件，队列负责把先到的人排在前面。\n");
    return 0;
}
