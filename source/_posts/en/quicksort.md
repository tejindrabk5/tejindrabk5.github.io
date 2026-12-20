---
title: "10.3 Quicksort: 41 comparisons on random input, 66 on sorted input — but the real worst case is 77, and those 22 moves are all no-ops"
date: 2026-12-21 06:40:00
tags: [C, data structures, quicksort, partition, textbook]
categories: [C Data Structures]
---

Quicksort is my favorite section of this chapter. The two-pointer hole-filling partition is only a dozen lines, and nearly every one of those lines hides a detail that can bite you in an interview or in production.

I copied the textbook's `Partition` verbatim and added three counters — comparisons, moves, recursion depth — then ran it on two 12-element inputs: one random, one already sorted.

```
随机序列：  49  38  65  97  76  13  27  49  55   4  88  21
排完       4  13  21  27  38  49  49  55  65  76  88  97
  比较 41 次，移动 26 次，递归深度最大 5

已升序序列：   1   2   3   4   5   6   7   8   9  10  11  12
排完       1   2   3   4   5   6   7   8   9  10  11  12
  比较 66 次，移动 22 次，递归深度最大 12
```

The textbook's partition looks like this:

```c
static int partition(int a[], int low, int high) {
    int pivot = a[low];              /* 课本 10.3：取第一个元素作枢轴 */
    while (low < high) {
        while (low < high && (g_cmp++, a[high] >= pivot)) high--;
        a[low] = a[high]; g_swap++;
        while (low < high && (g_cmp++, a[low] <= pivot)) low++;
        a[high] = a[low]; g_swap++;
    }
    a[low] = pivot;
    return low;
}
```

Seeing 41 versus 66 comparisons and depth 5 versus 12, the original note concluded that sorted input hits the worst case `n(n-1)/2 = 66`. After adding more inputs and splitting the counters, I found that claim — and a few others — needs correcting.

## First, take the counters apart: those 22 "moves" never moved a single byte

`g_swap++` follows each assignment unconditionally, and the loop body still runs once when `low == high`. At that point `a[low] = a[high]` and `a[high] = a[low]` are both writing a cell onto itself.

In a scratch copy I separated writes with `low != high` (real) from `low == high` (self-write):

```
随机(原例)       比较 41 移动 26（真写 15，空写 11） 划分 8 趟 深度 5
升序 1..12       比较 66 移动 22（真写  0，空写 22） 划分 11 趟 深度 12
降序 12..1       比较 72 移动 22（真写  6，空写 16） 划分 11 趟 深度 12
全相等 12 个 7   比较 66 移动 22（真写  0，空写 22） 划分 11 趟 深度 12
```

On ascending input all 22 "moves" are self-writes: **not one element in the array is actually relocated**, because once the pointers meet, the rest is just writing a cell to itself. On the random input only 15 of 26 writes are real. And the final `a[low] = pivot` — one real write per partition, 8 of them in the random example — is not counted at all.

So "26 moves / 22 moves" is at best an upper bound on store instructions, not a count of elements moved. Over 200,000 random permutations the mean move counter is 23.67 = 12.17 real writes + 11.50 self-writes. Half of it is fake.

## Why ascending input degrades

When the input is already sorted, the first element is the minimum. The right pointer scans from the end and `a[high] >= pivot` is always true, so it walks all the way down to `low`; the second `while` doesn't execute a single comparison. Each partition places exactly one element (the leftmost one), then recurses on the remaining `n-1`, so the recursion tree collapses into a chain:

```
1 | 2 3 4 ... 12
    2 | 3 4 ... 12
        3 | 4 ... 12
```

The comparison count is `11 + 10 + ... + 1 = 66`, exactly `n(n-1)/2`. The depth of 12 comes from calls `qsort_rec(0,11)`, `qsort_rec(1,11)`, ... down to `(11,11)`; the counter also counts the empty-range calls.

## Descending input: 72 comparisons, past the textbook worst case

People assume "already sorted" equals "worst case". In fact **descending is worse**:

- On the first pass the pivot is the maximum, 12. The right pointer stops after a single comparison (one real write), then the left pointer scans the whole remaining range (`m-1` comparisons for a subarray of length `m`). So this partition costs `m` comparisons, not the `m-1` of the ascending case.
- After the swap the subarray effectively has its minimum at the front, so the next partition costs `m-1`.
- The two shapes alternate while the length drops by one each time: `12 + 10 + 10 + 8 + 8 + 6 + 6 + 4 + 4 + 2 + 2 = 72`.

