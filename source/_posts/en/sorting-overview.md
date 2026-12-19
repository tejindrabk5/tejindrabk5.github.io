---
title: "10.1 Sorting overview: turning 'stability' into visible output — how selection sort turns 5a 5c 5e into 5c 5a 5e"
date: 2026-12-20 06:40:00
tags: [C, data structures, sorting, stability, textbook]
categories: [C Data Structures]
---

Section 10.1 is the definitions lesson at the head of the chapter and is easy to skip. But it plants one sentence that shapes every later trade-off:

> If records with equal keys keep their relative order before and after sorting, the method is **stable**.

I turned that sentence into something you can look at, using 8 records. The three records with key 5 carry tags `a`, `c`, `e`, and the three records with key 3 carry `b`, `f`, `h`. After sorting, the tags show whether the relative order survived:

```
原始记录（key 相同的看 tag 的先后）：
  原始         5a 3b 5c 2d 5e 3f 1g 3h

1) 直接插入（稳定）：
  排完         1g 2d 3b 3f 3h 5a 5c 5e
     比较 20 次，移动 23 次；三个 5 的 tag 仍是 a,c,e

2) 简单选择（不稳定）：
  排完         1g 2d 3b 3f 3h 5c 5a 5e
     比较 28 次，移动 15 次；注意 tag 顺序变了

3) 计数排序（不比较关键字）：
  排完         1g 2d 3b 3f 3h 5a 5c 5e
     比较 0 次，移动 8 次；tag 仍是 a,c,e
```

**Look at line 2: `5a 5c 5e` came out as `5c 5a 5e`.** The output looks correct — the keys are sorted into `1 2 3 3 3 5 5 5` — but the equal keys were shuffled among themselves. If your test only asserts the key sequence, this bug never surfaces.

![Source in the terminal: tagged records plus insertion, selection, and counting sort](/images/c-ds/sorting-overview/01-terminal-code.png)

## Why selection sort is unstable: all 5 swaps, one by one

```c
for (i = 0; i < n - 1; i++) {
    k = i;
    for (j = i + 1; j < n; j++) if (a[j].key < a[k].key) k = j;
    if (k != i) { t = a[i]; a[i] = a[k]; a[k] = t; g_mov += 3; }
}
```

Each round finds the minimum of the remaining suffix and **swaps it straight into the current slot**. In a scratch copy I printed the 5 swaps:

```
  swap pos0(5a) <-> pos6(1g)
  swap pos1(3b) <-> pos3(2d)
  swap pos2(5c) <-> pos3(3b)
  swap pos3(5c) <-> pos5(3f)
  swap pos4(5e) <-> pos7(3h)
```

The very first swap is the culprit: `5a` is at position 0 and the minimum `1g` is at position 6. Swapping them throws `5a` to position 6, **leaping over `5c` at position 2 and `5e` at position 4 in one move**. `5c` is then shuffled forward by swaps three and four, ending at position 5 — ahead of `5a`. The 5-block finishes as `5c 5a 5e`.

**A single long-distance swap is enough to break stability.** A swap is not order-preserving: when A is sent to the back, every equal element it jumps over is left behind it. The comparison count is fixed at `n(n-1)/2 = 8 × 7 / 2 = 28`, independent of the input; the 15 moves are 5 swaps × 3 assignments, with each swap counted as three moves.

## Why insertion sort is stable: one `>` character

Insertion sort shifts only while `a[j].key > t.key` and stops on equality:

```c
for (j = i - 1; j >= 0 && (g_cmp++, a[j].key > t.key); j--) { a[j + 1] = a[j]; g_mov++; }
```

`>` rather than `>=` is the entire source of stability. Change `>` to `>=` in the scratch copy and the same 8 records come out differently:

```
insert >   : 1g 2d 3b 3f 3h 5a 5c 5e  (比较 20, 移动 23)
insert >=  : 1g 2d 3h 3f 3b 5e 5c 5a  (比较 26, 移动 29)
```

Not only did `5a 5c 5e` reverse into `5e 5c 5a`, `3b 3f 3h` did too: when equal elements are already shifted, a later equal element is inserted in front of earlier ones. Comparisons also rise from 20 to 26 and moves from 23 to 29 — **stability is not free here**; it is exactly the rule "stop at equal", which happens to be the cheaper one.

## Counting sort: 0 comparisons, 8 moves, and the reverse-placement trick

Counting sort ignores the relative sizes of keys and simply counts how many records come before each one:

```c
for (i = 0; i < n; i++) cnt[a[i].key]++;
for (i = 1; i < 10; i++) cnt[i] += cnt[i - 1];          /* prefix sums → end positions */
for (i = n - 1; i >= 0; i--) { out[--cnt[a[i].key]] = a[i]; g_mov++; }  /* fill backwards to stay stable */
for (i = 0; i < n; i++) a[i] = out[i];
```

**Filling backwards (`i = n - 1` down to 0) is what makes it stable.** The last duplicate takes the last slot in its bucket; the earlier duplicates then fill the remaining slots in front of it, preserving the original order. I flipped the loop to run forwards (`i = 0..n-1`):

```
count rev  : 1g 2d 3b 3f 3h 5a 5c 5e
count fwd  : 1g 2d 3h 3f 3b 5e 5c 5a
```

