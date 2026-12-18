---
title: "9.1 Static search tables: searching all 1023 keys gives 512.00 / 9.01 / 32.97"
date: 2026-12-19 06:40:00
tags: [C, data structures, searching, ASL, textbook]
categories: [C Data Structures]
---

Section 9.1 presents three static searches — sequential, binary, and block — each with an ASL formula. I have memorized `(n+1)/2`, `log2(n+1)-1` and `(b+1)/2 + (s+1)/2` many times over, but I had never checked them against actual comparison counts on one concrete table.

This time the table holds 1023 sorted keys (2, 4, 6, …, 2046). I look up all 1023 keys, add up the comparisons, and divide by 1023 to get the measured ASL.

## Three implementations

Sequential search uses a sentinel: `st[0].key = key`, so the loop condition is just `st[i].key != key` instead of `i >= 1 && st[i].key != key`. That is the detail from 9.1.1.

Binary search is the standard `low/high/mid` loop with `mid = (low + high) / 2`.

Block search keeps an index table holding the **maximum** key of each block, scans the index to find the block, then scans inside the block. The block size is 32, which splits 1023 keys into 32 blocks: the first 31 blocks have 32 keys each, and the last block has 31.

All three share a global counter `g_cmp`, reset at function entry and read after return into `s1 / s2 / s3`.

![The source in the terminal: three searches sharing one comparison counter](/images/c-ds/static-search-table/01-terminal-code.png)

## Measured results

```
表长 N=1023，有序，块大小 32，共 32 块
查找全部 1023 个元素，累计比较次数：

方法        总比较   平均 ASL
顺序           522753       511.00
折半             9217         9.01
分块            33728        32.97

课本公式：顺序成功 ASL=(n+1)/2=512.0；折半约 log2(n+1)-1=9.0
分块成功 ASL 约 (b+1)/2 + (s+1)/2 = 33.0（b=32 块，s=32）
命中 1023 次
```

After the first run I wrote "all three formulas are slightly above the measured values". Then I recomputed each column by hand and found that the gap in the sequential column is not about data distribution at all — the counter simply misses one comparison.

![Running it: total comparisons for looking up all 1023 keys](/images/c-ds/static-search-table/02-terminal-run.png)

## Adding back the missing comparison: 511 becomes 512

The sequential counter is:

```c
for (i = n; st[i].key != key; i--) g_cmp++;
```

`g_cmp++` sits in the loop body — **it only fires on a mismatch, when the scan keeps moving left**. The iteration that matches exits because the condition is false, so it is never counted. For a key at position `p` the counter records `n - p` mismatches, while the search actually performs `n - p + 1` comparisons: the last one compares `st[p].key` with `key` and succeeds.

Over 1023 searches, one comparison is dropped each time — exactly 1023 in total:

```
522753 + 1023 = 523776 = 1023 × 1024 / 2
523776 / 1023 = 512.00 = (n + 1) / 2
```

**With the missing comparisons restored, the sequential ASL is exactly 512.00 — no gap at all.** Binary and block both increment before comparing (binary increments `g_cmp` before the `if`, block increments before each equality test), so those two columns are complete as printed.

This has nothing to do with the keys being an arithmetic progression: when every key is searched once, the key at position p costs `n-p+1` comparisons and the sum is always `n(n+1)/2`, for any input order. **When comparing a measurement against a formula, first check that the counter and the formula count the same things.**

## Binary and block numbers can be derived exactly

The binary total of 9217 is not an approximation. `1023 = 2^10 - 1` is exactly a complete binary decision tree ten levels deep: level `d` (d = 0..9) has `2^d` nodes and hitting one takes `d + 1` comparisons. Hence

```
Σ(d=0..9) 2^d · (d + 1) = 10 × 1024 - 1023 = 9217
9217 / 1023 = 9.0098… → 9.01
```

which agrees with `log2(n+1) - 1 = 9`. More precisely, that formula is an approximation for the average depth: on this complete tree `log2(1024) - 1 = 9` is the level number of the deepest level, and the average is 9.01 because the upper levels hold slightly more weight.

The block total of 33728 also adds up term by term. Any key in block b (0-based) needs `b + 1` index probes to locate the block, then `j` comparisons inside the block, where j is its 1-based offset:

- First 31 blocks, 32 keys each: `32 × (b+1)` index probes per block and `1+2+…+32 = 528` in-block comparisons; total `32 × 496 + 31 × 528 = 15872 + 16368 = 32240`
- Last block (block 32, 31 keys): `31 × 32 = 992` index probes and `1+…+31 = 496` in-block; total `1488`

`32240 + 1488 = 33728`, average 32.97. The formula 33.0 assumes 32 full blocks (`b × s = 1024`), one key more than 1023, which explains the 0.03 gap.

