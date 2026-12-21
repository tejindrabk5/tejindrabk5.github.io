---
title: "11.3–11.4 Replacement selection and the best merge tree: 6 records of memory produce 11-record runs, 3 runs replace 5 at 49 record I/Os — but “120 down to 74” splices two different examples"
date: 2026-12-22 06:40:00
tags: [C, data structures, external sorting, replacement selection, Huffman, textbook]
categories: [C Data Structures]
---

External sorting from the previous section has a hard limit: **the number of initial runs is pinned by memory size**, `n/M` runs and not one fewer. This section attacks both ends of the problem — **replacement selection up front makes each run longer (fewer runs), and the best merge tree at the back lets short runs merge first (cheaper per pass).**

The program prints both examples:

```
置换-选择排序（内存 6 个，共 30 条记录）：
  2 4 8 15 19 21 33 45 51 62 70  段 1：11 条
  1 3 9 11 27 30 39 41 50 55 66  段 2：11 条
  7 12 18 26 35 44 60 71  段 3：8 条

  共 3 个段，合计 30 条（朴素“读满就排”会有 5 个段）

最佳归并树：6 个段，长度 9 7 5 4 3 2，2 路归并
  合并顺序：(2+3=5) (4+5=9) (5+7=12) (9+9=18) (12+18=30) 
  总 I/O = 74 条（每次合并都把两段全读写一遍）
  对比按原顺序从左到右合并（9+7→16, +5→21, +4→25, +3→28, +2→30）：120 条，多 62%
```

The headline "5 runs squeezed into 3, I/O from 120 down to 74" is actually **half of one example and half of another**: the 3 runs come from the 30-record example, while 74 and 120 come from the six-run example (9 7 5 4 3 2). Let me get each example's arithmetic straight first, then look at the `>=` and the dummy-run rule in replacement selection.

## Replacement selection: 6 records of memory, 11-record runs

**Memory holds 6 records, yet the program writes 11-record sorted runs.** Run length is no longer bounded by memory capacity — that is the trick.

In one sentence: keep a min-heap in memory (the `heap[]` array in the code) and **emit the root while pulling one new record from the input stream**. If the newcomer is >= what was just emitted, it can still extend this run and goes back into the heap; otherwise it belongs to the next run and is parked aside (`fu[]`). When the heap empties, the run is closed and the parked records are pushed back to start the next one.

```c
v = pop(heap, &hn);                 /* take the smallest and emit it */
int nx = next_input();
if (nx >= v) push(heap, &hn, nx);   /* can stay in this run */
else push(fu, &fn, nx);             /* keep for the next run */
```

**That `nx >= v` test is the crux.** As long as the newcomer is not smaller than what was just emitted, the run's non-decreasing order is intact and it can stay. This is also what lets a run outgrow memory: the heap always holds M rolling candidates, one leaves and one comes in, and as long as the newcomer fits, the run keeps writing. How long it grows on average is a question for simulation, below.

![Source in the terminal: variable-length initial runs from replacement selection plus a Huffman merge tree](/images/c-ds/replacement-selection/01-terminal-code.png)

## Flipping `>=` to `>`: invisible on the sample, 5x on all-equal input

The original note says the equality in `nx >= v` affects stability and run length, and that `>` pushes equal elements into the next run, shortening it. I re-ran the same logic (min-heap + `fu` array) in Python with both operators:

| Input | `>=` | `>` |
|---|---|---|
| The 30-record sample (all distinct) | [11, 11, 8] | [11, 11, 8] |
| 30 records all equal (5), M=6 | [30], 1 run | [6, 6, 6, 6, 6], 5 runs |
| [3,1,2] repeated 4 times, M=3 | [5, 6, 1], 3 runs | [4, 3, 3, 2], 4 runs |

The answer splits in two: **the sample happens to contain no duplicate values, so `>` and `>=` produce identical output** — looking only at this 30-record example you would never notice what the equality does. **Once duplicates are present, `>` shunts every equal element into the next run**: on all-equal input `>=` finishes in one 30-record run, while `>` collapses to five runs of exactly M each, no better than "fill M, sort, dump". The textbook's `>=` is right, and on duplicate-heavy keys (say sorting by a 0/1 flag) the effect is large.

