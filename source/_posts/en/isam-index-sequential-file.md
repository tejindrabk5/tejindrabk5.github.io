---
title: "12.3 ISAM indexed sequential files: 3 blocks of 3 average 3.9 probes per hit; filling the overflow area from 0 to 6 pushes a miss from 5 to 11; the `mid = hi` fallback breaks 6 of 9 keys"
date: 2026-12-23 06:40:00
tags: [C, data structures, files, ISAM, indexing, textbook]
categories: [C Data Structures]
---

ISAM (Indexed Sequential Access Method) is the grandfather of database indexing. The idea is plain: **records sit in key order inside blocks, each block keeps the max key it holds, a lookup compares against those maxima to pick a block, scans inside the block, and falls through to the overflow area if the block does not have it.**

The program puts 9 records into 3 blocks of 3. Full output:

```
建好的 ISAM（每块 3 条，3 个块）：
  数据块:
    块0(max=105): 101(A) 103(B) 105(C)
    块1(max=111): 107(D) 109(E) 111(F)
    块2(max=117): 113(G) 115(H) 117(I)
  溢出区: 空

查找：
  查 103：访问 4 个记录位，命中 B
  查 101：访问 3 个记录位，命中 A
  查 115：访问 4 个记录位，命中 H
  查 112：访问 5 个记录位，没有
  查 900：访问 5 个记录位，没有

再插三条（块全满，只能进溢出区）：
  插入 104(X) → 块 0 已满，进溢出区第 0 条
  插入 108(Y) → 块 1 已满，进溢出区第 1 条
  插入 120(Z) → 块 2 已满，进溢出区第 2 条
  数据块:
    块0(max=105): 101(A) 103(B) 105(C)
    块1(max=111): 107(D) 109(E) 111(F)
    块2(max=117): 113(G) 115(H) 117(I)
  溢出区: 104(X) 108(Y) 120(Z)

查刚插进溢出区的 108：
  查 108：访问 7 个记录位，命中 Y（先扫完块 1 的 3 条，再扫溢出区）
```

![Source in the terminal: binary search over the index set, linear scan inside the block, then the overflow area](/images/c-ds/isam-index-sequential-file/01-terminal-code.png)

## The index set: one maximum per block

`blkmax[0..2] = 105 / 111 / 117` is the index set — one max key per block, so 9 records shrink to 3 ints. The real work is done by binary search over those maxima:

```c
while (lo <= hi) {                            /* binary search, index set only, no data touched */
    mid = (lo + hi) / 2; (*blocks)++;
    if (blkmax[mid] == key) break;
    if (blkmax[mid] > key) hi = mid - 1; else lo = mid + 1;
}
if (lo > hi) mid = (lo >= NBLK) ? NBLK - 1 : lo;   /* first block with max >= key */
```

At most 2 probes over 3 maxima. On exit `lo` is “the first block whose `blkmax >= key`”; when `lo >= NBLK` (key 900 walks `lo` to 3) it is clamped to the last block — without the clamp `data[3]` is read out of bounds.

## Lookup: binary search the index, scan the block, scan the overflow area

The original program prints 5 queries. I ran all 9 existing keys and recorded visits per key:

| key | 101 | 103 | 105 | 107 | 109 | 111 | 113 | 115 | 117 | mean |
|---|---|---|---|---|---|---|---|---|---|---|
| visits (empty overflow) | 3 | 4 | 5 | 3 | 4 | 4 | 3 | 4 | 5 | **3.89** |

**The “4 record positions” include the two binary probes** — the counter counts index-set comparisons as well. For 103: 2 binary probes (111 > 103 at `mid=1`, then 105 > 103 at `mid=0`), block 0, then 101 and 103 inside it: 4 in total. For 105 it is 5: binary compares 111 then hits 105 (2 probes), the block scan compares 101, 103, 105 (3 more) — **the probe that hits an index key and the last record of the block scan are the same value, so one comparison is counted twice.**