In general, for even `n`, descending input costs `n²/2` comparisons, which is `n/2` more than the ascending `n(n-1)/2`. I checked `n = 3..9`: descending gives 4, 8, 12, 18, 24, 32, 40 and ascending gives 3, 6, 10, 15, 21, 28, 36. Calling 66 "the worst case" is already wrong once descending exists.

## The actual maximum: 77

A hill-climbing search over permutations of 12 elements found a pattern that beats even descending by five comparisons:

```
最坏排列 [11,0,1,...,10]      比较 77 移动 22 深度 12
n=6  [5,0,1,2,3,4]            比较 20 (n(n-1)/2 = 15)
n=7  [6,0,1,...,5]            比较 27 (n(n-1)/2 = 21)
```

The pattern is obvious: largest element first, the rest ascending. The pivot 11 is the maximum, the right pointer stops after one comparison, the left pointer sweeps the whole range, and this partition costs `m`. After the exchange the remainder has the same "maximum first" shape, so every partition costs `m` with `m` going from 12 down to 2: `12 + 11 + ... + 2 = n(n+1)/2 - 1 = 77`. That is the true upper bound for this partition code, and `77 > 72 > 66`.

## "Use strict comparisons and it won't degrade" — it loops forever

The original note suggested that for all-equal input, changing the comparisons to strict `a[high] > pivot` would fix things. I changed just those two operators in a scratch copy and called `partition` once on five 7s. Two seconds later the process was still spinning and had to be killed.

Here is why: on all-equal input both inner `while` conditions fail immediately and neither pointer moves; the two assignments keep writing the same value back and forth; `while (low < high)` never ends. **With strict comparisons, this partition is an infinite loop on all-equal input.** With `>=` / `<=` instead, all-equal input costs 66 comparisons and depth 12 — the same degenerate chain as ascending, but it terminates.

What actually solves duplicates is a **three-way partition** (less / equal / greater). I wrote one:

```
全相等 12 个 7：三路划分 比较 12 次 深度 1
随机原例：       三路划分 比较 34 次 深度 4，排完 4 13 21 27 38 49 49 55 65 76 88 97
```

All-equal goes from 66 comparisons and depth 12 to 12 comparisons and depth 1, and the random example drops from 41 to 34 comparisons.

