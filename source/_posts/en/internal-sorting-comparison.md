---
title: "10.7 Seven internal sorts measured on the same 20,000 random integers: comparison and move counts are deterministic, milliseconds are not"
date: 2026-12-21 06:40:00
tags: [C, data structures, sorting algorithms, benchmarking, textbook]
categories: [C Data Structures]
---

Section 10.7 of the textbook compares sorting methods in one big table of time, space, and stability. I can never remember tables, so I wrote a program instead: **the same 20,000 random integers (seed 20261207, range 0..99999) fed to seven algorithms, timing and counting each one**, compiled with `-O0`:

```
N = 20000，随机数范围 0..99999

算法         耗时       比较       移动
直接插入    149.7 ms    100001664    100001674
希尔          2.7 ms       599976       609993
冒泡        298.8 ms    199990000    299945025
快速          1.6 ms       463409       114043
简单选择    236.5 ms    199990000        59967
堆排序        2.0 ms       510766       338436
归并          1.9 ms       260912       574464

比较次数 / N 的比值（看量级）：
  冒泡 ≈ N²/2 = 200000000，插入 ≈ N²/4 = 100000000，快排 ≈ N·log2N = 285800
```

The most important thing first: **the comparison and move columns are deterministic — every digit identical across runs — while the millisecond column moves every time.** Here are the timing ranges from 4 consecutive runs of the same binary, plus the numbers the original note recorded on an M2:

| Algorithm | 4 runs here (ms) | Original note, M2 (ms) | Comparisons | Moves |
|---|---|---|---|---|
| Straight insertion | 137.8 – 149.7 | 189.8 | 100,001,664 | 100,001,674 |
| Shell | 2.4 – 2.7 | 3.0 | 599,976 | 609,993 |
| Bubble | 288.0 – 302.2 | 653.1 | 199,990,000 | 299,945,025 |
| Quick | 1.4 – 1.6 | 1.8 | 463,409 | 114,043 |
| Selection | 165.8 – 265.7 | 376.4 | 199,990,000 | 59,967 |
| Heap | 1.6 – 2.0 | 1.8 | 510,766 | 338,436 |
| Merge | 1.7 – 1.9 | 2.3 | 260,912 | 574,464 |

The note's M2 bubble number (653 ms) is about twice mine (288–302 ms), which a different machine explains. But on this one machine selection ranged from 165.8 to 265.7 ms across four runs — a jitter big enough to make the point: **never hang a conclusion on a single millisecond reading.** The note's sentence "quick 1.8, heap 1.8, merge 2.3 — within 30%" sits entirely inside that noise band.

## The three O(n²) sorts: comparisons differ by half, time by threefold

First, one correction to the original note:

> "Selection sort does the most comparisons (200 million, a bit more than bubble, because it doesn't exit early)."

**They are identical: both 199,990,000 = `N(N-1)/2`.** This bubble sort has no `swapped` flag, so it scans every pass to the end; and selection sort has no early exit to speak of either. The real difference is in the move column:

- Bubble's 299,945,025 moves = 3 × 99,981,675. Each swap is three assignments, and the number of swaps is the inversion count (expected `N(N-1)/4 ≈ 99,990,000` for a random permutation; measured slightly lower because `rand() % 100000` produces duplicates).
- Straight insertion's 100,001,674 moves = 99,981,675 shifts + 19,999 final writes of `a[j+1] = t`. **The shift count equals bubble's swap count exactly — both are the inversion count** — but each inversion costs one store instead of three, and the stores are adjacent, sequential memory.
- Selection's 59,967 moves = 3 × 19,989 swaps. And 19,989 matches the expectation `N - H_N = 20000 - 10.48 = 19,989.5` almost exactly (each pass swaps unless the minimum is already in place, which has probability `1/k` for the remaining length `k`).

