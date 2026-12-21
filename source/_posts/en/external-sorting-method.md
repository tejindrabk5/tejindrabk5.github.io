---
title: "11.1 External sorting: 2-way does 7 passes and 1.4M record I/Os, 8-way does 3 passes and 600K — the saving is 57%, not 55%, and comparisons are not 3x either"
date: 2026-12-22 06:40:00
tags: [C, data structures, external sorting, k-way merge, textbook]
categories: [C Data Structures]
---

The one-line summary of section 11.1: **external sorting = generate initial runs + merge in several passes**. The textbook's explanation for why k-way merge is faster stops at "fewer reads and writes". How much fewer, and what that does to the comparison count, is something you have to measure yourself.

100,000 records, memory holds only 1,000 at a time. Here is what the program prints:

```
% clang -std=c99 -Wall -Wextra -O2 -o tm timing.c && ./tm
N = 100000 条，内存 1000 条 → 100 个初始段
第 1 步  读 + 内部 qsort + 写回：   7.4 ms（I/O 200000 条）
第 2 步  2 路归并（7 趟）：        17.2 ms（I/O 1400000 条）
第 3 步  8 路归并（3 趟）：         6.6 ms（I/O 600000 条）

时间构成（以 2 路那条链路为分母）：
  生成初始段（内部排序为主） 30%
  归并阶段（外存读写为主）   70%

2 路 7 趟 vs 8 路 3 趟：多路归并把 I/O 砍掉 62%，
这就是“k 越大越快”的全部理由——不是比较次数变了，是趟数变了。
```

That last percentage moves on every run — across six runs I saw 54, 56, 58 and 62, and the screenshot in the original note shows 55. The reason is that **the line doesn't print a record count at all; it prints a wall-clock difference**:

```c
printf("\n2 路 %d 趟 vs 8 路 %d 趟：多路归并把 I/O 砍掉 %.0f%%，\n",
       p2, p8, 100.0 * ((t3 - t2) - (now_ms() - t4)) / (t3 - t2));
```

`t3 - t2` is the elapsed time of the 2-way merge and `now_ms() - t4` is the elapsed time of the 8-way merge. `io_r` and `io_w` are sitting right there and never make it into the expression. So the original note's "55% I/O cut" is really a timing ratio. **Counted in records, the cut is 57.1%; count the initial run generation too and it is 50%.**

![Source in the terminal: initial runs plus I/O counters for the 2-way and 8-way merges](/images/c-ds/external-sorting-method/01-terminal-code.png)

## First, do the I/O arithmetic: 200K for the runs, 200K per pass

With `N = 100000`, `M = 1000`, you get `R = N / M = 100` initial runs.

Step one is read a chunk, sort it, write it back:

```c
while ((n = fread(buf, sizeof(int), M, in)) > 0) {
    qsort(buf, n, sizeof(int), cmpi);       /* sort in memory with qsort, O(M log M) */
    fwrite(buf, sizeof(int), n, out);
    io_r += n; io_w += n;
}
```

Every record is read once and written once, so **I/O = 2N = 200,000 records** — the theoretical floor for external sorting, because you cannot avoid bringing the data in and sending it out at least once. That is the `I/O 200000 条` printed by `make_runs`.

From step two on, every merge pass also reads all N records and writes all N back, so **every pass costs exactly 2N**. Which gives:

| Scheme | Passes | Merge-phase I/O (records) | Including the runs (records) | Saved vs 2-way |
|---|---|---|---|---|
| 2-way merge | `ceil(log2 100) = 7` | 1,400,000 | 1,600,000 | — |
| 8-way merge | `ceil(log8 100) = 3` | 600,000 | 800,000 | 57.1% / 50.0% |

The original note's "1.4M → 600K, a 55% cut" is column 3 of that table: `(1400000 - 600000) / 1400000 = 57.1%`. Once the initial runs are included in column 4, the reduction is only half that. **When people say "k-way merge saves I/O" they normally mean the merge phase only, and it is worth saying which denominator you are using.**

Where do the pass counts come from? Pair up 100 runs 2 at a time: `100 → 50 → 25 → 13 → 7 → 4 → 2 → 1`, seven passes, matching `ceil(log2 100) = 7`. Group 100 runs 8 at a time: `100 → 13 → 2 → 1`, three passes, matching `ceil(log8 100) = 3`. The `groups = (nseg + k - 1) / k` in `full_merge` is that ceiling division.

## Second: the 8-way merge does 13.75N comparisons, not 21N

The original note argued:

> A 2-way merge compares once per output, so 7 passes cost 7N comparisons. An 8-way merge has to pick the smallest of 8 runs per output, at most 7 comparisons, so 3 passes cost 21N — three times as many comparisons as 2-way.

I dropped a `g_cmp++` into the `if (alive[i] && (best < 0 || h[i] < h[best]))` in `merge_k` and measured:

```
2 路：比较 687,804 次（6.88N）
8 路：比较 1,375,314 次（13.75N）
倍数：2.00 倍
```

**Not 3x — 2x.** The pass-by-pass breakdown explains it:

