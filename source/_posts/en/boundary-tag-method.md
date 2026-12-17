---
title: "8.3 Boundary tags: the size at the tail of a block is the only signpost on free"
date: 2026-12-18 06:40:00
tags: [C, data structures, dynamic storage management, boundary tag, textbook]
categories: [C Data Structures]
---

The buddy system of 8.2 rounds every block up to a power of two — simple, but wasteful. The boundary-tag method of 8.3 puts no constraint on block size; **the price is one extra "tail" stored in every block**.

```
初始堆 40 单位（头 2 格 + 脚 1 格）
  块: [0,40).
  带:........................................

四次分配，每次都切开第一块够大的空闲块：
  分配  8 → [0,8)，切下 32 留给后面
  块: [0,8)# [8,40).
  带:########................................
  分配  6 → [8,14)，切下 26 留给后面
  块: [0,8)# [8,14)# [14,40).
  带:##############..........................
  分配  9 → [14,23)，切下 17 留给后面
  块: [0,8)# [8,14)# [14,23)# [23,40).
  带:#######################.................
  分配  7 → [23,30)，切下 10 留给后面
  块: [0,8)# [8,14)# [14,23)# [23,30)# [30,40).
  带:##############################..........
```

## The physical layout of a block

```c
static int mem[HEAP];   /* 用 int 数组当堆：头占 2 格（tag,size），脚占 1 格 */
```

A block looks like this in memory:

```
[tag][size][  ...data...  ][size]
 ↑     ↑                    ↑
 header header              footer (the block's last cell, same value as the header's size)
```

After the four allocations, `mem[0..39]` actually contains:

```
mem: 1 8 0 0 0 0 0 8 | 1 6 0 0 0 6 | 1 9 0 0 0 0 0 0 9 | 1 7 0 0 0 0 7 | 0 10 0 0 0 0 0 0 0 10
     [0,8)             [8,14)          [14,23)             [23,30)         [30,40)
```

The bars are mine, added to show block boundaries. Each block's first cell is a `tag` (1 allocated, 0 free), the second is its `size`, and the last cell repeats the same `size`. For instance `[8,14)` has `tag=1`, `size=6`, footer `mem[13]=6`; the free block `[30,40)` has `tag=0`, `size=10`, footer `mem[39]=10`.

**Why write the size twice?** Because when freeing, all you receive is the block's **start address** (that is what `free(p)` hands you). To learn where the previous block is and how large it is, the only tool you have is reading the previous block's footer at `p - 1`:

```c
if (off > 0) {
    prev = mem[off - 1];              /* footer: the previous block's size */
    if (mem[off - prev] == FREE) {    /* previous block starts at off - prev */
        total += prev;
        off -= prev;
    }
}
```

**Without that footer you would have to scan from the head of the heap to find the preceding block.** One `free` turns from O(1) into O(n). That is the entire justification for boundary tags.

## Four releases: 0, 1, 2, 1 merges

```
回收（b 夹在两块占用中间，先只还自己）：
  回收 [8,14) → 合并 0 次，变成 [8,14)，共 6 单位
  块: [0,8)# [8,14). [14,23)# [23,30)# [30,40).
  带:########......################..........

回收 d（后邻是空闲的 [30,40)，能并）：
  回收 [23,30) → 合并 1 次，变成 [23,40)，共 17 单位
  块: [0,8)# [8,14). [14,23)# [23,40).
  带:########......#########.................

回收 c（前后都是空闲，两边一起并）：
  回收 [14,23) → 合并 2 次，变成 [8,40)，共 32 单位
  块: [0,8)# [8,40).
  带:########................................

回收 a（和 [8,40) 并成整块）：
  回收 [0,8) → 合并 1 次，变成 [0,40)，共 40 单位
  块: [0,40).
  带:........................................
```

Here is which signpost each step reads:

| Step | Block freed | Successor | Predecessor (reads `mem[off-1]`) | Merges | Result |
|---|---|---|---|---|---|
| 1 | `[8,14)` (b) | `[14,23)` c, allocated | `mem[7]=8` → `[0,8)` a, allocated | 0 | `[8,14)` |
| 2 | `[23,30)` (d) | `[30,40)` free, size 10 | `mem[22]=9` → `[14,23)` c, allocated | 1 | `[23,40)` 17 |
| 3 | `[14,23)` (c) | `[23,40)` free, size 17 | `mem[13]=6` → `[8,14)` free | 2 | `[8,40)` 32 |
| 4 | `[0,8)` (a) | `[8,40)` free, size 32 | none (off = 0) | 1 | `[0,40)` 40 |

All four cases show up: step 1 has neighbours on both sides (0 merges), step 2 has only a free successor (1), step 3 has free neighbours on both sides (2), step 4 has only a free successor (1). Four merges in total.

**Watch step 3: after two merges the start moved from 14 to 8 and the size grew from 9 to 32.** When merging, **save the original `off` and `size` first** (the code keeps them in `orig` and `origsize`); otherwise you print nonsense like "freed [8,17)" — a mistake I made on my first try by pairing the merged `off` with the original `size`.

Does the release order matter? I changed the order in a scratch copy (a first, then b, c, d): the per-step merge counts became 0, 1, 1, 2, but **the total is still 4** and the final state is again one free `[0,40)`. Order changes who merges with whom at which step, not where the heap ends up.

## External fragmentation and the split threshold

After the four allocations, the only free block is `[30,40)`, ten units. **A request for 12 would fail now**: scanning from the head reaches `[30,40)`, finds `tag == FREE` but `size = 10 < 12`, and falls out of the loop printing 「分配 12 → 失败」. The `main` function does not actually issue that request; it only prints the conclusion as a remark. Ten free units, and a request for 12 cannot be served — one unit past what is free and fragmentation has already appeared.