## Sweeping the block size: why 32 is the bottom

32 blocks of 32 keys looks arbitrary, but `√1023 ≈ 31.98`. Sweeping the block size from 4 to 256 on the same data and counting rule gives:

```
块大小 s   块数 b   实测平均 ASL   公式 (b+1)/2+(s+1)/2
4          256      130.87         131.00
8          128      68.93          69.00
16         64       40.96          41.00
32         32       32.97          33.00
64         16       40.96          41.00
128        8        68.93          69.00
256        4        130.87         131.00
```

- s=32 is the only minimum, at 32.97.
- The symmetry is clean: s=16 (64 blocks) and s=64 (16 blocks) both give 40.96; s=8 and s=128 both give 68.93; s=4 and s=256 both give 130.87. The formula `(b + s)/2 + 1` is invariant when b and s swap, and the measurements reproduce that.
- The minimum follows from `b ≈ n/s`: cost `≈ n/(2s) + s/2` is minimized at `s = √n`. For n = 1023, `√n ≈ 31.98`, so 32 is right on the bottom.

## Failed searches: what 2047 costs in each method

Searching only keys that are present never exercises the failure path, so look up 2047, which is not in the table:

```
查找不在表里的 2047：
顺序   g_cmp=1023，实际比较 1024 次（最后一次是与哨兵 st[0] 比）
折半   g_cmp=10
分块   g_cmp=32（扫完整个索引表才判定不存在）
```

Sequential search hits its worst case: all 1023 keys are scanned, then the sentinel `st[0]` is compared once more, 1024 comparisons before stopping. Binary search takes 10, exactly the tree height. Block search spends 32 comparisons scanning the whole index table before concluding that 2047 is larger than every block maximum — a reminder that **the failure cost of block search lands almost entirely on the index scan**. If you binary-search the index instead of scanning it, failure drops to O(log b).

## The compile error I hit

The first version forgot `#include <math.h>`, which produced:

```
error: call to undeclared library function 'log2' with type 'double (double)';
ISO C99 and later do not support implicit function declarations
```

What is more interesting is that the script kept going: `run.sh` had the compile and the run on two separate lines, so after the compile failed it still executed `./ss`, mixing two logs together:

```
% clang -std=c99 -Wall -Wextra -o ss static_search.c -lm
static_search.c:58:27: error: call to undeclared library function 'log2' ...
% ./ss
run.sh:7: no such file or directory: ./ss
```

At first glance it looks like "the binary is missing", but in fact no binary was produced. This is the nastiest version of "I changed the code and the output did not change": it looks like it runs, but it is the stale binary from the previous build. The fix is to chain the two lines with `&&` so a failed compile stops everything; by 9.3 the `run.sh` already reads `clang ... && ./hash` in one line.

## What I took away

**1. The sentinel removes a comparison per iteration, not a whole loop.** The condition shrinks from `i >= 1 && st[i].key != key` to `st[i].key != key`; over n iterations that is n comparisons saved. A classic trade of one array slot for one instruction.

**2. Align the counting rule before measuring.** Losing the final successful comparison turned an exact 512.00 into 511.00 and almost produced the wrong conclusion that the measured value beats the formula. Once the 1023 missing comparisons are restored, sequential 512.00, binary 9.01 and block 32.97 all line up.

**3. Binary search is 56× cheaper than sequential — but it requires sorted input.** Keeping the table sorted costs shifts on insertion (or a tree, or a skip list to maintain order). Fast lookup is never free; the bill arrives on the maintenance side.

**4. The optimal block size is `sqrt(n)`.** Cost `(b+1)/2 + (s+1)/2` with `b × s = n` bottoms out at `b = s = √n`. Sweeping seven block sizes shows the bottom at 32, and the measurements are nearly symmetric around it when s and b trade places.

**5. The real value of block search is that it supports insertion.** Binary search needs the whole table sorted, so one insertion can shift half of it; block search keeps only blocks sorted, so an insertion shifts half a block. That is why the "index plus blocks" layout is still alive in databases.

**6. `-Wall -Wextra` catches missing declarations but not a misplaced counter.** The compile error was an undeclared `log2`, the kind the compiler helps with; `g_cmp++` placed in the mismatch branch is a counting mistake the compiler will not say a word about. You have to verify it against a hand-worked case.

## Where this departs from the textbook

- The table length 1023 and block size 32 are mine; the textbook uses abstract n, b and s
- The textbook's `Search_Seq` uses an `ElemType` with a `key` field; my struct holds only `key`, dropping the payload
- `g_cmp` is not in the textbook; it turns the ASL formulas into measured numbers. I also added the block-size sweep, failed searches, and the counter audit