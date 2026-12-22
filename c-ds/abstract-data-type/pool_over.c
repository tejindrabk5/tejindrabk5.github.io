#include <stdio.h>
typedef struct Complex *Cx;
struct Complex { double re, im; };
Cx cx_new(double re, double im) {
    static struct Complex pool[16]; static int n = 0;
    Cx z = &pool[n++ % 16]; z->re = re; z->im = im; return z;
}
void cx_print(Cx z) { printf("(%.3f, %.3fi)\n", z->re, z->im); }
int main(void) {
    Cx keep[20]; int i;
    for (i = 0; i < 20; i++) keep[i] = cx_new(i, -i);
    printf("造了 20 个，回头打印前 5 个：\n");
    for (i = 0; i < 5; i++) { printf("keep[%d] = ", i); cx_print(keep[i]); }
    printf("keep[0] 和 keep[16] 是同一块内存：%d\n", keep[0] == keep[16]);
    return 0;
}
