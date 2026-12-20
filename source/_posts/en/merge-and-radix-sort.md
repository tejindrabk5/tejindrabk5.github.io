---
title: "10.5–10.6 Merge sort and radix sort: 20 comparisons versus 0 on the same 10 numbers — and merge's real range is 15 to 25"
date: 2026-12-21 06:40:00
tags: [C, data structures, merge sort, radix sort, textbook]
categories: [C Data Structures]
---

Merge sort and radix sort are the two most counterintuitive sections of this chapter, at least to me: merge spends extra memory to buy stability, and radix sort **never compares keys at all**.

I put both algorithms in one program, fed them the same ten 3-digit numbers, counted merge's comparisons and printed radix's bucket trace pass by pass:

```
原始： 278 109  63 930 589 184 505 269   8  83

归并排完   8  63  83 109 184 269 278 505 589 930
  归并比较 20 次（理论约 n·log2(n) = 33）

基数排序三趟：
  第 1 趟（个位）后： 930  63  83 184 505 278   8 109 589 269
  第 2 趟（十位）后： 505   8 109 930  63 269 278  83 184 589
  第 3 趟（百位）后：   8  63  83 109 184 269 278 505 589 930
基数排完   8  63  83 109 184 269 278 505 589 930

基数排序比较次数 = 0：它不做关键字比较，只做“分配 + 收集”
```

## Merge sort: 20 comparisons, less than n·log2(n) = 33

```c
while (i <= mid && j <= hi) { cmp++; tmp[k++] = (a[i] <= a[j]) ? a[i++] : a[j++]; }
while (i <= mid) tmp[k++] = a[i++];
while (j <= hi) tmp[k++] = a[j++];
for (i = lo; i <= hi; i++) a[i] = tmp[i];
```

Comparisons happen only in the first `while`, and every comparison consumes one element. Once one half runs out, the other half is copied over without a single comparison. So the count depends entirely on how interleaved the two halves are.

The original note offered two bounds: "upper `n·log2 n - n + 1` (= 24.2), lower around `n·log2 n / 2` (≈ 16.6)". I computed the exact range for `n = 10` with dynamic programming and brute force:

| n | min comparisons | max comparisons | `n·log2n - n + 1` |
|---|---|---|---|
| 4 | 4 | 5 | 5.0 |
| 5 | 5 | 8 | 7.6 |
| 6 | 7 | 11 | 10.5 |
| 7 | 9 | 14 | 13.7 |
| 8 | 12 | 17 | 17.0 |
| 10 | 15 | 25 | 24.2 |
| 12 | 20 | 33 | 32.0 |

For `n = 4..8` I enumerated every permutation (up to 40,320) and counted each one; the results match the recurrence exactly. For `n = 10` I also sampled 2 million random permutations: observed min 15, max 25, mean 19.29.

- **The upper bound is 25, not 24.2.** It is exactly `n·⌈log2 n⌉ - 2^⌈log2 n⌉ + 1 = 10×4 - 16 + 1 = 25` (and `n = 12` agrees: `12×4 - 16 + 1 = 33`). The note's `n·log2 n - n + 1` happens to be right only when `n` is a power of two (`n = 8`: both give 17).
- **The lower bound is 15, not "about 16.6".** The minimum occurs when the halves are completely separated, so every comparison empties one side: a descending input of 10 numbers takes 15 comparisons; an ascending input takes 19.
- The sample's 20 is just above the random mean of 19.29 — unremarkable.

**What's expensive is writing, not comparing.** On the sample, 10 elements cause 34 writes into `tmp` plus 34 copies back — 68 writes in total, 6.8 per element. That lines up with section 10.7's `n = 20000` run: merge does 574,464 moves, or 28.7 per element, against quicksort's 114,043. The note said moves are "on the order of `n·log2(n)`" — true, but the constant is 2: every element is written twice per level (once into `tmp`, once back into `a`), so it's about `2n·log2 n`.

## `<=` or `<`: stability is a single character

Merge sort is stable provided ties go to the left. I flipped the comparison to `<` and ran 8 tagged records with repeated keys:

```
<= 排序后: 1b 1e 1h 2d 2g 2j 3a 3c 3f 3i   （比较 22）
<  排序后: 1h 1e 1b 2j 2g 2d 3i 3f 3c 3a   （比较 22）
```

With `<=`, every equal-key group keeps its original relative order; with `<`, every equal-key group comes out **exactly reversed**. The reason: on a tie, `<` is false, so `a[j++]` takes from the right half, and right-side duplicates leave first. Both versions do the same 22 comparisons — stability costs no time, only the right operator.

![Source in the terminal: two-way merge plus LSD radix distribute and collect](/images/c-ds/merge-and-radix-sort/01-terminal-code.png)

## Radix sort: three distribute-collect passes, zero comparisons

Each pass walks the current list, drops every node into one of ten buckets by a single digit, appends in O(1) using `tail[]`, then concatenates buckets from 9 down to 0. The bucket contents across the three passes:

