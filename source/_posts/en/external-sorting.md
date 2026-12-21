---
title: "11.2 External sorting: 200 records, 10 initial runs — 2-way does 4 passes and 2000 record I/Os, 5-way does 2 passes and 1200, and k=10 needs only 800 but costs 2.4x the comparisons"
date: 2026-12-22 06:40:00
tags: [C, data structures, external sorting, k-way merge, textbook]
categories: [C Data Structures]
---

Chapter 11 is about sorting when the data is too big for memory, and every conclusion in it revolves around one quantity: **how many times the disk is read and written**. This section pins the accounting down on a small example you can print out in full — 200 records, memory holds 20 — and counts the I/O of every pass for the 2-way and 5-way merges.

```
待排 200 条，内存只能放 20 条 → 至少 10 个初始归并段

【2 路平衡归并】
  第 1 趟：生成 10 个初始归并段，每段 20 个
    初始段写完：读 200 写 200
    2 路第 1 趟后剩 5 段（累计读 400 写 400）
    2 路第 2 趟后剩 3 段（累计读 600 写 600）
    2 路第 3 趟后剩 2 段（累计读 800 写 800）
    2 路第 4 趟后剩 1 段（累计读 1000 写 1000）
    总 I/O：读 1000 + 写 1000 = 2000 条记录，共 4 趟

【5 路平衡归并】
  第 1 趟：生成 10 个初始归并段，每段 20 个
    初始段写完：读 200 写 200
    5 路第 1 趟后剩 2 段（累计读 400 写 400）
    5 路第 2 趟后剩 1 段（累计读 600 写 600）
    总 I/O：读 600 + 写 600 = 1200 条记录，共 2 趟

比较：2 路 2000 条 I/O，5 路 1200 条 I/O，少 40%
结论：k 越大归并趟数越少（log_k m 趟），但 k 大时 k 个输入缓冲区吃掉内存，
      所以 k 不能无限大——这就是书上说的“k 与缓冲区个数的权衡”。
```

## Pass one: sort in memory, drop 10 runs on disk

```c
while ((n = fread(buf, sizeof(int), M, in)) > 0) {
    io_r += n;
    qsort(buf, n, sizeof(int), cmpi);          /* sort in memory */
    sprintf(name[r], "run_%02d.dat", r);
    out = fopen(name[r], "wb");
    for (i = 0; i < n; i++) wr(out, buf[i]);
    fclose(out); r++;
}
```

Every 20 records get sorted in memory and written out as a small sorted file — an **initial run**. Ten runs cost 200 reads and 200 writes, 400 records in total. **There is no trick in this step at all; it is simply as much as fits in memory.** The actual algorithm starts with pass two.

![Source in the terminal: choosing the minimum in a k-way merge and the buffers](/images/c-ds/external-sorting/01-terminal-code.png)

## From pass two: k-way merge, only k run heads in memory

```c
best = -1;
for (i = 0; i < k; i++)
    if (alive[i] && (best < 0 || h[i] < h[best])) best = i;
wr(out, h[best]); cnt++;
alive[best] = rd(f[best], &h[best]);
```

Each run contributes only its current head element (`h[i]`); the smallest head is written out and that run refills from disk. **That is the heart of external sorting: with k heads in memory you can merge k sorted files.** The minimum here is found with an `O(k)` linear scan; the textbook uses a **loser tree** to push selection down from `O(k)` to `O(log k)`. For k=2 and k=5 you can't tell the difference; at k=1000 it's a matter of an entire order of magnitude.

The run counts for 2-way and 5-way go:

- 2-way: 10 → 5 → 3 → 2 → 1, **4 passes**, I/O = `2 × 200 × (1 + 4) = 2000`
- 5-way: 10 → 2 → 1, **2 passes**, I/O = `2 × 200 × (1 + 2) = 1200`

