#include <stdio.h>
/* 1.3 抽象数据类型：调用方只看操作，不看内部表示 */
typedef struct Complex *Cx;   /* 不透明句柄，调用方拿不到成员 */
Cx   cx_new(double re, double im);
Cx   cx_add(Cx a, Cx b);
void cx_print(Cx z);

#ifdef SCALED
/* 版本二：内部改成“放大 1000 倍的整数”，调用方一行不改 */
struct Complex { long re, im; };
static long sc(double x) { return (long)(x * 1000.0 + (x >= 0 ? 0.5 : -0.5)); }
Cx cx_new(double re, double im) {
    static struct Complex pool[16]; static int n = 0;
    Cx z = &pool[n++ % 16]; z->re = sc(re); z->im = sc(im); return z;
}
Cx cx_add(Cx a, Cx b) { return cx_new((a->re + b->re) / 1000.0, (a->im + b->im) / 1000.0); }
void cx_print(Cx z) { printf("(%.3f, %.3fi)\n", z->re / 1000.0, z->im / 1000.0); }
#else
/* 版本一：内部就是两个 double */
struct Complex { double re, im; };
Cx cx_new(double re, double im) {
    static struct Complex pool[16]; static int n = 0;
    Cx z = &pool[n++ % 16]; z->re = re; z->im = im; return z;
}
Cx cx_add(Cx a, Cx b) { return cx_new(a->re + b->re, a->im + b->im); }
void cx_print(Cx z) { printf("(%.3f, %.3fi)\n", z->re, z->im); }
#endif
int main(void) {
    Cx a = cx_new(1.5, -2.25), b = cx_new(-0.5, 4.0), c = cx_add(a, b);
    printf("a = "); cx_print(a);
    printf("b = "); cx_print(b);
    printf("a+b = "); cx_print(c);
#ifdef SCALED
    printf("内部表示：long 定点，放大 1000 倍\n");
#else
    printf("内部表示：double\n");
#endif
    return 0;
}