The note's headline says “a lookup touches 4~7 record positions”. Measured, the baseline with an empty overflow area is **3~5 visits across the 9 keys, averaging 3.89**; misses (112, 900) take 5. Seven is what you pay after records spill into overflow, not the baseline.

## The `mid = hi` trap: not one key wrong, six

The note says that writing the fallback as `mid = hi` makes “115 land in the wrong block”. I ran both fallbacks over all 9 keys, and it is worse than that:

| key | 101 | 103 | 105 | 107 | 109 | 111 | 113 | 115 | 117 |
|---|---|---|---|---|---|---|---|---|---|
| `mid = lo` (original) | hit | hit | hit | hit | hit | hit | hit | hit | hit |
| `mid = hi` (broken) | `mid=-1` out of bounds | `mid=-1` out of bounds | hit | silent miss | silent miss | hit | silent miss | silent miss | hit |

- **Only the 3 block maxima (105, 111, 117) are still found**, because the binary search hits them directly on the index set.
- **107, 109, 113, 115 silently return “not found”**: for 115, the second probe compares `blkmax[2] = 117 > 115` and pulls `hi` down to 1, so the fallback lands on block 1 (107–111), scans it and gives up.
- **101 and 103 are worse**: the binary search drives `hi` to -1, `mid = hi = -1`, and the code reads `data[-1][...]` — an out-of-bounds access, undefined behavior in C that may read another variable or crash outright.

So `mid = lo` is not arbitrary: the index stores block **maxima**, and on a miss the answer has to be the first block whose max ≥ key, which is the definition of `lo`. The sparse index in 12-01 stores each block's **first** key and therefore needs `hi` instead — read the two articles side by side and the rule becomes obvious.

## Insertion: full blocks spill into the overflow area, and later lookups pay for it

The three inserts each hit a full block and go to overflow: `104(X) → slot 0`, `108(Y) → slot 1`, `120(Z) → slot 2`. **The data blocks do not change at all (still 101–117); overflow is an unsorted array in insertion order.** Looking up 108 takes 7: 2 binary probes (`mid=1`, 111 > 108 pulls `hi` to 0; then `mid=0`, 105 < 108 pushes `lo` to 1), block 1 scans 107, 109, 111 (3), overflow scans 104, 108 (2) — 2+3+2 = 7.

The original program inserts only 3 records. I filled the overflow area to capacity (`NOVF = 6`) and watched visits for a set of representative queries:

| overflow size | 101 (block hit) | 103 (block hit) | 115 (block hit) | 110 (miss) | 104 (overflow hit) | 108 (overflow hit) | 120 (overflow hit) | 900 (miss) |
|---|---|---|---|---|---|---|---|---|
| 0 | 3 | 4 | 4 | 5 | 5 | 5 | 5 | 5 |
| 1 (+104) | 3 | 4 | 4 | 6 | 6 | 6 | 6 | 6 |
| 2 (+108) | 3 | 4 | 4 | 7 | 6 | 7 | 7 | 7 |
| 3 (+120) | 3 | 4 | 4 | 8 | 6 | 7 | 8 | 8 |
| 6 (full) | 3 | 4 | 4 | 11 | 6 | 7 | 8 | 11 |

A few readings:

- **Hits inside a block are untouched by overflow**: 101 stays at 3, 103 at 4, 115 at 4 — they return before the overflow loop is ever reached.
- **Every lookup that misses inside its block pays one extra visit per overflow record**: 110 climbs from 5 to 8 at three records, and to 11 when the area is full — 2 binary probes + 3 block records + 6 overflow records. 900 does the same 5 → 11.
- **An overflow hit costs its position in the array**: 104 is first (2+3+1 = 6), 108 second (7), 120 third (8), and 116 near the sixth slot costs 11. The overflow area is a flat array, neither blocked nor sorted, so it is scanned from the front.
- Once the area is full the seventh insert fails outright: inserting 121 returns 0 from `insert()`, and the program prints “溢出区满了，失败”.

