---
title: "Heapsort: printing every sift"
date: 2026-12-03 22:20:00
tags: [C, data structures, heap, heapsort]
categories: [C Data Structures]
---

The textbook splits heapsort into two stages: build the heap, then repeatedly take the top.

What actually blocked me was not either stage but **the indices**. The textbook's array starts at 1, so children are `2i` and `2i+1`. C's arrays start at 0, so children are `2i+1` and `2i+2`. Off by one cell and `sift` falls apart entirely.

This time I wrote 0-based only, and printed the array after every pass to watch what it does.

## The data

`49 38 65 1 76 13 27 99`, with `99` deliberately placed last — it sits in the leaf layer, exactly where heap construction is most likely to miss it.

## Building the heap: four moves

```
  sift moves while building: 4
  heap            99  76  65  38  49  13  27   1
  heap property holds? yes   a[0] is the max: 99
```

Sifting runs backwards from `n/2 - 1 = 3`. Why there? Because every index `>= n/2` is a leaf, and a leaf is a heap by itself. With n=8, indices 4 to 7 are leaves, so start at 3.

Eight elements become a heap after four moves. That is the intuitive origin of "building a heap is `O(n)`, not `O(n log n)`" — **most nodes live near the bottom and sink only a short distance**; only the root can travel the whole way.

`IsHeap` is mine, two lines: every node is at least as large as its children. It prints `yes`, so this really is a max-heap. Without that check the array proves nothing — `99 76 65 38 49 13 27 1` is not sorted in any obvious way, it merely satisfies the parent-child relation.

## Taking the top: watching the sorted part grow

```
  after swap      76  49  65  38   1  13  27  99
  after swap      65  49  27  38   1  13  76  99
  after swap      49  38  27  13   1  65  76  99
  after swap      38  13  27   1  49  65  76  99
  after swap      27  13   1  38  49  65  76  99
  after swap      13   1  27  38  49  65  76  99
  after swap       1  13  27  38  49  65  76  99
```

Each row does two things: swap `a[0]` (the current maximum) to the end of the unsorted part, then sift the first `end` elements again.

Watch the right edge: `99` lands once and never moves again, same for `76`, same for `65`. **The sorted suffix grows one cell at a time from the right**, each time adding the current largest.

That is structurally selection sort — "take the maximum each round and put it at the end". The difference is that selection sort scans to find it (`O(n)`), while the heap brings the next maximum up with a `sift` in `O(log n)`.

## That `key` variable is not optional

```c
int key = a[i];
while (c < n) {
    if (c + 1 < n && a[c + 1] > a[c]) ++c;
    if (key >= a[c]) break;
    a[i] = a[c];          /* child moves up, this is not a swap */
    i = c; c = 2 * i + 1;
}
a[i] = key;               /* finally drop key back into the hole */
```

I wrote the standard `swap(a[i], a[c])` first, swapping once per level. Same result, three times the assignments:

```
  sift moves: build 4 + take-out 9 = 13, plus 7 heap-end swaps
  a swap-based sift needs 3 assignments per level, 39 here
```

Thirteen element moves become 39 assignments if you swap. Moving data around in memory costs something, especially when an element is a large struct. Which is why the textbook calls this "filtering" rather than "swapping" — **it really is pulling one value out of the top, letting children fill the hole upward, and burying the value again at the end**.

## A hypothesis I could not confirm

I wanted to demonstrate that starting the build at `n/2` instead of `n/2 - 1` skips the last non-leaf and breaks the heap property.

On this data, moving the start from `n/2 - 1` to `n/2` produced **identical output**:

```
  heap            99  76  65  38  49  13  27   1
  heap property holds? yes   <- a[3]=38, a[7]=1
```

The reason, which I worked out afterwards: after skipping index 3, by the time the sift reaches index 1, its children include the skipped cell, and the sift pulls the larger value up anyway — **the error gets silently repaired by the level above**.

Which says something: **broken code does not necessarily give itself away immediately**. Had I not stared at `a[3]` and `a[7]` for a moment, I would have concluded that the starting index does not matter. Change the data — arrange for the skipped position to have no upper level to rescue it — and it breaks. That kind of "sometimes right" bug is the hardest to find.

To check it properly you need something like `IsHeap`, which **tests the invariant directly**, rather than looking at whether the final order is correct: the last stage always produces a sorted array, and a correct final order does not mean every intermediate step was right.

## Complexity

- Build: `O(n)`, for the reason above — most nodes sit near the bottom.
- Each take-and-sift: `O(log n)`, done `n-1` times.
- Total: `O(n log n)`, and **in place**, no extra array.
- Not stable: equal elements get reordered by the swaps, same as quicksort.

Against quicksort, heapsort has `O(n log n)` worst case (quicksort is `O(n²)` worst case), but a larger constant and unfriendly cache behaviour (jumping to `2i+1`), so in practice it usually runs slower. Its good case is "I only need the top k": build once, take k times, stop.

![Xcode: the IsHeap and IsSorted checks, and the hole-based SiftDown](/images/c-ds/heap-sort/01-xcode-heap.png)

![Terminal: building the heap, seven extractions, move counts](/images/c-ds/heap-sort/02-terminal-run.png)

## That is the batch

From the sequential list in 2.2 to heapsort in 10.3, fifteen posts. Looking back, almost none of the traps were in the algorithms. They were in **choosing the wrong way to verify**:

Hanoi with every step count right and every move wrong, the floating-point residue in polynomial addition, KMP's counter counting the `j == 0` case, the BST whose inorder is still "sorted" while the node count never dropped — all of them "the output looks right" traps.

What actually works is three things: print intermediate state, check two implementations against each other, and **test the invariant directly** (heap property, BST property, queue length).

---

**Reproducing it**: [heap.c](/c-ds/heap-sort/heap.c).
