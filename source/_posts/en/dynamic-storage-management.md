---
title: "8.2 Dynamic storage management: four requests take 60 cells for 38, and the buddy formula that puts them back together"
date: 2026-12-18 06:40:00
tags: [C, data structures, dynamic storage management, buddy system, textbook]
categories: [C Data Structures]
---

Chapter 8 is the least data-structure-looking chapter in the book: no linked lists, no trees, just how a heap gets carved up, returned, and stitched back together.

I used to think I could skip it until I wrote a small buddy-system simulator and realised that what `malloc` does for small objects is basically this chapter in production clothing. The program here uses a heap of only 64 "units" and still manages to show internal fragmentation, external fragmentation, buddy coalescing, and a cascade merge.

## What the program does

```
堆大小 64 单位，. 空闲 # 占用
初始：
  |................................................................|

分配：
  申请  5 单位 → 向上取整  8，落在 [ 0,  8)
  |########........................................................|
  申请 10 单位 → 向上取整 16，落在 [16, 32)
  |########........################................................|
  申请 20 单位 → 向上取整 32，落在 [32, 64)
  |########........################################################|
  申请  3 单位 → 向上取整  4，落在 [ 8, 12)
  |############....################################################|
  申请 12 单位失败（没有连续空间）
```

`used[64]` is a byte array standing for the entire heap, 0 free and 1 allocated. `alloc(n)` first rounds n up to a power of two — **the core constraint of a buddy system**: block sizes are always `2^k`, and addresses are aligned to `2^k` — then scans from low to high for the first aligned, completely free span.

Put the four requests on a ledger:

| Request | Rounded up | Placement | Internal waste (taken − asked) |
|---|---|---|---|
| 5 | 8 | `[0, 8)` | 3 |
| 10 | 16 | `[16, 32)` | 6 |
| 20 | 32 | `[32, 64)` | 12 |
| 3 | 4 | `[8, 12)` | 1 |
| Total | **60** | | **22** |

The caller asked for `5+10+20+3 = 38` units; the `#` cells cover `8+16+32+4 = 60`. That is 22 units of internal fragmentation, `22/60 = 36.7%` of everything allocated. **Internal fragmentation is the price the buddy system quotes up front**: request 5 and you get 8, request 20 and you get 32.

Two numbers in my first draft of these notes were wrong, and I only caught them by counting the program's own output cell by cell. The draft said "after four requests, `#` occupies 52 units" and "the remaining free space is `[8,12)` and `[12,16)`, four units each, eight in total". Neither holds. The final bar has 12 `#`, 4 `.`, 48 `#`: 60 allocated, not 52. And `[8,12)` is the fourth request d itself — the only free span left is `[12,16)`, four units, not two spans of four. Four free units cannot satisfy a 12-unit request, of course.

As for why the 10-unit request did not land in `[8,16)`: that span is only 8 units long and cannot hold 16. A buddy system does not "cut half a 16-unit block and give it back" after the fact; it splits during allocation, and **addresses must be aligned to the block size**, so a 16-unit block can only start at 0, 16, 32, or 48. That alignment rule is the sole foundation on which merging later works.

## Fragmentation: four free units nobody can use

```
此刻再申请 16 单位：  申请 16 单位失败（没有连续空间）
  |############....################################################|
```

After the four allocations the only free span is `[12,16)`, four units. The program tries `alloc(12)` (which rounds to 16) and then `alloc(16)`; both fail. To be precise, this particular failure is about total free space and alignment rather than about contiguity: four units can never satisfy a 16-unit request even if you glued them to something else.

The "enough total, not enough contiguous" version shows up after the releases below. Once c, a, and b have been freed, the heap holds 60 free units in `[0,8)`, `[12,16)`, `[16,32)`, and `[32,64)`. A 16-unit request succeeds now (the span `[16,32)` is exactly one block) and a 32-unit request succeeds (`[32,64)`), but the allocator cannot hand you a 32-unit block "starting at 12 and ending at 44", because 12 is not a multiple of 32. **Alignment is simultaneously the basis of merging and the source of fragmentation.**

If your code just says `if (!p) { /* retry or bail */ }` you are done; real systems have more work to do. They either move blocks around (compaction, which requires relocating every pointer) or keep free blocks in size buckets so that pieces can be combined again.

## Merging: the `off ^ size` line is the whole trick

```
回收 c（20 单位，实际占 32）与 a（5 单位，实际占 8）：
  释放 [32, 64)
  |############....################................................|
  释放 [ 0,  8)
  |........####....################................................|

回收 b（10 单位，实际占 16）：
  释放 [16, 32)
  |........####....................................................|
```

`release(off, size)` first marks the range free again, then loops looking for its buddy:

- `buddy = off ^ size`: the buddy's address is the block's address with bit k flipped (`size = 2^k`)
- `off = off & ~size`: the merged block's new start is the address with bit k cleared
- `size <<= 1`: the block doubles in size and looks for the next-level buddy

Why XOR? A `2^k` block's buddy is the other half of their parent, i.e. the same address with **bit k flipped**. `16 ^ 16 = 0` (the buddy of `[16,32)` is `[0,16)`), `32 ^ 32 = 0` (the buddy of `[32,64)` is `[0,32)`) — the same formula because the size differs. Clearing the bit after merging puts the start address back on the parent boundary: `16 & ~16 = 0`, `32 & ~32 = 0`.

