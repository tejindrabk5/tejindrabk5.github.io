---
title: "9.4 B-trees: 10 keys into an order-3 tree, 5 splits — and why a lookup does not always visit the full height"
date: 2026-12-20 06:40:00
tags: [C, data structures, B-tree, node splitting, textbook]
categories: [C Data Structures]
---

B-trees are the most consequential structure in this chapter — **every relational database index is a variant of one (a B+ tree)**. The textbook walks through the insertion algorithm at some length, so I ran the whole thing on an order-3 tree (at most 2 keys per node) and added a few comparisons the book leaves out: which node actually splits on each insert, how `M = 4` skews the split, how sorted insertion compares with random insertion, and whether a lookup really visits a fixed number of nodes equal to the tree height.

## What "order 3" means

The order `m` of a B-tree sets the capacity of every node:

| Property | Rule for order `m` | `m = 3` |
|---|---|---|
| Keys per node | at most `m - 1`; at least `⌈m/2⌉ - 1` for non-root nodes | 1 to 2 |
| Children per node | keys + 1 | 2 to 3 |
| Leaves | all on the same level | all on the same level |

An order-3 B-tree is the familiar 2-3 tree.

**Why one fewer key than children?** Because `n` keys cut the key space into `n + 1` ranges, one per child. Take the node `[53|70]`: it has three children, `[50]`, `[61]`, and `[90|100]`, responsible for `< 53`, `53 ~ 70`, and `> 70` respectively. To look up 61 you compare inside `[53|70]`, see `53 < 61 < 70`, and descend into the middle child.

## Building the tree with 10 keys: where the 5 splits happen

The source inserts `45 24 53 90 3 37 50 61 70 100`. I added one print to the split path in a scratch copy to record which full node is split and which key moves up:

```
插入 45
插入 24
  [splits#1] 满结点-> 24 45 53 | 上移 45
插入 53 → 根分裂，树高 +1
插入 90
插入  3
  [splits#2] 满结点-> 3 24 37 | 上移 24
插入 37
  [splits#3] 满结点-> 50 53 90 | 上移 53
  [splits#4] 满结点-> 24 45 53 | 上移 45
插入 50 → 根分裂，树高 +1
插入 61
  [splits#5] 满结点-> 61 70 90 | 上移 70
插入 70
插入 100
```

Taking the five splits one by one:

1. **Insert 53.** The root is `[24|45]`. Inserting 53 fills it to `[24|45|53]`, which is one too many. The middle key `45` moves up, leaving `[24]` and `[53]` as two siblings under a new root `[45]`. Height goes from 1 to 2.
2. **Insert 37.** The leaf `[3|24|37]` overflows. `24` moves up into the parent `[45]`, which becomes `[24|45]` and is still fine.
3. **Insert 50.** The leaf would become `[50|53|90]`, so `53` moves up and the leaf splits into `[50]` and `[90]`. But the parent is `[24|45]`, and inserting `53` makes it `[24|45|53]` — full again. So `45` moves up and the root itself splits, taking the height from 2 to 3. **One insert triggered two levels of cascading splits** and consumed splits 3 and 4.
4. **Insert 70.** The leaf `[61|70|90]` overflows; `70` moves up into the parent `[53]`, which becomes `[53|70]`. The leaf then accepts 100 later, ending as `[90|100]`.

The final shape (indentation shows levels):

```
[45]
  [24]
    [3]
    [37]
  [53|70]
    [50]
    [61]
    [90|100]
```

**Only 2 of the 5 splits happen at the root** (insert 53 and insert 50); the other 3 are at leaves or internal nodes. Height is 3: the root holds 1 key, the two internal nodes hold 2 keys each, and the five leaves hold 7 keys in total — 1 + 2 + 2 + 4 + 7 = 10, which accounts for every key inserted.

![Source in the terminal: order-3 B-tree insertion and node splitting](/images/c-ds/b-tree/01-terminal-code.png)

## Splitting: the middle key moves up, both halves become nodes

The split logic in the source is short:

```c
    /* 分裂：中间关键字上移 */
    splits++;
    Node *r = new_node();
    int midk = p->k[M / 2];
    r->n = M - 1 - M / 2;
    for (i = 0; i < r->n; i++) r->k[i] = p->k[M / 2 + 1 + i];
    for (i = 0; i <= r->n; i++) r->c[i] = p->c[M / 2 + 1 + i];
    p->n = M / 2;
    for (i = p->n + 1; i <= M; i++) p->c[i] = NULL;
    *up = r;
    return midk;
```

With `M = 3`, `M / 2` is 1, so the promoted key is `k[1]`. The left half keeps `k[0]` (`p->n = 1`) and the right half takes `k[2]` (`r->n = 1`). Child pointers split the same way: the right sibling takes `c[2]` and `c[3]`, the left keeps `c[0]` and `c[1]`, and the leftover slot is cleared to `NULL`.

**The rounding direction decides whether the split leans right or left.** I changed `#define M 3` to `4` in a scratch copy and inserted 14 keys in ascending order, `10..140`:

```
4 阶 B-树，结点最多 3 个关键字
  插入 40 → 根分裂，树高 +1
  ...
  插入 130 → 根分裂，树高 +1

树形：
  [90]
      [30|60]
          [10|20]
          [40|50]
          [70|80]
          [120]
              [100|110]
              [130|140]
```