So the ordering of runtimes — bubble 298.8 ms, selection 236.5 ms, insertion 149.7 ms — doesn't track move counts (300 million → 60 thousand → 100 million). What matters is **the cost and locality of each store**: selection's 200 million comparisons are a pure sequential scan with almost no writes; insertion writes next-door positions; bubble writes three locations per swap. The note's line "comparison counts are only the complexity; cache locality is the constant" is right.

One aside: insertion's comparisons (100,001,664) exceed the inversion count by 19,989 — one per inner loop, the failing `a[j] > t` test that ends it. That's the same "one extra comparison per pass" I found in 10.2.

## The three O(n log n) sorts: comparisons match theory too

- **Merge, 260,912 comparisons**: the average is about `n·log2 n - 1.26n = 285,755 - 25,200 = 260,555`; measured 260,912, a 0.14% difference. Moves: 574,464 = 28.7 per element ≈ `2·log2(20000) = 28.6`, the same pattern as 68 writes for 10 elements in 10.6 (one write into `tmp`, one copy back per level).
- **Quick, 463,409 comparisons**: well above the textbook formula `2(n+1)H_n - 4n = 339,250` (`H_20000 = 10.4807`), 36% higher. Not a bug; two reasons, both unpacked in 10.3:
  1. This hole-filling partition re-compares the element that stops each scan after copying it across, whereas the formula assumes one comparison per element per partition. Running the same code on a shuffled permutation of 0..19999 (all distinct) gives 437,233 comparisons, 29% above the formula.
  2. `rand() % 100000` over 20,000 numbers yields roughly 2,000 duplicate pairs by expectation; equal keys all land on one side and add another 6% (437,233 → 463,409). On the all-distinct input the move count is 116,847 and runtime 1.6 ms — same as the sample's 114,043 / 1.6 ms.
- **Heap, 510,766 comparisons and 338,436 moves**: three times quicksort's moves. Sifting compares and writes parent/child pairs `2i+1` apart, which is cache-hostile; that's why it takes nearly twice merge's comparisons and yet finishes in the same 2 ms band.

**The conclusion holds**: for in-memory data without a stability requirement, quicksort is usually fastest; when you need stability or a worst-case `O(n log n)` guarantee, merge; when memory or stack space is tight, heap sort. Just treat the milliseconds as numbers with error bars.

## Shell: 600k comparisons, twice n log2 n

Shell sort's 599,976 comparisons are 2.1× `n·log2 n = 285,800` but 167× fewer than straight insertion's 100 million; 2.5 ms is roughly 56× faster than insertion's 140 ms. That's with the plain `n/2` gap sequence; the Knuth sequence (`h = 3h + 1`) measured even better in 10.2 (36/42 versus 39/44 on 12 numbers). A dozen lines, no scratch array, no recursion — the best value in the chapter.

![Source in the terminal: one dataset fed to the timing harness for all seven sorts](/images/c-ds/internal-sorting-comparison/01-terminal-code.png)

## What `-O2` actually changed: not a single loop was vectorized

The original note claimed "with `-O2` the O(n²) algorithms get vectorized and the gap narrows". I rebuilt with the same compiler (Apple clang 17, `-std=c99 -O2`) and asked `-Rpass-missed=loop-vectorize` which loops did not get vectorized:

```
sort_all.c:13:9  remark: loop not vectorized   ← insertion inner loop
sort_all.c:20:13 remark: loop not vectorized   ← Shell inner loop
sort_all.c:26:9  remark: loop not vectorized   ← bubble inner loop
sort_all.c:44:9  remark: loop not vectorized   ← selection inner loop
sort_all.c:49:5  remark: loop not vectorized   ← heapify sift loop
```

**Not one.** These loops contain early exits (`a[j] > t`, `break`) or data-dependent swaps, so the vectorizer cannot turn them into SIMD. Timings still changed at `-O2` (3 runs):