Release by release:

| Release | Block | Buddy | Buddy completely free? | Result |
|---|---|---|---|---|
| 1 | `[32,64)` (32) | `[0,32)` | no (a, b live there) | stays a 32-block |
| 2 | `[0,8)` (8) | `[8,16)` | no (d occupies `[8,12)`) | stays an 8-block |
| 3 | `[16,32)` (16) | `[0,16)` | no (still d) | stays a 16-block |

None of the three releases merges anything; only d's `[8,12)` remains allocated. Notice that when `[32,64)` is freed its buddy is `[0,32)`, not the physically adjacent `[16,32)`. **A buddy is not "the neighbour" — it is the other half of the same parent block.** Different parent, no merge.

So what does a cascade look like? In a scratch copy I also freed the last remaining block d:

```
再释放 d（[ 8, 12)，4 单位）：
  释放 [ 8, 12) → 与伙伴合并，扩到 8 → 与伙伴合并，扩到 16 → 与伙伴合并，扩到 32 → 与伙伴合并，扩到 64
  |................................................................|
```

One release climbs four levels: 4+4 into 8 (`[8,16)`), 8+8 into 16 (`[0,16)`), 16+16 into 32 (`[0,32)`), 32+32 into 64. That is why a buddy system never leaves malformed blocks behind: it only recognises two blocks as buddies when they are the same size and their addresses differ by exactly that size.

![The source in the terminal: power-of-two allocation and the used bitmap](/images/c-ds/dynamic-storage-management/01-terminal-code.png)

![Running it: allocations, releases, and buddy coalescing](/images/c-ds/dynamic-storage-management/02-terminal-run.png)

## How 8.2's free-space table relates to 8.4's buddy system

Section 8.2 is about how free blocks are organised. All free blocks hang on one available-space list and allocation picks them by policy:

- **First fit**: scan from the start and take the first block that is big enough. Fast, but low addresses get chopped into ever-smaller pieces.
- **Best fit**: take the smallest block that fits. Leaves the least waste, but every allocation scans the whole list.
- **Worst fit**: take the largest block instead. What remains is still large, but the big blocks disappear quickly.

The buddy system of 8.4 is what you get when that single list is split into seven buckets by power-of-two size (`1, 2, 4, 8, 16, 32, 64` for a 64-unit heap). To allocate, take the smallest bucket that is large enough; if it is empty, borrow from the next size up, split the larger block in half, and return the other half to the lower bucket. Requesting 8 units from an empty 64-unit heap, the textbook's `AllocBuddy` makes three cuts: 64→32+32, 32→16+16, 16→8+8, then hands over one 8 while parking the 32, 16, and 8 halves in their buckets.

My `used[]` bitmap has no explicit buckets, and because the heap is only 64 cells it just scans for an aligned free span. Behaviourally it is equivalent to splitting larger blocks down: it can never produce an unaligned block. A real allocator, however, needs the buckets (free lists), or every allocation scans the whole heap and the cost grows with heap size.

## What I took away

**1. The buddy system trades alignment for fast merging.** The price is up to 50% internal fragmentation (ask for `2^k + 1` units, receive `2^(k+1)`). Within this 64-cell heap: asking 5 gives 8 (3 wasted, 37.5%), 9 gives 16 (7 wasted, 43.75%), 17 gives 32 (15 wasted, 46.9%), 33 gives 64 (31 wasted, 48.4%) — approaching 50% from below, never reaching it. The Linux kernel's buddy allocator follows the same idea at page granularity, with slab allocators subdividing pages for small objects; the two layers together push internal fragmentation down.

**2. A bitmap shows cells, not blocks.** After the three releases the bitmap reads `........####....................................................`: from 12 to 64 there are 52 free cells, which looks like one huge block. In buddy terms it is `[12,16)` (4), `[16,32)` (16), and `[32,64)` (32): the buddy of `[16,32)` is `[0,16)`, which is not free, and the buddy of `[32,64)` is `[0,32)`, which is not free either, so none of them can merge. A bitmap is great for showing state; to reason about allocation you must still know which free cells actually form a block.

**3. Garbage collection (8.5) gets a few paragraphs here, but it is the ancestor of every GC later.** Mark everything reachable from the roots, and whatever is unmarked is garbage. The cost is pausing the program and being able to walk every pointer — two preconditions C cannot really satisfy, which is why C asks you to call `free` yourself.

**4. Simulator trick: always print state as a one-line character bar.** `|####....####|` beats any table of numbers; fragmentation and coalescing jump off the screen. I have used the same pattern for buffer managers and page-table simulations since.

## Where this departs from the textbook

- The textbook's 8.4 buddy system keeps a doubly-linked free list per level; I simulate it with a single `used[]` array, dropping the pointers but keeping the semantics
- The textbook's `AllocBuddy` returns a block pointer; mine returns an offset, since the array is the whole heap
- The textbook gives no "allocation fails" example; I deliberately leave the 12- and 16-unit failures in to illustrate fragmentation and alignment
- The textbook never balances the internal-fragmentation ledger; I added the four-request reconciliation (asked 38, took 60, wasted 22 = 36.7%) and corrected two mistakes in my draft ("52 allocated" and "two free spans of 4 each")
- The textbook does not demonstrate a cascade; I freed the last live block in a scratch copy and produced the 4→8→16→32→64 chain