Also, sizing `fu[M]` at M is **exactly enough**: every step pops one from the heap and pushes one into either the heap or fu, so `heap size + fu size` stays equal to M (it only decreases once the input is exhausted). fu can hold at most M records and never overflows.

## What the average run length really is: four sizes, 2,000 simulations

The original note says "average run length reaches 2M — on random data, about half of new elements fit". The first half is an asymptotic statement; the second is a loose explanation. I simulated the same algorithm on random permutations 2,000 times per configuration (20 trials for the N=100000 row):

| N | M | Average runs | Naive runs `ceil(N/M)` | Average run length | Run length / M |
|---|---|---|---|---|---|
| 30 | 6 | 3.33 | 5 | 9.0 | 1.50 |
| 200 | 20 | 5.99 | 10 | 33.4 | 1.67 |
| 1000 | 100 | 6.00 | 10 | 166.7 | 1.67 |
| 100000 | 1000 | 51.00 | 100 | 1960.8 | 1.96 |

Two things stand out:

- **At M=6 the average run length is only 1.50M; it takes M=1000 to reach 1.96M.** The 11 / 11 / 8 runs of this 30-record sample (average 10 records = 1.67M) are **better than average** — over 2,000 trials with N=30, M=6 the mean was 3.33 runs, and this sample used 3. Quoting the 11-record run as "2M on average" overestimates.
- "About half the new elements fit" is only intuition. At M=1000 each run emits about 2,000 records; whether an element fits depends on its size relative to the current heap top (the last emitted value), and as the top climbs the probability changes too — it is not a constant 1/2. **The only trustworthy numbers here are the simulated ones.**

## Best merge tree: 74 against 120 is about merge order, not replacement selection

When run lengths differ (9 7 5 4 3 2), the merge order changes total I/O. The textbook uses a Huffman tree: **always merge the two shortest runs**.

```
合并顺序：(2+3=5) (4+5=9) (5+7=12) (9+9=18) (12+18=30)
总 I/O = 5 + 9 + 12 + 18 + 30 = 74
```

Merging left to right in the original order (9+7→16, 16+5→21, 21+4→25, 25+3→28, 28+2→30) costs `16 + 21 + 25 + 28 + 30 = 120`. **74 vs 120: 38% less, or 120 is 62% more than 74.**

I enumerated every binary merge tree over those six weights: **the minimum is 74, the maximum is 120, and there are 47 distinct totals.** So 120 is not some arbitrary order — it is the worst possible (merge the two largest each time), while 74 is the optimal Huffman tree. In that light, 74 and 120 compare **two merge orders of the same six runs**.

But the headline spliced two examples together. Now the real before/after of replacement selection **within the same 30-record example**:

| Scheme | Runs | 2-way best merge (Huffman) | 2-way left-to-right merge |
|---|---|---|---|
| Naive "fill and sort" | 5 runs × 6 records | 72 | 84 |
| Replacement selection | 3 runs [11, 11, 8] | 49 | 52 |

- Naive 5 runs (6,6,6,6,6): Huffman `6+6=12, 6+6=12, 6+12=18, 12+18=30`, total `12+12+18+30 = 72` (enumerated min 72, max 84)
- Replacement selection 3 runs (11,11,8): Huffman `8+11=19, 11+19=30`, total `19+30 = 49` (enumerated min 49, max 52)

**Within the same example, replacement selection cuts I/O from 72 to 49, a 32% saving**; if both sides use the naive left-to-right merge, it is 84 → 52, a 38% saving. That is how "from X down to Y" should have been written.

![Running it: initial run length distribution and merge-tree weighted path length](/images/c-ds/replacement-selection/02-terminal-run.png)

## The dummy-run claim needs rewriting: 2-way merging never needs dummy runs

Takeaway #3 of the original note says:

> For example, with 2-way merging 6 runs just pair up into 3 pairs; with 5 runs, you have to add a zero-length dummy run.