Filling forwards gives exactly the same three reversed groups as the `>=` insertion sort — **the same trap, reached two different ways**. The reason is plain: `5a` claims slot 5 first, so `5c` and `5e` can only take 6 and 7, and the order is reversed.

One word on the "8 moves" figure: the program only counts the **8 writes into `out`**. Actual array writes also include the 8 assignments copying `out` back into `a`, the 8 increments of the count array, and the 9 additions of the prefix sum. Counted fairly across all array writes, counting sort is nowhere near 8; its win is **0 key comparisons**, not few moves. The move counter uses one consistent definition (assignments of the record struct) across the three algorithms, but counting sort assigns two different arrays, so keep that in mind when comparing its move count to the others.

"Sorting without comparing" is not magic — it trades comparisons for counting, and the price is that the keys must be bounded integers. Here the maximum key is 5, so a 10-slot bucket is enough; with a million records whose keys reach a billion, you need a billion buckets.

## Multi-key sorting: LSD only works if every pass is stable

The fourth block of the source demonstrates sorting by department (primary key: A, C) and within each department by score ascending (secondary key: 70, 85, 85, 92). The method is **LSD (least significant digit first)**: sort by the secondary key (score) first, then by the primary key (department), with every pass stable.

```
     原始:  C85(A) A92(B) A85(C) C70(D) C92(E) C85(F)
     按分数:  C70(D) C85(A) A85(C) C85(F) A92(B) C92(E)
     按系别:  A85(C) A92(B) C70(D) C85(A) C85(F) C92(E)
```

Look at the C department after the second pass: `C70 C85 C85 C92` — **still ascending by score**. Why? After pass one, the four C records already sat in score order: `C70(D) C85(A) C85(F) C92(E)`. The stable insertion pass by department keeps that internal order intact.

**What if the second pass is unstable?** In the source's six records there is a coincidence: the two C records with 85 have the same score, so even if a second pass swaps `C85(A)` and `C85(F)` the scores are still sorted, and the defect is invisible if you only inspect scores. I searched for a 5-record data set where it actually breaks:

```
原始:        B3a A2b A2c D2d D1e
按分数:      D1e A2b A2c D2d B3a
按系别(选择): A2b A2c B3a D2d D1e    ← D group has 2 before 1: wrong
按系别(插入): A2b A2c B3a D1e D2d    ← correct
```

A selection-sort second pass swings `D1e` behind `D2d` through a long-distance swap, turning the D group from `1, 2` into `2, 1`; a stable insertion pass keeps `D1e D2d`. **That is the practical reason stability matters: in a multi-pass LSD sort, an unstable final pass undoes all the earlier passes.**

MSD (primary key first) also works, but after the first pass you would have to sort scores *inside each group* separately and manage the group boundaries yourself, which is far more code.

![Running it: selection sort reversing 5a 5c 5e into 5c 5a 5e](/images/c-ds/sorting-overview/02-terminal-run.png)

## What I took away

**1. Two checks tell you whether a sort is stable: long-distance swaps and `>` vs `>=`.** Insertion, bubble, and merge only move elements adjacent or compare strictly — stable. Selection, quicksort, heapsort swap across the array — unstable. These two checks are more reliable than memorizing a table, and they work on any variant you write yourself.

**2. Stability is a trade-off, not a free feature.** Selection sort moves 15 times (5 swaps) against insertion's 23, at the cost of stability; insertion is stable but keeps shifting. The `>=` experiment shows the same thing from the other side: relaxing "stop at equal" makes comparisons and moves go up (20→26, 23→29) because equal records get shuffled unnecessarily.

**3. Moves cost more than comparisons.** A comparison is a memory read plus a branch; a move is a write. With large records (a 200-byte struct), comparison count is minor — move count decides performance. That is why large-record sorts sort indices or pointers instead of moving payloads (indirect sorting).

**4. `-Wall -Wextra` cannot catch an instability bug.** There is no error, no warning, and the output looks right. **A sort test must check that equal records keep their relative order**, not just that the keys are ordered. Tagging each record and comparing the tag sequence after sorting is the cheap way to do it.

**5. Most standard-library sorts guarantee stability.** C's `qsort` does not (typically quicksort), C++'s `std::stable_sort` does, Java's `Arrays.sort(Object[])` does (TimSort), and Python's `sorted` does. Whenever you sort twice — by A, then by B — you must use a stable version.

**6. Internal vs external sorting is decided by whether the data fits in memory.** Chapter 10 is all internal sorting; chapter 11 is external sorting (sort runs on disk, then merge). The dividing line is not an absolute data size but whether main memory can hold it.

## Where this departs from the textbook

- The textbook gives stability as a one-line definition; I provide a measured counterexample from selection sort and print all 5 swaps.
- The textbook has no counting sort (radix sort is mentioned in 10.6); I add the "0 comparisons" comparison and verify the source of its stability with forward and reverse placement.
- The textbook's multi-key example is a grade sheet; I use department plus score, print both intermediate passes, and additionally search for a data set where an unstable second pass really produces a wrong answer.
- The textbook organizes the chapter as insertion / exchange / selection / merge / radix; I line the algorithms up along "stable vs unstable".