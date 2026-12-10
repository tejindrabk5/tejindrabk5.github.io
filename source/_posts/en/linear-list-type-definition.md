---
title: "2.1 Defining the linear list: the textbook's upper bound is three comparisons short"
date: 2026-12-11 06:20:00
tags: [C, data structures, linear list, textbook]
categories: [C Data Structures]
---

Section 2.1 is the only section in this chapter with no code: it gives the linear list ADT, then uses Example 2-1 to merge set B into set A. Everything in 2.2 (sequential list) and 2.3 (linked list) is that same ADT with a different storage underneath.

I copied Example 2-1, ran it, and added a comparison counter to check the textbook's claim of "time complexity O(ListLength(A) × ListLength(B))". The counter said 31. `4 × 7 = 28`.

The gap of three is not a typo. It is the most interesting part of the section.

## Example 2-1 as written

```c
void Union(int A[], int *lenA, const int B[], int lenB) {
    int j;
    for (j = 0; j < lenB; j++)
        if (locate(A, *lenA, B[j]) < 0) {
            if (*lenA >= LIST_INIT_SIZE) { printf("table full, B[%d]=%d does not fit\n", j, B[j]); continue; }
            A[(*lenA)++] = B[j];
        }
}
```

`locate` is the textbook's `LocateElem(A, e, equal)` with the callback collapsed to integer equality. Function pointers can wait for an example that actually needs polymorphism; the point of this section is iteration count, not how the comparison is written.

```c
static int locate(const int A[], int len, int e) {
    int i;
    for (i = 0; i < len; i++) { g_cmp++; if (A[i] == e) return i; }
    return -1;
}
```

`g_cmp` sits in the innermost loop, one increment per comparison. `locate` returns the moment it hits a match, so "not found" scans the whole table while "found" stops early. That early return is what will make the two merge directions differ by a third.

## Where 31 comes from

The textbook's bound assumes both tables keep their length: seven outer iterations, each searching four elements, at most 28 comparisons.

In the real run, A grows. By the time the fifth element of B arrives, A holds five elements; by the sixth, six. `locate` is called with the current `*lenA`, not the original 4 — `Union` receives a pointer, so the length updates as insertions happen.

```
A = 7 5 3 11   (len=4)
B = 2 6 3 9 5 11 30   (len=7)
A union B = 7 5 3 11 2 6 9 30   (len=8)

comparisons = 31, textbook bound lenA*lenB = 28
```

The extra three come from three successful appends. Element 6 enters when the table is length 5, one extra scan; element 9 when it is 6, two extra; element 30 when it is 7, three extra. That is exactly 31 − 28.

So `O(lenA × lenB)` is not wrong — it is an asymptotic upper bound, and a constant of 3 is irrelevant as n grows. It goes wrong the moment you use it as an exact count: size your buffer or your performance budget with it, and that 3 scales into something proportional to n.

The exact bound looks like `lenB × (lenA + lenB - 1)`, or you can just count.

![Source in the terminal: locate is called with the current table length](/images/c-ds/linear-list-type-definition/01-terminal-code.png)

## Merge the other way and the number changes

Same data, but merge A into B instead of B into A:

```
A' from the same data = 2 6 3 9 5 11 30 7   (len=8)
comparisons = 21 (different order, different count)
```

Same resulting set, 31 comparisons become 21. The reason is simple: when the larger table is the base, each element to be inserted is more likely to hit a match early, so `locate` returns before scanning to the end.

```
A into B: 31   (small table as base, mostly misses, every scan runs to the end)
B into A: 21   (large table as base, high hit rate, returns halfway)
```

In 2.2 this becomes two concrete quantities: sequential-list `ListInsert` moves n/2 elements on average, linked-list `ListInsert` moves none. The 31-versus-21 gap here is the prototype for those averages — **"cost depends on where the data lands" already exists at the array-index level, long before linked lists enter the picture.**

![Running it: two merge directions, two different counts](/images/c-ds/linear-list-type-definition/02-terminal-run.png)

## Why the "table full" branch is never triggered here

I set `LIST_INIT_SIZE` to 20, `A` starts with 4 elements, `B` has 7, so the merged table tops out at 11 and never fills. That print never fires.

The choice is deliberate. Lower the limit to 8 and it fires, but then the demo can no longer show a complete merge; leave it at 20 and the `if (*lenA >= LIST_INIT_SIZE)` branch is never exercised. The textbook's `Union` skips the check entirely and writes `A[lenA++] = e`, on the assumption that the table is large enough.

**"It will never be full" is where every out-of-bounds bug starts.** One omitted check saves a line and costs you a corrupted heap at some point. Worse, these bugs often do not crash in debug builds: the extra writes land in alignment padding, the program runs quietly, and the failure only shows up when the release build's allocator behaves differently.

So the check stays, even though this run cannot reach it. Actually exercising it needs a separate case with `lenA = 20` — that is test-suite work and does not belong in a demo.

## One ADT, several implementations

Section 2.1 gives the ADT layer: `InitList`, `DestroyList`, `ListInsert`, `ListDelete`, `LocateElem`, `ListTraverse` — not one line of implementation. At the time it reads like padding. By 2.2 it makes sense.

| Operation | Sequential list | Linked list |
|---|---|---|
| `ListInsert` | moves n/2 elements on average | O(1) pointer rewiring, but you must find the position |
| `LocateElem` | contiguous, cache-friendly | node-by-node chase, cache-hostile |
| Space | preallocated, possibly wasted | allocated on demand, one extra pointer per node |

Same ADT, two storages, completely different performance table. That is why the interface comes first: **only with a fixed interface does "swap the implementation, keep the caller" become a statement rather than a wish.** Section 1.3 made the argument abstractly; 2.1 lands it on a concrete data structure.

## What I took away

**1. An asymptotic bound is not an exact count.** The textbook says `O(lenA × lenB)`, I measured 31 against `4 × 7 = 28`. The textbook is not wrong; I was reading a bound as an equality. **A constant factor inside `O()` can be anything, and three comparisons is well within tolerance.**

**2. When the table grows, the bound has to grow with it.** The exact bound is something like `lenB × (lenA + lenB - 1)`, because every successful insert makes `locate` scan one more element. **Any time the loop body changes the loop's bound, redo the analysis.**

**3. Merge direction changes the cost, not the result.** A into B takes 31 comparisons, B into A takes 21. **That is where constant factors actually come from: not mysticism, hit rate.**

**4. A counter is the cheapest way to turn a bound into a fact.** A `g_cmp++` costs nothing, and it tells you within thirty seconds of writing the code whether your derivation holds. **Any loop-based algorithm should carry a counter on its first run.**

**5. Skip the full-table branch and you are writing out of bounds.** The textbook assumes space and writes `A[lenA++] = e` directly. I set `LIST_INIT_SIZE = 20` precisely so the table can actually fill. **"Assume it never fills" is the source of every out-of-bounds bug.**

**6. Deduplicating through `locate` makes the union O(n×m).** If both sets are sorted, a merge-style union drops it to O(n+m) — **that is the two-pointer scheme from 2.4 polynomial addition, the same idea in a different costume.**

## Where this departs from the textbook

- `LIST_INIT_SIZE` is 100 in the textbook; I lowered it to 20 so the "table full" branch is reachable in principle
- The textbook's `Union` has no capacity check (it assumes space); I added one, otherwise it writes out of bounds
- The `g_cmp` counter is not textbook code; it exists so the count is a printable number
- The textbook's `LocateElem` takes an `equal` function pointer; I wrote integer comparison directly and left function pointers for an example that needs them