That is wrong. **The dummy-run rule is `(m - 1) mod (k - 1) = 0` for a full k-ary tree; with k = 2 the divisor is 1, every m is 0 mod 1, so 2-way merging never needs a dummy.** Six runs don't work because they "happen to pair into 3 pairs" — five runs merge just as well: the 5 × 6 table above built a Huffman tree without any dummy and cost 72. The program's six-run example adds no dummy either.

Dummy runs only appear for k >= 3:

- k = 3, four runs [9,7,5,4]: `(4-1) mod 2 = 1 ≠ 0` → one zero-length dummy; cost 34 (`0+4+5=9`, `7+9+9=25`, total 34)
- k = 3, five runs: `(5-1) mod 2 = 0` → none needed
- k = 3, six runs: `(6-1) mod 2 = 1` → one dummy needed

So the "where this departs" line in the original note ("my six-run example happens to be a multiple of 2, so it never triggered a dummy") stems from the same confusion: **with 2-way, a dummy is never triggered at all.**

## What I took away

**1. The heap in replacement selection is mandatory; you cannot just sort an array.** New elements have to be inserted **dynamically** while order is maintained, and a static sort cannot do that incrementally. That is the essential difference from "fill M, sort, dump".

**2. The equality in `nx >= v` is not decoration.** The sample has no duplicates so you cannot see the difference; on all-equal input `>=` produces one 30-record run while `>` falls back to five runs of length M. The textbook uses `>=`; keep it, especially with duplicate-heavy keys.

**3. The best merge tree is a Huffman tree, but keep the two comparisons apart.** Same runs, different merge order (74 vs 120; 47 distinct costs, min 74, max 120); same example, before and after replacement selection (72 vs 49). Those two sentences must not be mashed into one.

**4. Dummy runs belong to k >= 3 only.** The criterion is `(m-1) mod (k-1) = 0`, and k=2 always satisfies it. A dummy has weight 0: it changes the tree shape, not the cost.

**5. Average run length 2M is asymptotic.** Measured 1.50M at M=6, 1.67M at M=20 and M=100, 1.96M at M=1000; "about half the new elements fit" is not a reliable explanation. Don't estimate run counts with 2M when M is small.

**6. In real systems replacement selection is a bonus, not the main event.** The bottleneck is I/O: every emitted record costs one read, and seek time dominates. Modern external sorting leans toward larger initial runs plus higher k, rather than squeezing run length.

**7. Together the two algorithms give the full external-sorting pipeline**: replacement selection produces long, few initial runs; k-way merging cuts the number of passes; the best merge tree adjusts the merge order when run lengths differ. All three target one quantity: total records read and written.

## Where this departs from the textbook

- The textbook's replacement selection picks the minimum with a loser tree; I use a min-heap (equivalent, and a heap is easier to get right).
- The textbook's `fu[]` is the "pending area outside the output buffer"; I use a plain array of capacity M (the invariant `heap + fu = M` guarantees no overflow).
- The textbook's best merge tree handles dummy runs; I added k=3 examples (four runs need one dummy, cost 34; five runs need none) and corrected the original note's "2-way with 5 runs needs a dummy, 6 runs pair up into 3 pairs" — 2-way never needs one.
- The original note's headline splices "5 runs into 3" from the 30-record example with "120 down to 74" from the six-run example; within one example the real saving from replacement selection is 72 → 49 (32%), and 74 vs 120 is purely merge order.
- The original note never tested `>` against `>=`; I did: identical on the duplicate-free sample; on all-equal input `>=` gives one 30-record run and `>` gives five runs of 6; on [3,1,2] repeated four times with M=3, `>=` gives 3 runs and `>` gives 4.
- The original note says "average run length reaches 2M"; I ran 2,000 randomized trials giving measured averages for M=6/20/100/1000 (1.50M to 1.96M), and noted that the sample's 11-record runs are above average.
- The original note only summed record counts for merge-tree cost; I enumerated all 47 merge trees over the six runs and confirmed the cost range [74, 120].