The original note's takeaway says “ISAM is 4~7”. Measured: 3~5 for hits on an empty overflow, 6~8 for overflow hits and 5~8 for misses after three inserts, and 11 for a miss with the overflow area full. **“4~7” covers only the short window around three inserts; unbounded overflow growth is the real weakness of ISAM.**

## Why the B+ tree won

The overflow area is ISAM's Achilles' heel: perfect for static data, and the moment inserts become frequent the overflow chain grows until a lookup degenerates into “scan the block, then scan the whole overflow area”. A B+ tree replaces overflow with splitting: a full block splits in half, the new block's max key goes into the parent, and the index grows upward. Inserts get slower and parents must be maintained, but lookup stays bounded by the tree height in I/Os.

The index set also has to stay consistent with the data blocks: when a block still has room, `insert()` does `if (key > blkmax[mid]) blkmax[mid] = key;`. In this demo every block starts full, so that branch never executes — **and if a block had room and `blkmax` was not updated, the next binary search by max would pick the wrong block.** Redundant metadata that must be kept in sync is everywhere in databases, caches and search engines.

![Running it: looking up 108 touches 7 record positions](/images/c-ds/isam-index-sequential-file/02-terminal-run.png)

## What I took away

**1. ISAM's index is sparse, and that is where the space saving comes from.** Each block costs one `max` in the index, not one entry per record. The price is a linear scan inside the block after it is located — space saved on the index is paid back in block-scan time.

**2. Scanning inside a block is not waste, because a block is usually one disk read.** Three records arrive in one read; scanning 3 instead of 1 costs a few in-memory comparisons. Only when blocks get large (say 100 records) do you need a binary search inside the block — a block-level index.

**3. The overflow area is ISAM's fatal flaw and the reason B+ trees exist.** Measured, filling overflow from 0 to 6 pushes a miss from 5 visits to 11, and every insert makes all later block-miss lookups more expensive. A B+ tree swaps overflow for splitting and pins the worst case at `O(log n)`.

**4. Keep the index set in sync with the data blocks — the easiest thing to forget.** When an insert raises a block's max, `blkmax` must be updated or the binary search lands on the wrong block.

**5. Decide where a failed binary search lands.** A plain binary search answers “present or not”; ISAM has to answer “which block should it be in”. The first returns -1, the second must return a legal block number (the first block whose `max >= key`); a file indexed by block-first keys needs `hi` instead. Settle that before writing any index code.

**6. Record-position visits are the core metric of a file organization.** Here one visit is a block read or a comparison: ISAM hits take 3~5, misses start at 5 and climb toward 11 as overflow fills; a B+ tree costs the tree height (3–4), hashing costs 1–2. That is why databases default to B+ trees over ISAM — height is easier to bound than an overflow chain.

## Where this departs from the textbook

- The textbook draws “master file + index table + overflow area” as a diagram; I turned it into a runnable 3 blocks × 3 records structure.
- The textbook gives no visit counts; I counted all 9 existing keys (3~5 visits, mean 3.89) and filled the overflow area from 0 to 6 to measure miss growth (5 → 11).
- The note's “a lookup touches 4~7 record positions” only covers the window around three inserts; measured, hits on an empty overflow take 3~5 and misses with a full overflow take 11.
- The note mentions only that `mid = hi` makes “115 land in the wrong block”; measured, 6 of 9 keys go wrong: 4 silent misses (107, 109, 113, 115) and 2 landing on `mid = -1` and reading `data[-1]` out of bounds.
- Added the “seventh insert fails once overflow is full” behavior and the note that inserting into a block with room must update `blkmax`.
- The textbook introduces ISAM alongside VSAM; I implement ISAM only and keep the B+ tree comparison in the takeaways.