On the other hand, asking for 9 at this moment would **hand out the whole block**: `rest = 10 - 9 = 1`, below the threshold of 2, so nothing is split; `size` stays 10 and the internal waste is one cell. That is what the `rest >= 2` threshold does.

Why 2 and not 1? Draw the layout of a block. A valid block needs at least two cells, `[tag][size]`. When `rest == 2`, the new block is `[tag][size]` — the header's size cell and the footer are the same cell (`mem[off+1]` is also `mem[off + 2 - 1]`), the value agrees with itself, and the block survives. When `rest == 1` there is only one cell: put the tag there and there is nowhere for the size, so a later `mem[off-1]` reads stale payload data and the chain breaks. **"Is what is left enough for a block?" has to be answered by drawing the layout on paper before picking the threshold.**

Following that reasoning exposes a missing guard in the program: `alloc` checks the leftover `rest` but never checks that **the block being cut out** is at least two cells. I inserted `alloc(1)` at the start of a scratch copy:

```
测试 alloc(1)：
  分配  1 → [0,1)，切下 39 留给后面
  块: [0,1)# [1,40)#
  带:########################################
```

The returned range is `[0,1)` and the very next block is reported as `[1,40)` — header and tail overlap. Writing `mem[off+need-1] = need` (that is, `mem[0]`) overwrites the tag with the size value 1, then `mem[off] = USED` writes 1 over it again, and the block has nowhere to store its own size. All four allocations afterwards fail; the release phase takes the `-1` returned by failure as an offset and reads `mem[off+1]` out of bounds, and a normal build dies with SIGBUS. The fix is one line at the top of `alloc`: `if (need < 2) return -1;`.

## The boundary-tag ledger: three cells per block

Two header cells plus one footer cell make a fixed overhead of three cells per block (one cell is one `int` here, four bytes, so 12 bytes per block). The payload of an allocated block is `size - 3` cells:

| Block | size | header + footer | usable payload | overhead rate |
|---|---|---|---|---|
| `[0,8)` | 8 | 3 | 5 | 37.5% |
| `[8,14)` | 6 | 3 | 3 | 50.0% |
| `[14,23)` | 9 | 3 | 6 | 33.3% |
| `[23,30)` | 7 | 3 | 4 | 42.9% |
| Total | 30 | 12 | 18 | 40.0% |

Note that `alloc(n)`'s n is the **block's total cell count**, header and tail included; the payload is only `n-3`. The smaller the block, the heavier the three-cell tax — a six-cell block spends half its space on metadata, which is the Achilles heel of boundary tags for small blocks.

![The source in the terminal: a two-cell header, a one-cell footer, and four-way coalescing](/images/c-ds/boundary-tag-method/01-terminal-code.png)

![Running it: merge counts and the free-block landscape across four releases](/images/c-ds/boundary-tag-method/02-terminal-run.png)

## What I took away

**1. Boundary tags are redundancy bought to get O(1).** One extra cell per block buys a free that never scans. **The smaller the block, the bigger the share that cell takes** — a six-cell block with three cells of metadata is half overhead. Real allocators therefore keep the footer only for large blocks; small blocks get their metadata elsewhere (a bitmap) or share one.

**2. Packing `tag` and `size` into one word is a standard trick.** On a 64-bit system the size rarely exceeds `2^48`, leaving low bits free for the tag (0 free, 1 allocated, 2 for a heap-end sentinel). **glibc's `malloc_chunk` does exactly this: the low three bits of `size` are flag bits.** I keep tag and size as two separate ints because it prints more clearly, at the cost of one extra cell per block.

**3. First fit, best fit, worst fit — there is no outright winner.** First fit is fast but piles fragments up at low addresses; best fit wastes least per allocation but scans the whole list each time; worst fit chops the big blocks and exhausts them sooner. **In practice first fit with boundary-tag coalescing is usually the best balance**, which is why most allocators pick it.

**4. Merge order (successor first, then predecessor) affects how pointers are updated.** I handle the successor first, accumulating `total`, then handle the predecessor and move `off`. **If you reverse that, `off` changes before the successor is located, so the position `off+size` has to be recomputed.** I tried a different release order: freeing from the low end first means each later release may trigger a chain of backward merges, so per-step merge counts differ, while the total stays the same. That "which one to update first" problem shows up everywhere in linked-list insertion and deletion.

**5. Compare this with the buddy system in 8.2.** Buddy system: block sizes must be powers of two, only same-size buddies merge, the merge rule is simple but wasteful. Boundary tags: any block size, merge with physical neighbours, much better space utilisation, but a more tangled merge procedure and three cells of metadata per block. Which one wins depends on whether your workload is many small blocks or fewer large ones.

**6. Derive the split threshold and the entry validation on paper.** `rest >= 2` follows from the `[tag][size][data][footer]` layout, it was not guessed. And the `alloc(1)` hole found along the way is a reminder that once you know the lower bound, you still have to reject invalid requests at the door.

## Where this departs from the textbook

- The textbook uses a `WORD` structure (`tag` + `size` + pointers linking the free list); I use an int array with indices, dropping the list pointers but keeping the full semantics
- The textbook hangs free blocks on an available-space list; I scan linearly because the heap is only 40 cells
- The textbook gives no "how many merges did free do" statistic; I count merges (four releases: 0, 1, 2, 1, total 4)
- The textbook puts `tag` in low bits of `size`; I split them into two ints for readable printing
- Added the actual `mem[0..39]` snapshot, the three-cell overhead table (40% overall), the layout derivation of `rest >= 2`, and the scratch-copy test showing `alloc(1)` corrupts the block layout (the published program is unchanged)
- Tried an alternative release order to show that order changes per-step merge counts (0/1/1/2) but changes neither the total nor the final state