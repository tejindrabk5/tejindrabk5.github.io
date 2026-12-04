---
title: "4.2 朴素的模式匹配：那行 i = i - j + 2 到底怎么来的"
date: 2026-11-08 22:00:00
tags: [C, 数据结构, 串, BF算法, 严蔚敏]
categories: [C 数据结构]
---

严格说，这一节的算法没有任何技巧。它就是两个指针从头比到尾，不一样了就把模式串挪一格，重来。

我第一次读的时候卡在一行上：

```c
else { i = i - j + 2; j = 1; }
```

`j = 1` 好理解，失配了模式串从头开始。但 `i - j + 2` 是什么？为什么是 2？

## 那行是给 1-based 下标擦屁股

课本的串是 1-based：`s[1..n]`、`t[1..m]`。假设这次匹配是从 `s` 的第 `k` 个字符开始的，现在走到 `s[i]` 和 `t[j]` 比。因为同步前进，`i - j` 恰好等于 `k - 1`。

下一个候选起点是 `k + 1`，也就是 `i - j + 2`。

如果用 0-based，同一件事写成 `i = i - j + 1`。就这一个字符的差别，让你觉得这行代码像黑魔法。我把两种写法都跑了一遍，结果完全一致，只是下标不同。

## 用计数器把它变成可数的东西

课本只告诉你"这个算法最坏是 O(n*m)"，不给数字。我加了个 `g_cmp`，每次字符比较 +1：

![Xcode：BF 主函数与 g_cmp 计数器](/images/c-ds/naive-string-matching/01-xcode-bf.png)

![Terminal：五组用例 + 最坏情况增长 + 4000 字符对照](/images/c-ds/naive-string-matching/02-terminal-run.png)

```
text s                         pattern  pos  cmp    note
ababcabcacbab                  abcac    6    16     textbook example
aaaaaaaaab                     aaab     7    28     long run of a's, fails at the last char
aaaaaaaaaaaaaaaaaaaaab         aaaaab   17   102    same shape, longer
hello world                    world    7    11     ordinary hit
hello world                    wor1d    0    14     one char off
```

课本那道经典例子 16 次比较，`abcac` 在 6 号位置命中。这个数字我手算过一遍，是对的：前 5 个起点里有 3 个是"第一个字符就不等"，一个比了 2 次，一个比了 5 次，最后一个起点一次比完 5 个。

## 全是 a 的串才是它的地狱

`s = a^(n-1) b`，`t = a^(m-1) b`（比如 `aaaaaaaab` 找 `aaab`），是 BF 的经典最坏输入：每个起点都要比到 `t` 的最后一个字符才发现不对，然后退回起点旁边一格。

```
  n    m    n*m    cmp    cmp/(n*m)
  8    2    16     14     0.88
  16   4    64     52     0.81
  32   8    256    200    0.78
  56   14   784    602    0.77
```

实测和 `n*m` 差不到 25%，说明常数很小、量级就是乘积。**乘积意味着长度翻倍，代价翻四倍**。字符串一到万级，这就不是"慢一点"的问题了。

顺手做个 4000 字符的：

```
4000 a's + b, pattern aaaaab:
  BF     pos 3996   23976 comparisons   0.046 ms
  strstr pos 3996   (counter is inside libc) 0.016 ms
```

`23976` 就是 3996 个起点 × 6 次比较，几乎精确。

这里得说清楚：`strstr` 快三倍，**不是**因为它是"优化过的 BF"，macOS 的 libc 里跑的是两字符跳转那一类算法（Boyer-Moore-Horspool 的变种）。拿它当 BF 的对照组可以，当"BF 的改进版"就错了。

## 写测试的时候自己也翻车了一次

第一版这段对照我是这么写的：

```c
g_cmp = 0;
const char *hit = strstr(big, "aaaaab");
printf("BF on 4000 a's + b : %ld comparisons\n", g_cmp);
```

输出是 `0 comparisons`。

我盯着看了半分钟以为是计数器没初始化，后来才反应过来：`g_cmp` 是我自己 `BF()` 里的变量，`strstr` 根本不知道它存在。那一行打印的是"我调用了一个完全没碰过计数器的函数，然后问它数了几次"。

改成先调 `BF()` 拿数字，再单独测 `strstr` 的时间，才有上面那两行。

## 这一节其实是给 4.3 挖坑

BF 的毛病不在实现细节，在策略：**每次失配，它把已经比对成功的部分全扔了**。

`aaaaaaaab` 找 `aaab`，前三次比较明明已经确认"这里有连续的 aaa"，失配之后却退回去从下一个 `a` 重新确认一遍。人类做这件事不会这么干，你会记住"前面已经有三个 a 了，直接从第四个开始"。

KMP 干的就是这件事——把"前面已经匹配了多少"变成一张表存下来，失配时 `i` 不动、`j` 退到表里指定的位置。

下一篇我打算把 next 数组一步步算出来，并且故意用课本那种 `next[1] = 0` 的写法，看看它在 C 里到底好不好用。

---

**复现**：[bf.c](/c-ds/naive-string-matching/bf.c)、[run.sh](/c-ds/naive-string-matching/run.sh)。改 `g_cmp` 的初值位置就能看到不同口径的计数，别问我怎么知道的。