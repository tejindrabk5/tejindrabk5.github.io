---
title: "10.2 Insertion sort: 45, 30, and 39 comparisons on 12 numbers — and why binary insertion is not input-independent"
date: 2026-12-20 06:40:00
tags: [C, data structures, insertion sort, shell sort, textbook]
categories: [C Data Structures]
---

Insertion sort opens the sorting chapter, and it is the one algorithm you write by hand most often — and the one whose boundary is easiest to get wrong.

The textbook splits insertion sort into three levels: straight insertion, binary insertion, and Shell sort. All three produce the same sorted output; the difference is entirely in **comparison count** and **move count**. The source counts both on the same 12 numbers:

```
原始：  49  38  65  97  76  13  27  49  55   4  88  21

直接   4  13  21  27  38  49  49  55  65  76  88  97
折半   4  13  21  27  38  49  49  55  65  76  88  97
希尔   4  13  21  27  38  49  49  55  65  76  88  97

算法   比较   移动
直接       45       48
折半       30       48
希尔       39       44
```

## Straight insertion: 45 comparisons, 48 moves

```c
for (i = 1; i < n; i++) {
    t = a[i];
    for (j = i - 1; j >= 0 && (cmp_d++, a[j] > t); j--) { a[j + 1] = a[j]; mov_d++; }
    a[j + 1] = t; mov_d++;
}
```

The inner loop does three jobs at once: test the boundary `j >= 0`, compare `a[j] > t`, and shift `a[j]`. **The easiest line to get wrong is the final `a[j + 1] = t`**: when the loop exits, `j` has stepped one position past the last element greater than `t`, so the insertion slot is `j + 1`. The first time I wrote this I used `a[j] = t`, and the scratch copy exposes the bug immediately:

```
buggy on [38,49]: [49, 49]
buggy on src    : [49, 49, 49, 49, 55, 76, 76, 88, 97, 97, 97, 4]
```

Inserting 49 into `[38, 49]`, the loop stops with `j = 0` because `a[0] = 38` is not greater than 49; writing `a[j] = t` overwrites 38 with 49. On the full 12-number input only four distinct values survive and the trailing 4 never gets inserted.

Comparisons 45, moves 48. The worst case (reverse order) is `n(n-1)/2 = 66` comparisons and the best case (already sorted) is `n - 1 = 11`. The original note said "average is about `n²/4` = 36, so 45 is on the high side" — that average estimate is too low. The exact expected comparison count for straight insertion is:

- When inserting the `i`-th element, its rank among `i + 1` slots is uniform, so it moves `i / 2` times on average, plus one failing comparison (unless it walks all the way to slot 0)
- Summing gives `n(n-1)/4 + n - H_n`, where `H_n` is the harmonic number

For `n = 12`: `33 + 12 - 3.103 = 41.90`. A Monte Carlo run over 20,000 random permutations gives 41.86; enumerating all 720 permutations for `n = 6` gives 11.05, matching `7.5 + 6 - 2.45 = 11.05`. **So 45 is only about 3 comparisons above the average, not far out of line** — the large keys 65 and 97 sit early in this input and stretch the later insertions, but the total stays in the normal range.

## Binary insertion: comparisons cut to 30, moves untouched

```c
lo = 0; hi = i - 1;
while (lo <= hi) {                       /* binary search for the insertion slot */
    mid = (lo + hi) / 2; cmp_b++;
    if (a[mid] > t) hi = mid - 1; else lo = mid + 1;
}
for (j = i - 1; j >= lo; j--) { a[j + 1] = a[j]; mov_b++; }
a[lo] = t; mov_b++;
```

Comparisons drop from 45 to 30; moves stay at 48. **Binary insertion only speeds up finding the slot, not making room for it.** After the slot is known, the whole suffix still has to be shifted right.

The note claims "each element needs `⌈log2(i+1)⌉` comparisons, about 30 in total". That is off in two ways. Listing `⌈log2(i+1)⌉` for `i = 1..11` gives `1, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4`, summing to **33, not 30**. And `⌈log2(i+1)⌉` is only an upper bound: the iteration count depends on which branch each comparison takes. Running three inputs shows it:

```
sorted  direct (11, 11) binary (33, 11) shell (26, 26)
reverse direct (66, 76) binary (26, 76) shell (39, 50)
```

