---
title: "12.1–12.4 Files: a sparse index over every 2 records finds 105 in 2 comparisons, an inverted list reads a department without touching a record — but “115 is slower than sequential search” compares a worst case to an average"
date: 2026-12-23 06:40:00
tags: [C, data structures, files, sparse index, inverted file, textbook]
categories: [C Data Structures]
---

Chapter 12 closes the book by asking how data is organized when it lives on disk. It is heavy on concepts and light on code, which makes it easy to treat as memorization material. I built all three organizations over the same 8 records — sequential file, sparse-index file, inverted file — and the same data costs very different amounts of work depending on how it is laid out.

The program prints all three structures in one run:

```
顺序文件（按学号递增存放）：
  第0块  101 gao    sale
  第1块  103 qian   tech
  第2块  105 sun    sale
  第3块  107 li     hr
  第4块  109 zhou   tech
  第5块  111 wu     sale
  第6块  113 zheng  hr
  第7块  115 wang   tech

稀疏索引（每 2 条一个索引项）：
  key=101 → 块 0
  key=105 → 块 2
  key=109 → 块 4
  key=113 → 块 6

按学号查找：
  查 105：命中第2块 sun，比较 2 次
  查 101：命中第0块 gao，比较 3 次
  查 115：命中第7块 wang，比较 5 次
  查 110：没找到，比较 5 次（顺序查找平均要 4 次）

倒排文件（部门 → 记录号）：
  sale : 0 2 5
  tech : 1 4 7
  hr   : 3 6

倒排表上做查询：
  查“sale”： 101 105 111（3 条）
  查“tech”： 103 109 115（3 条）
  查“hr”： 107 113（2 条）
  查“fin”：无
```

![Source in the terminal: sequential file, sparse index and inverted file laid out side by side](/images/c-ds/files/01-terminal-code.png)

## Sequential file: “block 0” in the output is really record 0

The program labels each record “第 i 块”, but these 8 records are one record per block — the array index is standing in for a block number. A textbook block holds dozens or hundreds of records; here a block holds one so the structure stays visible.

Records sit in ascending student-ID order, so looking up 105 means starting at the front: 101, 103, 105 — three comparisons. **The average successful sequential search is `(n+1)/2 = 4.5`** (for 8 records, `1+2+…+8 = 36`, and `36/8 = 4.5`). The line printed by the program, “sequential search needs 4 on average”, is just `NR/2 = 4` — neither the successful average nor the cost of a miss, only a hard-coded constant.