Passes are `ceil(log_k m)` where m is the number of initial runs, and total I/O is `2n × (1 + ceil(log_k m))`. **Bigger k means fewer passes and less I/O — that is the whole point of "multiway balanced merging".** Note the 5 → 3 step in the 2-way path is `ceil(5/2)`: the odd leftover run rides along to the next pass, which is why 10 runs take 4 passes rather than the "3 and a bit" you might guess from `log2 10 ≈ 3.3`.

## Sweeping k from 2 to 10: 60% less I/O, 2.4x the comparisons

The stock program only runs 2-way and 5-way. I wrapped `external(k)` in a loop, reused the same `in.dat` and the same 10 initial runs, and ran every k from 2 to 10, adding a counter to the comparison inside the minimum-selection `if`:

| k | Passes | Total I/O (records) | Comparisons | I/O cut vs 2-way |
|---|---|---|---|---|
| 2 | 4 | 2000 | 699 | — |
| 3 | 3 | 1600 | 894 | 20% |
| 4 | 2 | 1200 | 882 | 40% |
| 5 | 2 | 1200 | 951 | 40% |
| 6 | 2 | 1200 | 991 | 40% |
| 8 | 2 | 1200 | 1290 | 40% |
| 10 | 1 | 800 | 1697 | 60% |

A few readings:

- **The formula matches every row**: `2n × (1 + ceil(log_k m))` gives `2×200×(1+3) = 1600` at k=3, `2×200×(1+2) = 1200` at k=4, and `2×200×(1+1) = 800` at k=10.
- **Everything from k=4 to k=8 has identical I/O** — 2 passes, 1200 records — but comparisons climb from 882 to 1290 (k=8), so k=4 is the cheapest setting in that range. The reason: 10 runs split 4 ways are `4+4+2`, three groups, then one 3-way pass; split 8 ways they are `8+2`, two groups, then one 2-way pass. Both take 2 passes, but 8 ways scans 8 heads per output in that first pass.
- **k=10 needs a single pass and 800 record I/Os**, exactly the theoretical floor: `2n = 400` for the initial runs plus `2n = 400` for the one merge. The price is 1697 comparisons, **2.43x** the 2-way count (699). I/O down 60%, comparisons up 143% — a trade worth making when comparisons are in memory and I/O is on disk, though the `O(k)` selection pressure is already visible.
- `merge_k` and `external` delete every intermediate and output file; after a run only `in.dat` is left. To confirm the output was actually sorted I kept a variant that preserves the final file and read it back: `[最终文件 p2_0.dat: 200 条, 有序=1]` — the 5-way result has 200 records and is non-decreasing.

![Running it: pass counts and record I/Os for the 2-way and 5-way merges](/images/c-ds/external-sorting/02-terminal-run.png)

## Buffers: the real ceiling on k

"Why not just set k = 10000?" The note's answer was that every input run needs a buffer. Put numbers on that: **memory holds 20 records, a k-way merge needs k input buffers plus 1 output buffer, so k + 1 buffers in total.** At k=10 that is 11 buffers, each getting `20 / 11 ≈ 1.8` records; at k=4 it is 5 buffers at 4 records each. In other words, k=10 on a 20-record budget can't even give every buffer 2 records — you would have to read block by block with a block of one record, which defeats the purpose. The original note's "at k = 10 each path gets only 2 records of buffer and simply can't run" has the right order of magnitude (1.8 is exact). Real systems want buffers of hundreds of bytes to 4 KB, k in the 8–64 range, and the rest of memory for the output buffer and the loser tree.

One note on what this program's I/O counter measures: both `rd` and `wr` do `fread`/`fwrite` one record at a time, counting each — that is for accurate record counts, not how real systems work. A real system gives each run a 4 KB buffer and reads in blocks so the syscall overhead and seek cost can be amortized; that is exactly the point in takeaway #4 of the original note.

## Two claims from the original note that need fixing

**1. "Replacement selection generates on average `2n/M` longer runs" has it backwards.** Replacement selection makes runs **longer**: average run length is about `2M`, so the number of runs is about `n / (2M)`, **half** of the naive `n/M` — not "2n/M runs". I simulated the program's logic in Python on random permutations (2,000 trials per configuration; 20 trials for the N=100000 row):

