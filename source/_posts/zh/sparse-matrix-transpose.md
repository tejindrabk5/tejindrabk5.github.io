---
title: "5.2 稀疏矩阵转置：cpot 是怎么算出来的"
date: 2026-11-15 21:50:00
tags: [C, 数据结构, 稀疏矩阵, 三元组, 转置, 严蔚敏]
categories: [C 数据结构]
---

三元组表这个东西很直白：稀疏矩阵里非零元素少，那就只存 `(行, 列, 值)`，按行优先排好。

麻烦的是转置。常规矩阵转置是 `T[j][i] = M[i][j]`，两个循环就完了。三元组表没有 `[j][i]` 这种随机存取，只有一串"按行排好"的三元组。转置之后要的是"按列排好"的顺序——而源表是行序，转置后天然变成列序，得重排。

## 先写最笨的版本，确认结果对不对

笨办法：对 `T` 的每一列 `col`，把源表从头扫一遍，凡是 `j == col` 的就搬过去：

```c
for (int col = 1; col <= M->nu; ++col)
    for (int p = 1; p <= M->tu; ++p)
        if (M->data[p].j == col) { /* copy, transpose indices */ }
```

复杂度是 `nu * tu`。矩阵越大越空，这个乘法越难看。

但笨版本有个好处：**它几乎不可能写错**。我拿它当基准，后面快版本的结果跟它逐个比。

## 快版本的核心是"先数再摆"

快版本的思路可以一句话说完：既然结果是按列有序的，那"第 col 列的第一个元素应该摆在 `T` 的第几个位置"是能提前算出来的。算出来了，每个源元素就知道自己该去哪，一趟就能摆完，不用移动。

`num[col]`：第 `col` 列有几个非零元。
`cpot[col]`：第 `col` 列的第一个元素在 `T` 里的下标。

![Xcode：TransposeFast 的两个循环，以及下面那份忘了 ++cpot[col] 的版本](/images/c-ds/sparse-matrix-transpose/01-xcode-transpose.png)

代码是这样的：

```c
for (int t = 1; t <= M->tu; ++t) ++num[M->data[t].j];

cpot[1] = 1;
for (int col = 2; col <= M->nu; ++col)
    cpot[col] = cpot[col - 1] + num[col - 1];
```

这就是个前缀和。`cpot[col]` 等于"前面所有列的元个数之和 + 1"。因为下标从 1 开始，所以加 1 而不是加 0——又是那个 1-based 的麻烦。

实测表：

```
  col      1   2   3   4   5   6   7
  num      2   2   2   1   0   1   0
  cpot     1   3   5   7   8   8   9
```

第 4 列 `num = 1`，`cpot = 7`：说明第 4 列那一个元素要摆在 `T[7]`。第 5 列 `num = 0`，`cpot` 还是 8，因为它没元素，位置直接被第 6 列占了。

注意 `cpot[5] = cpot[6] = 8` 这个现象：**空列会让连续的 cpot 值相等**。这不是 bug，是"没有元素就不用占位置"。

## 摆的时候 cpot 是会被改掉的

```c
for (int p = 1; p <= M->tu; ++p) {
    int col = M->data[p].j;
    int q = cpot[col];
    T->data[q] = ...;
    ++cpot[col];          /* 关键这一行 */
}
```

`cpot[col]` 在这里当"游标"用：第 `col` 列放进去一个，游标就往后挪一格，下一个同列的元素自然落在下一格。所以循环结束后 `cpot` 已经不再是最初那张表了——它是被消耗掉的。

这一点课本没强调，但很重要：**`cpot` 是一次性的**。如果你在两个循环之间打印一次、循环后再打印一次，会看到数字全变了。

## 忘了那一行，结果会很安静地错

我把 `++cpot[col]` 注释掉，其余一字不改：

```
=== same code without ++cpot[col] ===
  T (buggy) triples:
    [1] (1,6) = 15
    [2] (0,0) = 0
    [3] (2,5) = 18
    [4] (0,0) = 0
    [5] (3,4) = 24
    [6] (0,0) = 0
    [7] (4,6) = -7
    [8] (6,3) = 14
  wrote 8 triples, only 5 slots actually hold a value
```

同一个 `q` 被同列的每个元素反复覆盖，`T` 里有三个位置是空的（我给 `T` 做了零初始化，否则就是未定义值）。程序不崩、不报错、`tu = 8` 看着也正常，但**有 3 个非零元凭空消失**。

这是稀疏矩阵这块最容易出事的地方：所有下标都是算出来的，算错一格不会越界，只会写错地方。越界反而好查——`-fsanitize=address` 一跑就报。

## 一次运行，三个结论

![Terminal：源三元组、num/cpot 表、转置结果、漏掉自增后的错误结果](/images/c-ds/sparse-matrix-transpose/02-terminal-run.png)

```
  slow vs fast: identical
  placed 8 nonzeros, 8 of them landed in a different slot index
```

`slow vs fast: identical` 这行是我加的断言式比较，逐字段比两个结果。它现在是我改代码之后第一眼要看的东西——快慢两种实现互为对照，比人眼对矩阵靠谱。

`8 of them landed in a different slot index` 说明快版本里**没有一个元素留在原位**：源是行序、目标是列序，全都要挪。所以"快"不是靠少搬，是靠**每一趟就知道搬到哪**，一次性落位，不做插入排序那种反复挪动。

## 下一篇

6.3 二叉树的遍历。那节要写递归和非递归两版，正好把 3.3 的手写栈搬过来用——顺便看看把汉诺塔的 `Frame` 换成二叉树结点之后，代码会不会短一点。

---

**复现**：[run.sh](/c-ds/sparse-matrix-transpose/run.sh)、[sparse.c](/c-ds/sparse-matrix-transpose/sparse.c)。把 `TransposeFast` 里的 `++cpot[col];` 删掉再跑，就能看到那 5 个幸存的位置。