| Algorithm | -O0 (ms) | -O2 (ms) | Change |
|---|---|---|---|
| Straight insertion | ~140 | 28.5 – 34.0 | 4–5× faster |
| Shell | ~2.5 | 1.1 – 1.2 | 2× faster |
| Bubble | ~294 | 92.8 – 97.5 | 3× faster |
| Quick | ~1.5 | 0.7 – 1.8 | noisy |
| Selection | 166 – 266 | 290.9 – 292.1 | **slower** |
| Heap | ~1.6 | 0.4 | 4× faster |
| Merge | ~1.7 | 0.6 | 3× faster |

The bubble/quick ratio went from about 210× to about 130×, insertion/quick from about 100× to about 40× — the orders of magnitude did not move. Selection consistently got *slower* under `-O2` (166–266 at `-O0`, all three `-O2` runs around 291 ms). I did not chase the cause, but it is a nice reminder: **measure, don't predict the compiler.**

## Did all seven actually sort?

The original program `free`s each array without checking it. I added an orderedness check just before `free` and all seven passed (not a single `NOT SORTED`). Good — the counts aren't the product of a broken implementation.

## Strict weak ordering: a comparator that really fails

The note says a `qsort` comparator of `return a - b` breaks on overflow; here is a minimal reproduction:

```c
static int bad(const void *x, const void *y) { return *(const int *)x - *(const int *)y; }
static int good(const void *x, const void *y) { int a = *(const int *)x, b = *(const int *)y; return (a > b) - (a < b); }
```

```
a - b 版: 2147483647 -2147483648 0 5
(a>b)-(a<b) 版: -2147483648 0 5 2147483647
```

Input `[INT_MAX, INT_MIN, 0, 5]`: `INT_MAX - INT_MIN` overflows and wraps, the comparator reports the wrong sign, and `qsort` returns an **unsorted** array. The `(a > b) - (a < b)` version sorts correctly. Standard libraries in many languages require a strict weak ordering, and that one subtraction destroys it.

![Running it: timing table at n = 1000 / 5000 under -O0](/images/c-ds/internal-sorting-comparison/02-terminal-run.png)

## What I took away

**1. Big-O is an asymptotic notation, not a stopwatch.** 200 million comparisons take 0.3 s on this machine and several seconds on a machine from twenty years ago. Use complexity to decide whether something is feasible, measurements to decide which one to ship — and take ranges over several runs, never a single millisecond figure.

**2. Time with `clock()`, not `time()`.** `time()` has one-second resolution and cannot tell 1.5 ms from 2.0 ms. `clock()` reports CPU time down to microseconds. Compare the same data under the same compiler flags.

**3. Four lines to choose from:** small inputs (n < 50) straight insertion; general-purpose speed, quicksort (median-of-three + insertion for small ranges); stability required, merge (or TimSort); worst-case `O(n log n)` guarantee or no recursion stack, heap sort.

**4. Nobody hand-writes quicksort in production.** C's `qsort`, C++'s `std::sort` (introsort: quick + heap + insertion), and Java's `Arrays.sort` are hybrid strategies polished over decades. The value of this chapter is understanding why the library functions are written that way.

**5. Comparators must be strict weak orderings.** `return a - b` gives the wrong sign when `int` overflows — in the reproduction it leaves the array unsorted. Write `(a > b) - (a < b)`, or widen before subtracting.

## Where this departs from the textbook

- The textbook's 10.7 is a purely theoretical table (average/best/worst time, space, stability) with no measurements.
- My timing is `-O0`; I also tested `-O2`: no inner loop was vectorized, and selection sort got slower.
- The textbook lists radix sort; I measured it separately in 10.6 — it does zero comparisons and is outside this table's definition.
- Corrected the note's "selection sort compares more than bubble": both are 199,990,000 = `N(N-1)/2`.
- Added 4 repeated runs to show timing jitter, an orderedness check for all seven algorithms, quicksort with duplicates (463,409) versus all-distinct (437,233), and a minimal reproduction of the `qsort` comparator overflow.