| Pass | Groups | Comparisons |
|---|---|---|
| Pass 1 | 12 groups of 8-way + 1 group of 4-way | 671,415 + 11,986 = 683,401 |
| Pass 2 | 1 group of 8-way + 1 group of 5-way | 447,958 + 143,959 = 591,917 |
| Pass 3 | 1 group of 2-way | 99,996 |

Three things bring 21N down:

1. **The passes are not all full 8-way.** 100 runs split into 13 groups (12 of size 8 and one of size 4), leaving 13 runs; pass 2 splits them into 8 + 5; pass 3 has only 2 runs left, so it is a 2-way merge costing 99,996 comparisons. The 21N estimate assumed three full 8-way passes.
2. **The first candidate in each group is free.** `best < 0` short-circuits, so the first live run becomes the candidate without a comparison. A full 8-way group therefore compares at most 7 times per output. Pass 1 emits 8,000 records per 8-way group and recorded 55,950 comparisons, essentially `7 × 8000 = 56,000`.
3. **Runs run dry early.** Once `alive[i]` is false the run stops competing, and the later you get in a pass, the fewer live runs remain.

The same applies to the 2-way figure of 687,804: each full group compares at most `2 - 1 = 1` time, so 7 passes have a ceiling of 700,000, and the missing 12,196 are the comparisons saved when runs hit the end.

So "is 8-way slower or faster than 2-way" needs a split answer: **twice the comparisons and a pricier selection loop, but only 43% of the I/O — 6.6 ms against 17.2 ms, 2.6x faster.**

![Running it: 19.2 ms split into 31% run generation and 69% merge](/images/c-ds/external-sorting-method/02-terminal-run.png)

## Third: sweeping k from 2 to 100 — the full trade curve

With `KMAX` temporarily raised to 512, on the same data and the same 100 initial runs, sweeping k gives (column 3 is merge-phase I/O, without the initial runs):

| k | Passes | Merge I/O (records) | Comparisons | Comparisons per element |
|---|---|---|---|---|
| 2 | 7 | 1,400,000 | 687,804 | 6.88 |
| 3 | 5 | 1,000,000 | 857,720 | 8.58 |
| 4 | 4 | 800,000 | 951,627 | 9.52 |
| 5 | 3 | 600,000 | 1,099,573 | 11.00 |
| 6 | 3 | 600,000 | 1,163,476 | 11.63 |
| 8 | 3 | 600,000 | 1,375,314 | 13.75 |
| 10 | 2 | 400,000 | 1,799,125 | 17.99 |
| 12 | 2 | 400,000 | 1,866,947 | 18.67 |
| 16 | 2 | 400,000 | 2,050,627 | 20.51 |
| 25 | 2 | 400,000 | 2,697,901 | 26.98 |
| 32 | 2 | 400,000 | 3,285,329 | 32.85 |
| 50 | 2 | 400,000 | 4,995,728 | 49.96 |
| 64 | 2 | 400,000 | 5,387,452 | 53.87 |
| 100 | 1 | 200,000 | 9,891,363 | 98.91 |

A few readings:

- The pass count is a staircase: `7 → 5 → 4 → 3 → 3 → 3 → 2 → ... → 1`. From k=10 through k=64 every setting takes 2 passes and 400,000 records, so **in that whole range raising k only buys extra comparisons**; I/O drops again only at k=100, which swallows all 100 runs in a single pass and halves it to 200,000.
- The k=100 row is a one-pass merge: 200,000 record I/Os (merge phase), 86% less than 2-way, but 9,891,363 comparisons ≈ `99 × N` — every output scans 100 run heads linearly, 13.4x the 2-way count. **That trade only pays when comparisons are memory operations and I/O is disk operations.** If comparisons themselves miss in cache, k above 64 is not a good idea.
- Linear scanning for the minimum costs `O(k)` per output; the textbook's loser tree brings that down to `O(log k)` — 7 levels instead of 99 comparisons at k=100, which is the entire reason loser trees exist. This program scans linearly, so the per-element comparison column rises directly with k.

## Fourth: two boundaries in this program that are easy to miss

**1. `KMAX = 16` puts a ceiling on k.** In `merge_k`, `Src src[KMAX]` is a fixed-size stack array, and so is `char *sel[KMAX]` in `full_merge`. The sweep above only ran after I raised `KMAX` to 512. Calling the stock program with `k = 32` writes `sel[32]` over whatever lives next on the stack, and the compiler says nothing because k is a runtime variable. The original note's takeaway #7 about "the run-name array was too small and SIGSEGV" is the same class of mistake, except this time it hides behind "k is just a parameter".

**2. The merge buffers are not inside the 1,000-record memory budget.** With `BUFSZ = 500` and k=8, the 8 input buffers plus 1 output buffer occupy `9 × 500 × 4 B = 18 KB`, while "memory holds 1,000 records" means `1000 × 4 B = 4 KB` — **the merge phase actually uses 4.5x the stated memory**. Only `make_runs`'s `malloc(sizeof(int) * M)` is bounded by M; the `int buf[BUFSZ]` inside `Src` lives on the stack and the program never counts it. Takeaway #2 of the original note ("with 1,000 records and a 500-record buffer you can afford 3–4 ways") points in the right direction, but in this code k=8 runs for reasons that have nothing to do with that budget. If the total really had to fit in 1,000 ints, 8 ways (8 in + 1 out) would leave 111 ints, 444 bytes, per buffer — not even one 4 KB disk page.