Here `M / 2 = 2` and `r->n = 4 - 1 - 2 = 1`. At that first root split (when 40 arrives) the full node is `[10|20|30|40]`: `k[2] = 30` moves up, the left half keeps `[10|20]` with two keys, and the right half gets only `[40]`. The `[40]` side only reaches `[40|50]` after 50 is inserted, so every leaf looks balanced in the final picture — **the asymmetry shows up at the moment of the split**. For even orders, the split is inherently lopsided; odd orders (`m = 3, 5, 7…`) leave `(m-1)/2` keys on each side, which is why textbooks and real systems favor odd orders.

## Root splits: the only way a B-tree grows taller

```c
    if (mid >= 0 && up) {                     /* 根分裂：长高一层 */
        Node *nr = new_node();
        nr->k[0] = mid; nr->c[0] = root; nr->c[1] = up; nr->n = 1;
        root = nr;
```

**A B-tree only gains height at the root, and only one level at a time.** That is what guarantees all leaves sit at the same depth — unlike a binary search tree, which can lean to one side.

I checked the worst insertion order: keys `1..15` ascending in the same order-3 tree.

```
  插入  2
    [splits#1] 上移 2
  插入  3 → 根分裂，树高 +1
  ...
  插入 15 → 根分裂，树高 +1

分裂次数 11，树高 4 层
```

15 keys inserted in order cause 11 splits and a height of 4; the 10 keys in random order earlier needed 5 splits and a height of 3. **Sorted insertion makes the rightmost leaf overflow over and over, so there are many more splits, but the tree stays perfectly balanced and every leaf is at the same level** — exactly the robustness a binary search tree lacks. For 10 ascending keys the intermediate count is 7 splits at height 3, so each extra level roughly doubles capacity.

How many levels does a large data set need? Take `m = 100`: at most 99 keys per node, at least `⌈100/2⌉ - 1 = 49` keys (50 children) for a non-root node. The capacity bounds per height are:

| Height | Minimum keys | Maximum keys |
|---|---|---|
| 4 | 125,000 | 99,999,999 |
| 5 | 6,250,000 | 9,999,999,999 (10¹⁰ − 1) |
| 6 | 312,500,000 | ≈ 10¹² |
| 7 | 15,625,000,000 | ≈ 10¹⁴ |

For a billion keys: height 4 tops out at about 100 million, so it cannot fit; height 7 requires at least 15.6 billion keys even at minimum occupancy, so it cannot be that tall either. **A billion keys therefore live in a tree of height 5 or 6** — regardless of how badly the keys were inserted or how low the fill factor is, a lookup touches at most 6 disk pages. The textbook's `log100(10^9) ≈ 4.5`, "5 to 6 levels" is right in direction, but 4.5 is the fully packed lower bound; the upper bound has to be derived from the minimum occupancy `⌈m/2⌉`.

## Lookup: the node count is not always the height

The source only queries `37`, `61`, and `99`, all of which report 3 nodes visited, and the notes went on to say "found or not, it is always 3; the path length always equals the tree height". I widened the query list to eight keys and the picture is less tidy:

```
   45：找到，访问 1 个结点
   24：找到，访问 2 个结点
   53：找到，访问 2 个结点
   37：找到，访问 3 个结点
   61：找到，访问 3 个结点
   99：没找到，访问 3 个结点
    3：找到，访问 3 个结点
  100：找到，访问 3 个结点
```

**A successful lookup can stop at an internal node**: 45 sits in the root (1 node), 24 and 53 sit on level 2 (2 nodes). Only a key that is absent, like 99, has to walk all the way to a leaf. So **"node count equals tree height" holds only for unsuccessful searches**; the height is still the worst-case bound, just not the average. Note also that the `cmp` variable in the source counts *nodes visited*, not key comparisons — each node's `find_pos` still does up to `n + 1` key comparisons.

I also tested duplicates: after the tree is built, inserting `45` again makes `insert` hit an existing key, return `-1`, and leave `up` null; the root never moves and the tree is unchanged. The duplicate guard is `find_pos` returning `-1`.

![Running it: the split trace as each key is inserted](/images/c-ds/b-tree/02-terminal-run.png)

## What I took away

**1. The source inserts first and checks fullness afterwards.** A node is briefly allowed to hold `m` keys and then goes through one shared split routine. There is only one place that splits nodes; on the way back up the recursion the parent inserts the promoted key and checks its own fullness, so cascading splits happen naturally — the insert of 50 above split two levels and then the root.

**2. `find_pos` uses a linear scan on purpose.** A node holds a few dozen keys at most, so a linear scan has small constants and good cache locality. Only when `m` climbs into the thousands is binary search worth it.

**3. Real databases use B+ trees.** Two differences: internal nodes store only index keys and all records live in leaves, so internal nodes hold more keys and the tree is shorter; and leaves are threaded into a linked list, so a range query like `WHERE id BETWEEN 100 AND 200` just walks the leaf chain instead of climbing back to the root.

**4. Deletion is an order of magnitude harder than insertion.** Deleting may borrow a key from a sibling, merge with a sibling, and cascade up to the root. I did not implement deletion here; in production, InnoDB marks rows deleted in the leaf and lets a background process do the merging.

## Where this departs from the textbook

- The textbook's `InsertBTree` returns results through two output parameters (`q` for the insertion position and `ap` for a split-off node). I return the promoted key as the function value and pass the new sibling through `Node **up`.
- The textbook calls the order `m` (the maximum number of children); my `M` is the same quantity, so `M = 3` is a 2-3 tree.
- The textbook does not demonstrate deletion, and neither does this implementation (insert and search only).
- Four additions beyond the book: a split-by-split trace, an `M = 4` and ascending-insert comparison, a widened query set that corrects "lookups always visit the height", and a minimum-occupancy derivation of the height bound for a billion keys at `m = 100`.