Probe all 11 even keys in 100..120, none of which exist, and stop as soon as you pass the target: **the average miss takes 5.45 comparisons** (8.00 if you don't stop early). Two specific cases: 115 takes all 8 comparisons, and 110 is only ruled out after comparing 111, six comparisons. Those two numbers come back in a moment.

The real value of a sequential file is not point lookup but **bulk reads and sequential scans**: records are contiguous, one I/O pulls a whole block, and scanning start to finish gives you everything. Logs, exports and backups are all sequential files.

## Sparse index: b=2 is not optimal, it just happens to hold up at n=8

`build_index()` takes one index entry every 2 records, giving 4 entries: 101→block 0, 105→block 2, 109→block 4, 113→block 6. Note what the key is: **the student ID of the first record in each block**, not the block maximum — that choice decides how a miss picks its block, as shown below.

A lookup binary-searches those 4 entries (at most 3 comparisons), drops into a block, and scans 2 records inside it. I ran all 8 keys and 11 missing keys and recorded every comparison count:

| key | 101 | 103 | 105 | 107 | 109 | 111 | 113 | 115 | mean |
|---|---|---|---|---|---|---|---|---|---|
| comparisons (hit) | 3 | 4 | 2 | 4 | 3 | 5 | 4 | 5 | **3.75** |

The 11 missing keys (100, 102, …, 120) average **4.55** comparisons. Put the three methods side by side:

| method | hit mean | miss mean |
|---|---|---|
| sequential scan (stop when larger) | 4.50 | 5.45 |
| sparse index b=2 (the program) | 3.75 | 4.55 |
| binary search over the whole array | 2.62 | 3.36 |

**Two claims in the original note need fixing.**

The first is “115 took 5 comparisons, more than sequential search”. Five is the sparse index's worst case, while sequential search takes 8 comparisons for 115 (it scans to the last record); comparing that worst case against the hard-coded `NR/2 = 4` is not a fair fight. **Across all keys the sparse index wins on both counts: 3.75 against 4.50 for hits, 4.55 against 5.45 for misses.**

The second is “110 was not found after 5 comparisons (sequential search needs 4 on average)”. What actually happens for 110: 3 binary probes (105 → 109 → 113, with 113 > 110 pulling `hi` back to 2), landing in block 2, then scanning 109 and 111 — 5 comparisons. A sequential scan stops at 111 after 6. Five beats six. The “4” was the program's constant.

Now vary the block size. Build one entry per b records for b = 1..8, same 8 keys and 11 missing keys:

| b (one entry per b records) | index entries | hit mean | miss mean | combined mean |
|---|---|---|---|---|
| 1 | 8 | 3.62 | 4.36 | 4.05 |
| 2 | 4 | 3.75 | 4.55 | 4.21 |
| 3 | 3 | 3.75 | 4.64 | 4.26 |
| 4 | 2 | 4.38 | 5.91 | 5.26 |
| 8 (no index) | 1 | 5.50 | 9.00 | 7.53 |

- b=1 means one index entry per record: index as large as the data, no longer sparse, yet still the fastest at n=8 (3.62 for hits). **“Too dense to be worth it” is a space argument, not a time argument**: the index costs `1/b` extra space — double at b=1, half extra at b=2, a quarter extra at b=4. Time only clearly degrades at b=4 and beyond.
- b=2 and b=3 have identical hit means (3.75): with 8 records, b=3 builds only 3 entries (101, 107, 113), one binary level shallower, but one more record to scan inside the block — the two effects cancel.
- b=8 is a single index entry, so “binary search” degenerates into scanning the whole block: hit mean `1 + 4.5 = 5.5`.
- There is a hidden wasted comparison: when the binary search hits an index key exactly (say 105 on the first probe, `idx[1].key == 105`), the block loop compares the same record again, because `idx[mid].key` already is the first record's ID. **Of the “2 comparisons” spent on 105, the second is a duplicate.** It costs a constant and changes no result.

## Where a miss lands: `mid = hi` here, `mid = lo` in the ISAM of 12-03

When the binary search exits, `lo > hi`, and the code does `mid = hi < 0 ? 0 : hi`. That looks suspect but is correct — **because the index stores the first ID of each block**.

- For 103: `hi` stops at 0 (`idx[0].key = 101 < 103 < idx[1].key = 105`), landing in block 0 (101, 103), a hit.
- For 115: `hi` stops at 3 (`idx[3].key = 113 < 115`), landing in block 3 (113, 115), a hit.
- For 100 (below 101): `hi = -1`, clamped to 0, block 0 is scanned, a legal miss.

Change the fallback to `mid = lo` and 3 of the 8 keys become unfindable: **103, 107, 111**. The reason is simple: `lo` is “the first index entry with `key >= target`”, and that entry's key belongs to the next block. For 103, `lo = 1` sends you to block 1 (105, 107), while 103 sits in block 0.

Conversely, the ISAM index set in 12-03 stores **the maximum key of each block** (105, 111, 117), and there `mid = lo` is the right fallback while `mid = hi` breaks. **Same “binary search the index, then pick a block” shape, opposite direction — depending on whether the index key is the block's first key or its max.** Settle that question before copying the template.

## Inverted file: a department query is a table lookup, but the directory itself is still linear

Building the inverted table means walking every record, checking whether its department already has an entry (`strcmp`), creating one if not, then appending the record index to `list[]`:

```c
for (i = 0; i < NR; i++) {
    for (j = 0; j < ninv; j++) if (!strcmp(inv[j].dept, r[i].dept)) break;
    if (j == ninv) { strcpy(inv[j].dept, r[i].dept); inv[j].n = 0; ninv++; }
    inv[j].list[inv[j].n++] = i;
}
```

The table comes out as sale: 0 2 5 → 101 105 111; tech: 1 4 7 → 103 109 115; hr: 3 6 → 107 113. **A department lookup never scans a record**, but `query()` still runs `for (i = 0; i < ninv; i++) if (!strcmp(...))`: sale costs 1 string compare, tech 2, hr 3, and the missing fin still costs 3. With three departments that is noise; with many it becomes the new bottleneck, and a real system gives the department directory its own hash or sorted index.

Build cost is `O(NR × ninv)`: every incoming record scans all existing departments. **An insert has to update every inverted list, a delete leaves a deletion flag or forces a rebuild** — the note's “the cost is all in the build phase” is exactly right.

There is also a hard static bound: `Inv inv[4]` and `list[8]` allow at most 4 departments and at most 8 records per department. I checked with ASan: rename the departments so the 8 records span 5 distinct names, and `build_inverted` trips `global-buffer-overflow` writing past the end of `inv` on the fifth department; nine records in one department would do the same to `list`. The textbook describes variable-length inversion entries; real implementations keep a posting file with start/length or next pointers. This is a demo.

![Running it: lookup costs for the three file organizations](/images/c-ds/files/02-terminal-run.png)

## What I took away

**1. Three organizations for three access patterns — none is better in the abstract.** Sequential files for full scans in primary-key order; indexed sequential (ISAM) for point lookups plus range scans on the primary key; inverted files for lookups on a non-key attribute. On the same 8 records, sequential search averages 4.5 comparisons on a hit, the sparse index 3.75, and the inverted list hands a department lookup 3 record numbers directly.

**2. Indexed sequential files are the ancestor of the B+ tree.** An ISAM index is static: once built it never changes, so heavy insertion leaves the data and index out of step and pushes new records into an overflow area. A B+ tree turns the index into a balanced dynamic tree that splits on insert — which is why MySQL InnoDB uses a B+ tree and not ISAM. Section 12-03 does that arithmetic.

**3. Multi-list files are the space-saving version of an inverted file.** An inverted file builds a table per attribute; a multi-list file adds one `next` field per record and chains the records of the same department together (12-05 builds it). Space traded for chain traversal.

**4. Store record numbers, not pointers, in a file index.** An `int` index survives data movement; a pointer is invalidated the moment a record moves. Real file systems store block number plus offset inside the block for the same reason.

**5. An 8-record demo shows structure, not performance.** The block-size table proves it: at n=8, b=1 through b=3 differ by less than 0.2 comparisons, and the sparse index's real space advantage only cashes in when n is large enough that the index itself needs multi-level blocks.

**6. A binary hit on an index key wastes one comparison in the block scan.** The index key is the block's first record ID, so the first record compared inside the block is guaranteed to be the one just matched — the block loop compares it again. Returning `idx[mid].blk` directly when the index key matches would save that comparison.

## Where this departs from the textbook

- Section 12.2's indexed file uses an “index table + data area” of real blocks; I simulate it with array indices, one record per block.
- Section 12.4's inverted file uses variable-length entries; I use fixed arrays (`inv[4]`, `list[8]`) and verified with ASan that a fifth department writes out of bounds.
- The textbook gives no comparison counts; I added a counter and swept every key. The original note's “4 on average (n/2)” is a hard-coded constant in the program: measured sequential early-exit averages are 4.50 for hits and 5.45 for misses, versus 3.75 and 4.55 for the sparse index.
- Corrected the note's “115 took 5 comparisons, more than sequential search”: sequential search needs 8 for 115, and 5 is the sparse index's worst case; on average the sparse index is cheaper for both hits and misses.
- Added the block-size sweep for b=1..8 and the detail that a binary hit on an index key repeats the comparison inside the block.
- Added the fallback comparison: with first-key entries `mid = hi` is right and `mid = lo` misses 103, 107 and 111; the ISAM of 12-03 stores max keys, so its direction is the opposite.