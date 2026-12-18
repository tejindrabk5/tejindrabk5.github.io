#include <stdio.h>

#define N 10

/* ---------- version 1: front == rear means both empty and full ---------- */
typedef struct { int data[N]; int front, rear; } BadQueue;

void BQ_Init(BadQueue *Q)  { Q->front = Q->rear = 0; }
int  BQ_Empty(BadQueue *Q) { return Q->front == Q->rear; }
int  BQ_Full(BadQueue *Q)  { return Q->front == Q->rear; }   /* same as above */

void BQ_Push(BadQueue *Q, int e) {
    if (BQ_Full(Q)) {
        printf("  push %d rejected: FULL\n", e);
        return;
    }
    Q->data[Q->rear] = e;
    Q->rear = (Q->rear + 1) % N;
}
int BQ_Pop(BadQueue *Q, int *e) {
    if (BQ_Empty(Q)) {
        printf("  pop rejected: EMPTY\n");
        return 0;
    }
    *e = Q->data[Q->front];
    Q->front = (Q->front + 1) % N;
    return 1;
}

/* ---------- version 2: give up one slot, front == rear means empty only ---------- */
typedef struct { int data[N]; int front, rear; } Queue;

void Q_Init(Queue *Q)   { Q->front = Q->rear = 0; }
int  Q_Empty(Queue *Q)  { return Q->front == Q->rear; }
int  Q_Full(Queue *Q)   { return (Q->rear + 1) % N == Q->front; }
int  Q_Length(Queue *Q) { return (Q->rear - Q->front + N) % N; }

int Q_Push(Queue *Q, int e) {
    if (Q_Full(Q)) return 0;
    Q->data[Q->rear] = e;
    Q->rear = (Q->rear + 1) % N;
    return 1;
}
int Q_Pop(Queue *Q, int *e) {
    if (Q_Empty(Q)) return 0;
    *e = Q->data[Q->front];
    Q->front = (Q->front + 1) % N;
    return 1;
}

int main(void) {
    printf("=== version 1: front == rear used as empty AND full ===\n");
    BadQueue B;
    BQ_Init(&B);
    for (int i = 1; i <= 3; ++i) BQ_Push(&B, i);
    printf("  ... the other 7 behave the same\n");
    printf("  front=%d rear=%d\n", B.front, B.rear);
    printf("  is_empty: %s   is_full: %s\n",
           BQ_Empty(&B) ? "yes" : "no", BQ_Full(&B) ? "yes" : "no");
    int e = 0;
    BQ_Pop(&B, &e);
    printf("  -> nothing ever went in, yet it is empty and full at once\n");

    printf("\n=== version 2: one slot sacrificed (capacity 9) ===\n");
    Queue Q;
    Q_Init(&Q);
    printf("  %-8s %-6s %-6s %-8s %s\n", "op", "front", "rear", "length", "result");

    for (int i = 1; i <= 9; ++i) {
        int ok = Q_Push(&Q, i);
        printf("  %-8s %-6d %-6d %-8d %s\n", "push", Q.front, Q.rear, Q_Length(&Q),
               ok ? "ok" : "REJECTED (full)");
    }
    Q_Push(&Q, 10);
    printf("  %-8s %-6d %-6d %-8d %s\n", "push", Q.front, Q.rear, Q_Length(&Q), "REJECTED (full)");

    for (int i = 0; i < 4; ++i) {
        Q_Pop(&Q, &e);
        printf("  %-8s %-6d %-6d %-8d got %d\n", "pop", Q.front, Q.rear, Q_Length(&Q), e);
    }
    for (int i = 10; i <= 13; ++i) {
        int ok = Q_Push(&Q, i);
        printf("  %-8s %-6d %-6d %-8d %s\n", "push", Q.front, Q.rear, Q_Length(&Q),
               ok ? "ok (wrapped)" : "REJECTED (full)");
    }

    printf("  drain: ");
    while (Q_Pop(&Q, &e)) printf("%d ", e);
    printf("\n");

    printf("\n=== why the +N in Q_Length? ===\n");
    printf("  (-3) %% 10        = %d\n", (-3) % 10);
    printf("  (-3 + 10) %% 10   = %d\n", (-3 + 10) % 10);
    int f = 8, r = 1;
    printf("  front=8 rear=1: (r-f)%%N = %d   (r-f+N)%%N = %d\n",
           (r - f) % N, (r - f + N) % N);
    return 0;
}