## Fifth: page-aligned BUFSZ and -O0 vs -O2 — two effects I could not measure

The original note claimed `BUFSZ` should be `4 KB / sizeof(int) = 1024` rather than an arbitrary 500. Rebuilding with 256, 500, 1024 and 2048 and running each twice at `-O2`, the 2-way merge took:

| BUFSZ | Run 1 | Run 2 |
|---|---|---|
| 256 | 17.3 ms | 18.5 ms |
| 500 | 17.8 ms | 15.9 ms |
| 1024 | 14.9 ms | 16.0 ms |
| 2048 | 15.0 ms | 15.6 ms |

The gap between two runs of the same setting (17.8 vs 15.9 for 500) is larger than the gap between settings, so **this data cannot show any page-alignment gain**. The reason is simple: 100,000 ints is only 400 KB, the whole thing sits in the OS page cache, the run lasts about 20 ms, and `clock()` has roughly 1 ms resolution — the noise swallows anything in the 10% range. Page alignment is real for disks; to measure it you need files of hundreds of megabytes.

The `-O0` vs `-O2` difference is stable, though: at `-O0` the two runs split 34%/66% and 33%/67%, while at `-O2` eight runs landed between 27%–31% and 69%–73%. **The optimization level pushes the merge share from 66% to about 70%**, consistent with the intuition that `-O2` speeds up run generation and leaves merge dominating. The original note says real systems are "80%+ merge"; on this machine I get 70%. To push it higher you need larger data or real disk I/O.

One small tail: after a run the directory still contains `pass6_00.dat` (the output of the last 2-way pass) and `pass2_00.dat` (the output of the last 8-way pass). `full_merge` only deletes each group's inputs, and `main` only removes `in.dat` and `seg000.dat`, so the final output of each language is never cleaned up.

## What I took away

**1. I/O count is the only cost that matters in external sorting; comparisons are not.** In memory a comparison or a move is nanoseconds; a random disk read is tens of microseconds to milliseconds — three to seven orders of magnitude. The k=100 row proves it: 14x the comparisons, 1/7 the I/O; on a real disk, k=100 wins by a mile.

**2. Bigger k is not free — it eats buffers.** Every input run needs its own buffer, so a k-way merge needs at least `k + 1` buffers. Under a fixed memory budget the number of buffers and the size of each buffer compete: raise k far enough and each buffer cannot hold a single disk page, turning sequential reads into small-block I/O.

**3. Sequential I/O is an order of magnitude cheaper than random I/O.** Merging reads forward and writes forward — the access pattern disks are best at. That is why intermediate files are plain sequential scratch files: no index, no jumping around by key.

**4. Page-aligned buffers matter on real disks, but don't claim to have measured it on a 400 KB file.** The BUFSZ sweep from 256 to 2048 was entirely inside the noise, so I wrote "not measurable".

**5. What I measured lives in the page cache, so the milliseconds are optimistic.** 400 KB never touches the platter. A spinning disk would be 100x slower and an SSD 10x; the **ratios** (57% less I/O for 8-way over 2-way) hold, because both are governed by the same record count.

**6. `-O2` will not inline the `qsort` comparator.** `qsort` takes a function pointer and the compiler never sees the target; but `-O2` does speed up run generation, which moves the merge share from 66% to 70%.

**7. Opening an array with a runtime-sized bound eventually bites.** The run-name array has to be sized for `N / M` (the note's `names[400][32]`), and the k-way arrays have to be sized for k (the `KMAX = 16` here). Both are the kind of thing the compiler does not warn about and the runtime punishes.

## Where this departs from the textbook

- The textbook only gives the formula `passes = ceil(log_k R)`. I computed passes and de-duplicated I/O record counts for R=100 with k=2/8 and matched them against the program's counters, then swept k from 2 to 100 to show the whole staircase.
- The textbook describes run generation and merging separately; I measured the time split (`-O2`: 30% / 70%; `-O0`: 33% / 67%).
- The original note's "k-way merge cuts I/O by 55%" came from the program's last line, which uses **timing**, `(t3-t2)-(now_ms()-t4)`, not record counts. In records it is 57.1%, and 50% end-to-end once the initial runs are included.
- The original note's "8-way costs 3x the comparisons of 2-way (21N vs 7N)" came out at 13.75N vs 6.88N when counted, i.e. 2.00x, because with 100 runs the third 8-way pass is a 2-way merge, plus runs running dry and the `best < 0` shortcut.
- The original note's "buffer 500, 8 ways, because ints are small" — the 9 buffers of 500 ints are 18 KB, 4.5x the nominal 4 KB memory; and the stock `KMAX = 16` caps k.
- The original note never ran BUFSZ or `-O0/-O2` comparisons; I did, and the page-alignment gain is not measurable at this size — stated as such.
- The textbook says nothing about buffers, page alignment or fixed-size array caps; I added those engineering boundaries.