| N | M | Average runs | Naive runs `ceil(N/M)` | Average run length | Run length / M |
|---|---|---|---|---|---|
| 30 | 6 | 3.33 | 5 | 9.0 | 1.50 |
| 200 | 20 | 5.99 | 10 | 33.4 | 1.67 |
| 1000 | 100 | 6.00 | 10 | 166.7 | 1.67 |
| 100000 | 1000 | 51.00 | 100 | 1960.8 | 1.96 |

So "average run length reaches 2M" is an asymptotic statement: measured 1.96M at M=1000, but only 1.50M at M=6. For N=200, M=20, replacement selection cuts 10 runs to roughly 6 on average, which is precisely what section 11.3 is about.

**2. "A random disk read is about 10 ms and an in-memory comparison about 1 ns — seven orders of magnitude" is right** (10 ms / 1 ns = `10^7`), but it deserves a qualifier: 10 ms is spinning-disk seek territory. An SSD random read is around 0.1 ms and a 4 KB sequential read a few microseconds. That puts the gap at four to five orders of magnitude instead of seven, and the conclusion doesn't change: **optimizing comparisons won't save external sorting; cutting passes will.**

## What I took away

**1. External sort complexity is about I/O, not comparisons.** Disk random read 10 ms against a 1 ns comparison is seven orders of magnitude (four to five on an SSD). Shaving one comparison is pocket change in external sorting; eliminating a whole pass is the real money. In the table above, going from k=2 to k=10 cuts I/O from 2000 to 800 while comparisons rise from 699 to 1697, and nobody is going to miss those 998 comparisons.

**2. Replacement selection pushes the run count below `n/M`**: average run length about `2M`, run count about `n/(2M)` (measured 5.99 runs against the naive 10 at M=20), so every level above it gets cheaper too. That is section 11.3; here I only corrected the numbers.

**3. Best merge tree: when run lengths differ, merge the short ones first.** Exactly the Huffman tree from 6.6 — take run lengths as weights and build a Huffman tree for minimum I/O. Section 11.4 covers it.

**4. Read and write in blocks (a few KB), not records.** This program does one `fread` per record for counting purposes, which in production costs an order of magnitude — every call has function and buffer-management overhead. The right approach is a 4 KB buffer per run, refilled when exhausted.

**5. Crash log: `name[8][32]` for 10 run names overflows the buffer.** The first version defined `KMAX` as 8 while there are 10 initial runs; the ninth `strcpy` trampled whatever followed and zsh reported 139 (segfault). Setting `KMAX` to 64 fixed it. **Array bounds in code that recycles names are the easiest thing to get wrong, because the compiler stays silent** — my k sweep was safe (KMAX was already 64), but `KMAX = 16` in section 11.1 is the same trap.

## Where this departs from the textbook

- The textbook selects the minimum with a loser tree; I scan linearly in `O(k)`. For k from 2 to 10 the difference shows only in the comparison column (1697 vs the 2-way 699 at k=10).
- The textbook counts disk blocks read and written; I count records, and the ratios agree: `2n × (1 + ceil(log_k m))` matches every row.
- The original note ran only 2-way and 5-way; I swept k=2..10 and added passes, I/O and comparisons. k=4 through k=8 have the same I/O but different comparison counts, and 2-way (4 passes), 5-way (2 passes), 10-way (1 pass) all match the formula.
- The original note says replacement selection "generates on average 2n/M longer runs" — it should be about `n/(2M)` runs of length about `2M`. I ran 2,000 randomized trials and reported the measured values for M=6/20/100/1000 (1.50M to 1.96M).
- Replacement selection itself is not implemented here (the naive "fill M, sort, dump" is), left to section 11.3 as in the note.
- I added a sortedness check on the final result (a variant kept the final file: 5-way output, 200 records, sorted=1).