```
第 1 趟（个位）: 0号{930} 3号{63,83} 4号{184} 5号{505} 8号{278,8} 9号{109,589,269}
第 2 趟（十位）: 0号{505,8,109} 3号{930} 6号{63,269} 7号{278} 8号{83,184,589}
第 3 趟（百位）: 0号{8,63,83} 1号{109,184} 2号{269,278} 5号{505,589} 9号{930}
```

Look at bucket 0 on pass 2: `505`, `8`, and `109` all have tens digit 0, and their order inside the bucket is exactly the order they had at the end of pass 1 (`505` still ahead of `278`'s neighbour, `8` still ahead of `109`). That is the whole secret of LSD radix sort: **every pass must be a stable sort**, so the low-order information already established is preserved for the next pass.

Two claims in the original note are worth verifying by hand:

**1. Reversing the collect direction yields descending order.** I changed the concatenation to run forward (prepend buckets 0 through 9):

```
正确（9→0 倒着串）: 第3趟后  8  63  83 109 184 269 278 505 589 930
错版（0→9 正着串）: 第3趟后 930 589 505 278 269 184 109  83  63   8
```

The wrong version produces exactly the reverse of the right one. Each of its passes flips the whole list, and three passes is an odd number of flips, so the result is descending. The note's "my first attempt ... came out descending" holds up.

**2. Too few digits fails silently.** Passing `digits = 3` for the 4-digit list `[21, 1234, 5, 999, 10]`:

```
第 3 趟后:   5  10  21 1234 999
```

`1234` lands after `999` because the thousands digit never participates: its three sorted low digits "234" are greater than 999 still. Radix sort's speed is bought with the assumption that key width is bounded and known: a 32-bit integer with 8-bit digits and 256 buckets needs 4 passes, a 64-bit integer 8 passes, a string as many passes as its longest length. With many digits it is not necessarily faster than a comparison sort.

**3. Negative numbers write out of bounds.** The bucket index `(p->key / div) % 10` stays negative in C. Running `[7, -5, 12, 3]` for one pass:

```
结果: 12 3 7 3
```

`-5` disappeared and `3` became two copies — the index `-5` wrote to `bucket[-5]` and `tail[-5]`, clobbering other stack variables: undefined behavior. That is what "radix sort can't handle negatives or decimals" actually looks like in practice — not a wrong order, but corrupted memory. The fix is an offset to make keys non-negative, or split by sign bit; floats need conversion to a comparable integer bit pattern first.

One more detail: `radix` `malloc`s a `Node` for every element and never frees any of them. Leaking 10 nodes in a demo is harmless, but real code allocates `n × d` nodes across passes and must free them, or use the textbook's static linked list / a counting array.

![Running it: merge passes and the three radix passes](/images/c-ds/merge-and-radix-sort/02-terminal-run.png)

## What I took away

**1. Merge sort is the only "stable + worst-case O(n log n)" option.** Quicksort is `O(n²)` in the worst case, heap sort is unstable, Shell sort is unstable with no proven bound. When stability is required, merge is it — at the cost of `O(n)` extra space. That's why Java's `Arrays.sort(Object[])` uses TimSort (a merge variant) while `Arrays.sort(int[])` uses quicksort: primitives don't need stability.

**2. Allocate the scratch array once.** Doing `malloc` inside every recursive call is much slower. Allocate a single `tmp[n]` outside the recursion and share it — the intervals being merged don't overlap, so only one of them touches `tmp` at a time.

**3. The comparison bounds can be computed exactly.** The range for `n = 10` is 15–25, not "around `n log2 n`". Use `n·⌈log2 n⌉ - 2^⌈log2 n⌉ + 1` as the upper bound and the recurrence `M(n) = M(⌈n/2⌉) + M(⌊n/2⌋) + min(⌈n/2⌉, ⌊n/2⌋)` as the lower bound.

**4. Radix sort runs in `O(d(n + r))`**, where `d` is the digit count and `r` the radix. Its speed depends on bounded key width; too few digits mis-sort silently, and negatives corrupt memory.

**5. A linked-list implementation is easy but costs memory.** Each element carries a pointer, cache locality suffers, and node lifetime is manual. An array version is just counting sort in two passes: count bucket sizes, prefix-sum them, then place elements backwards (backwards, or stability is lost).

## Where this departs from the textbook

- The textbook's `Merge` (10.5) uses a fixed `MAXSIZE` scratch array; I use a global `tmp[N]`.
- The textbook's `Distribute` / `Collect` (10.6) use a static linked list (with `r[0]` as head node); mine uses dynamic `malloc` (and never frees in the demo).
- The textbook never compares actual comparison counts; I added counters and got 20 for merge versus 0 for radix.
- The original note's two merge bounds were off (upper should be 25, not 24.2; lower should be 15); I corrected them by brute force plus DP and added ascending 19 / descending 15 as concrete cases.
- The note only described "collecting the wrong way gives descending"; I printed the full three-pass trace and result, and added two failure experiments: too few digits and negative keys.
- Added the tagged `<=` versus `<` comparison (equal-key groups come out reversed) and the breakdown of the 68 writes (34 into `tmp` + 34 copies back).