The given unsorted input takes 30 comparisons, the sorted input 33, the reversed input only 26. **Binary insertion is not strictly input-independent**; it is bracketed between `⌊log2(i+1)⌋` and `⌈log2(i+1)⌉` (25 to 33 in total for 12 elements), a narrow band compared with straight insertion's 11 to 66. The practical conclusion still holds: on nearly sorted data straight insertion wins, 11 comparisons against binary's 33.

Scaling up to `n = 5000` random elements, the (comparisons, moves) pairs are:

```
direct (6228850, 6228860)
binary (54504, 6228860)
shell-half  (118721, 121254)
shell-knuth (98478, 100623)
```

Binary insertion cuts comparisons from 6.23 million to 54,504 — about 114 times fewer — **and leaves the move count untouched at 6.23 million**. That contrast makes the point better than the 12-element table. Straight insertion's move count is about `n²/4 = 6.25 million`, matching the formula.

## Shell sort: 39 comparisons, 44 moves — small inputs do not show its value

```c
for (gap = n / 2; gap > 0; gap /= 2)
    for (i = gap; i < n; i++) { ... }
```

For 12 numbers the gaps are 6, 3, 1. At this size Shell sort shows no advantage. Switching to the Knuth sequence (`1, 4, 13, 40…`, which uses gaps 4 and 1 for `n = 12`) on the same data gives 36 comparisons and 42 moves, slightly better than the `n/2` sequence's 39 and 44; at `n = 5000` Knuth gives 98,478 / 100,623 against 118,721 / 121,254, about 17% fewer comparisons. **The gap sequence is not a minor detail.**

At `n = 20000` random elements (Python timings), straight insertion takes 3.33 s and Shell 0.03 s, roughly 130× faster. The C run quoted in the original note was 190 ms vs 3 ms, about 60× — the same order of magnitude, with absolute numbers depending on the platform.

**Shell sort is also unstable.** Running straight insertion and Shell sort on 8 tagged records (`5a 3b 5c 2d 5e 3f 1g 3h`):

```
tagged insert: 1g 2d 3b 3f 3h 5a 5c 5e
tagged shell : 1g 2d 3b 3f 3h 5a 5e 5c
```

Straight insertion preserves `5a 5c 5e`; Shell swaps `5c` and `5e`, because long-distance moves carry equal records past each other — the same mechanism as selection sort. So "insertion sorts are stable" is true only of straight and binary insertion, not Shell.

![Source in the terminal: straight insertion, binary insertion, and Shell sort](/images/c-ds/insertion-sort/01-terminal-code.png)

![Running it: comparison and move counts for the three insertion variants](/images/c-ds/insertion-sort/02-terminal-run.png)

## What I took away

**1. The sentinel trick.** The textbook reserves `a[0]` as a sentinel holding the current element, so the loop condition becomes `a[j] > a[0]` with no `j >= 0` test — the sentinel is guaranteed to stop the scan at slot 0. It is the classic "trade a slot for one comparison", and saving that boundary check pays off for large N. My code uses a temporary `t` and no sentinel slot because it prints the whole array.

**2. The stability test: `>` versus `>=`.** The input has two 49s (at positions 1 and 8), and the output keeps them in order. Changing `>` to `>=` reverses them, as verified with tags in section 10.1.

**3. Binary insertion suits arrays, not lists.** A linked list cannot random-access, so binary search for the slot is impossible there; on an array it saves comparisons but not moves, which only pays off when comparisons are expensive or records are stored indirectly.

**4. The `n/2` gap sequence has two weaknesses.** Even gaps reuse the same residue classes and overlap work, and many elements only participate in the last pass. Knuth (`h = 3h + 1`) and Sedgewick sequences are measurably faster. The complexity of Shell sort has never been proved tightly, precisely because it depends on the gap sequence.

**5. When to use Shell sort:** below about 50 elements straight insertion is enough; above 1000, when in-place sorting and low memory matter, use Shell. It runs around `O(n^1.3)` and needs no auxiliary array — cheaper on space than merge sort (`O(n)` buffer) or quicksort (recursion stack).

## Where this departs from the textbook

- The textbook's `InsertSort` uses `a[0]` as a sentinel; I use a temporary variable `t`.
- The textbook's binary insertion compares `a[mid]` against the sentinel inside the `while`; the logic is the same with one less index offset.
- The textbook does not count moves; I added counters so that "binary insertion saves comparisons but not moves" is visible directly.
- Four additions beyond the book: a reproduction of the `a[j] = t` bug, a three-input comparison of binary insertion counts that corrects "input-independent", `n = 5000` numbers for all three algorithms, and a tagged test showing Shell sort is unstable.