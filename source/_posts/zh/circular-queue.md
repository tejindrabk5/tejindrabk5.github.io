---
title: "3.4 循环队列：为什么非要白白空一格"
date: 2026-11-05 21:25:00
tags: [C, 数据结构, 队列, 循环队列, 取模, 严蔚敏]
categories: [C 数据结构]
---

循环队列这段，课本最让人别扭的一句话是"为区分队空和队满，通常少用一个元素空间"。

第一次读到这里我的反应是：凭什么浪费一格？数组是我开的，容量 10 就只能装 9 个，这不是浪费是什么。

于是我按直觉写了一版，想证明不浪费也行。

## 按直觉写的版本，一个元素都进不去

`front == rear` 是空队列的标志，这个没错。既然队满的时候 rear 绕一圈追上 front，也是 `front == rear`——那就用它判满吧。

```c
int BQ_Empty(BadQueue *Q) { return Q->front == Q->rear; }
int BQ_Full(BadQueue *Q)  { return Q->front == Q->rear; }   /* same as above */
```

跑起来：

```
=== version 1: front == rear used as empty AND full ===
  push 1 rejected: FULL
  push 2 rejected: FULL
  push 3 rejected: FULL
  ...
  front=0 rear=0
  is_empty: yes   is_full: yes
  pop rejected: EMPTY
```

初始化的时候 `front` 和 `rear` 都是 0，两个条件同时成立。所以这个队列从出生那一刻起就是"既空又满"：进不去，也出不来。

这不算什么深刻的 bug，但它说明了一件事：**空和满在"只看指针位置"的视角下确实是同一个状态**，不是我想不想浪费的问题，是信息不够。

## 于是要么多存一点信息，要么少存一个元素

有三条路：

1. 少用一个元素空间，`(rear + 1) % N == front` 判满——课本的做法，代价是容量 N-1。
2. 加一个 `count` 字段，入队 ++、出队 --，判空 `count == 0`、判满 `count == N`，容量不打折。
3. 加一个 `tag` 标记，记录"最后一次操作是入队还是出队"，也能区分。

我选了课本的 1。理由很土：`count` 和 `tag` 都要在每次入队出队时多维护一个变量，多一个可能忘记维护的地方；而"少一格"是编译期就定死的事实，永远不会写错。第十个元素进不去这件事，`Q_Full` 会老老实实告诉你，不会有静默的错。

代价也确实存在——容量 10 的数组只能放 9 个。如果你的场景对内存特别敏感（比如嵌入式里的串口缓冲区），那 `count` 版本更值，这属于取舍，不是对错。

## 跑一遍看指针怎么绕

容量 9，先塞满，再出 4 个、进 4 个，盯着 front 和 rear：

![Terminal：两个版本的完整输出，front/rear 在 push、pop 之间如何移动](/images/c-ds/circular-queue/02-terminal-run.png)

```
  op       front  rear   length   result
  push     0      9      9        ok
  push     0      9      9        REJECTED (full)
  pop      1      9      8        got 1
  ...
  pop      4      9      5        got 4
  push     4      0      6        ok (wrapped)
  push     4      1      7        ok (wrapped)
  push     4      2      8        ok (wrapped)
  push     4      3      9        ok (wrapped)
  drain: 5 6 7 8 9 10 11 12 13
```

`rear` 从 9 走到 0 的那一下就是环绕，`% N` 把它拉回来了。整个队列的实际内容是 `5 6 7 8 9 10 11 12 13` —— 前 4 个出掉的正是 1~4，新进来的 10~13 接在尾巴上，顺序没乱。

## 那个 `+ N` 不是装饰

`Q_Length` 我写的是：

```c
int Q_Length(Queue *Q) { return (Q->rear - Q->front + N) % N; }
```

一开始我写的是 `(rear - front) % N`，看起来更干净。它只在一种情况下出错：`rear` 已经绕回前面去了，比如 front=8、rear=1，这时候差值是个负数。

C 的 `%` 对负数不做数学上的"取模"，它保留符号：

```
  (-3) % 10        = -3
  (-3 + 10) % 10   = 7
  front=8 rear=1: (r-f)%N = -7   (r-f+N)%N = 3
```

所以长度会返回 -7。这个值拿去当循环上限、当 `memcpy` 的长度、当 `for` 的次数，都是灾难。补一个 `+ N` 就够，因为 `rear - front` 最小也只会到 `-(N-1)`，加上 N 一定回正。

![Xcode：两个版本的定义并排，上面是错的判满，下面是牺牲一格后的写法](/images/c-ds/circular-queue/01-xcode-queue.png)

这种"差一位"的坑在数据结构里到处都是（顺序表的下标、链表的哨兵、KMP 的 next 数组都是从 0 还是从 1 开始的争论），后面写 KMP 的时候还会再撞一次。

## 下一篇

4.2 串的模式匹配。BF 算法本身没什么好讲的，我打算把重点放在"为什么它慢"——用一个刻意构造的串，让指针回退的次数直接打出来。

---

**复现**：[queue.c](/c-ds/circular-queue/queue.c)、[run.sh](/c-ds/circular-queue/run.sh)。