![Source in the terminal: quicksort's pivot choice and a partition pass](/images/c-ds/quicksort/01-terminal-code.png)

## Why random input is fast: a 200,000-trial simulation

The original note compared 41 against `n·log2(n) ≈ 43` and called it a match. I re-implemented the exact counting logic of `partition` in Python and ran 200,000 random permutations of 12 elements:

- mean **44.86** comparisons, median 44, standard deviation 4.54, min 31, max 75;
- the sample's 41 sits at the 23.5th percentile — slightly below average rather than dead-on;
- still, 44.86 is within 4% of `n log2 n = 43.02`, so the intuition was right even if the reasoning wasn't.

The textbook's closed-form average `2(n+1)H_n - 4n` (with `H_12 = 3.1032`) gives 32.68, 27% below the measured mean. That formula assumes each element is compared with the pivot once. In this hole-filling scheme, **the elements that stop each scan are copied to the other side and immediately compared again** by the opposite scan. The same gap shows up at `n = 20000`: `2(n+1)H_n - 4n = 339,250`, while this code on a shuffled permutation of 0..19999 measures 437,233 comparisons (29% more).

Duplicates matter too. In section 10.7, `rand() % 100000` across 20,000 elements produces about 2,000 duplicate pairs by expectation, and the same code then does 463,409 comparisons — another 6% on top of the all-distinct case, because equal keys all land on the same side and skew the split.

Recursion depth distribution across 200,000 samples: depth 4 in 1,530 runs, 5 in 50,773, 6 in 82,367, 7 in 46,782, 8 in 15,057, 9 in 3,060, 10 in 402, 11 in 28, **12 in exactly 1**. Depth 12 means every partition peels off exactly one element; for a random permutation the probability is `2^11 / 12! = 2048 / 479,001,600 ≈ 4.3e-6`, so over 200,000 trials the expected count is 0.86 and the observed count is 1 — right on target.

![Running it: worst-case recursion depth on sorted input](/images/c-ds/quicksort/02-terminal-run.png)

## Does sorted input of size 20,000 blow the stack? Not here.

The original note claimed that 20,000 sorted numbers would overflow the stack. I ran the same recursive code on a 20,000-element array:

```
n=20000 升序: 比较 199990000 移动 39998 深度 20000 耗时 183.7 ms（没崩）
n=20000 降序: 比较 200000000 移动 39998 深度 20000 耗时 198.1 ms
```

On the macOS main-thread stack, 20,000 frames did not overflow — a few dozen bytes of frame times 20,000 is well under the stack limit. But the depth is `O(n)`; a larger input or a thread with a smaller stack would be in trouble. The real cost is time: 20000² / 2 ≈ 200 million comparisons, more than a hundred times slower than random input.

## What each fix actually fixes

**Median-of-three** (take the median of `a[low]`, `a[mid]`, `a[high]`, swap it into `low`, then partition):

```
n=12 升序：比较 29（原 66），深度 4（原 12）
n=12 降序：比较 39，深度 5
n=12 随机原例：比较 39，深度 5
n=20000 升序：比较 255439，深度 15
n=20000 降序：比较 365257，深度 25
```

Sorted input drops from 66 comparisons and depth 12 to 29 and depth 4, and at n = 20000 even descending stays at depth 25. Note that the swaps themselves add "moves", which is why that column goes up — a few swaps per partition is the price of picking a better pivot.

**Tail-recursion elimination** (recurse on the smaller side, loop on the larger):

```
n=12 升序：比较 66，递归层数 2（原 12）
n=20000 升序：比较 199990000，递归层数 2（原 20000）
```

Stack depth falls to single digits while the comparison count doesn't change by one. It protects the stack, not the running time, so pair it with median-of-three or a random pivot — otherwise the time is still `O(n²)`.

## What I took away

**1. Median-of-three is a defense, not an optimization.** Any data that comes from a file, a database, or a user should be assumed sorted. Taking the median of `a[low]`, `a[mid]`, `a[high]` keeps both sorted and reversed input from degenerating.

**2. Finish small ranges with insertion sort.** Once quicksort recurses down to 8–16 elements, the recursion and partition overhead costs more than insertion sort would. The standard pattern is `if (high - low < THRESHOLD) { insertion sort; return; }`; glibc's `qsort` and C++'s `std::sort` both use hybrid strategies.

**3. The "worst case n(n-1)/2" holds only for some partition schemes.** For this hole-filling version the worst is `n(n+1)/2 - 1` (77 at n = 12), and even descending (72) beats 66. When analyzing complexity, run the code instead of reciting a formula.

**4. Handle heavy duplication on purpose.** With `>=` / `<=`, all-equal input degrades into the same chain as sorted input; with strict comparisons it hangs. Three-way partitioning is the right answer, and it also cut the random sample from 41 to 34 comparisons.

**5. Recursion depth can be capped at `O(log n)`.** Always recurse on the shorter half and loop on the longer half, so the stack never exceeds `log2(n)` levels. That's standard in production code and absent from the textbook.

**6. Quicksort is not stable.** The relative order of the two 49s in the example changes, which is irrelevant for numbers but matters when sorting "student records by score" — that's a job for merge sort.

## Where this departs from the textbook

- The textbook's `QuickSort` recurses on `low < high` as mine does, but I added a `g_depth` counter to record the maximum depth.
- The textbook uses `a[low]` as the pivot with no median-of-three; I kept that (precisely to show the degradation).
- The textbook has no sorted-input example; I added it, and the original note's "66 is the worst case" turned into a measured worst of 77 (`[11,0,1,...,10]`), with descending at 72 also beating 66.
- The original note reported `g_swap` as "moves"; splitting the counter shows half of those writes are `low == high` self-writes, and on ascending input all 22 are no-ops.
- The original note suggested strict comparisons for all-equal input; measured, that loops forever. I added a three-way partition (all-equal: 12 comparisons, depth 1).
- The original note said 20,000 sorted numbers would overflow the stack; measured, it does not on the macOS main-thread stack (depth 20,000, 184 ms).
- Added a 200,000-permutation comparison distribution (mean 44.86, close to `n log2 n = 43.02`, and an explanation of why the textbook's `2(n+1)H_n - 4n = 32.68` undercounts this variant).