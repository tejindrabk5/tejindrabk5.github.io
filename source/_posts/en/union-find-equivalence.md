---
title: "6.5 Trees and equivalence: eight nodes become one root, 12 upward steps drop to 7"
date: 2026-12-16 06:40:00
tags: [C, data structures, union-find, equivalence classes, path compression, textbook]
categories: [C Data Structures]
---

Section 6.5 sits in the chapter on trees and looks out of place at first: what does an equivalence relation have to do with a tree?

The answer is that **partitioning into equivalence classes is itself building a forest**. Each class is a tree, `union` links two trees together, and `find` climbs to the root to answer "which tree do you belong to". The two optimisations at the end of the section — union by size and path compression — are among the highest-value ten lines in the whole book. Kruskal's minimum spanning tree, counting connected components in an image, type equality in a compiler: all of them lean on it.

## One array, two operations

```c
static int parent[N];   /* 负数 = 这是个根，绝对值 = 树里有多少结点；非负 = 父结点下标 */
```

A root stores the negated size of its tree. That is the classic trick for avoiding a separate `size` array (the textbook writes it the same way in 6.5). To test whether a node is a root, check `parent[x] < 0`.

`find` is a climb:

```c
int uf_find(int x) {
    int r = x;
    while (parent[r] >= 0) { r = parent[r]; g_step++; }
    return r;
}
```

`union` hangs one root under another. Without any optimisation, `parent[rb] = ra` can grow long chains — if a large tree keeps getting attached under a small one, the height can reach `n` and `find` degrades to O(n), the worst case for this chain.

![The source in the terminal: find and union with path compression](/images/c-ds/union-find-equivalence/01-terminal-code.png)

## Union by size: small tree under large tree

```c
if (size_[ra] < size_[rb]) { int t = ra; ra = rb; rb = t; }
parent[rb] = ra;
parent[ra] = -size_[ra];
```

Compare the two tree sizes and hang the smaller one under the larger. Now no tree can exceed height `log2(n)`, because whenever a node's tree gets attached under another, the resulting tree is at least twice the size. **Merging eight nodes into one tree gives a height bound of `log2 8 = 3`, and the longest chain printed below is exactly three hops** — the bound is tight.

The proof needs only the word "doubles", which is the same argument as the textbook's union-by-rank.

## Seven equivalence pairs

```
等价对：(0,1)(2,3)(4,5)(6,7)(0,2)(4,6)(0,4)
并到一半时各结点所在树的根：0→0 1→0 2→0 3→0 4→4 5→4 6→4 7→4

最后并完，根的 parent 值（负数表示这是根，绝对值是结点数）：
   -8  0  0  2  0  4  4  6 -1 -1 -1 -1

查找 0..7 的根，累计上溯次数：
  find(0)=0
  ...
  find(7)=0
加权规则后总上溯 12 次
路径压缩后再查一遍，总上溯 7 次

9、10、11 没参与任何等价对，各自成集：find(9)=9 find(10)=10 find(11)=11
```

`parent[0] = -8`: node 0 is a root and its tree has eight nodes. Nodes 0..7 all belong to one class, and 9..11 are singletons. Every non-negative entry is a parent index: `parent[3] = 2` means 3's parent is 2, `parent[2] = 0` means 2's parent is 0, and `parent[0] = -8` ends the climb.

**The 12 steps can be verified by hand**: 0 takes 0 steps, 1 takes 1, 2 takes 1, 3 takes 2 (3→2→0), 4 takes 1, 5 takes 2 (5→4→0), 6 takes 2 (6→4→0), 7 takes 3 (7→6→4→0). Sum: 12. The shape of the array shows the effect of union by size directly: **no chain is longer than three hops**, and the deepest, 7, is three hops from the root.

## Path compression: two passes

```c
int uf_find_pc(int x) {
    int r = x, t;
    while (parent[r] >= 0) { r = parent[r]; g_step_pc++; }   /* 第一趟：找根 */
    while (x != r) { t = parent[x]; parent[x] = r; x = t; } /* 第二趟：把路径上每个点直接挂到根 */
    return r;
}
```

Note that there are **two** passes. The first must reach the root, because only once you know which node is the root can you decide where to re-point the path. The second walks from the original node again, rewriting each link as it goes.

A single-pass version stores the path on a stack and rewrites on the way back, but that needs linear auxiliary space. Two passes need none, at the cost of traversing the path twice — the classic time-for-space trade.

Measured: after compression, the same eight lookups take 7 steps instead of 12. **7 is not a coincidence, it is the floor for eight nodes.** After compression every non-root points straight at the root, so each non-root costs exactly one step and the root costs zero — seven non-roots, seven steps, nothing left to squeeze.

The gap looks small only because n is 8. Path compression pays off in proportion to tree height; at `n = 10^6` with height 20, the difference is tens of millions of memory accesses. Together the two optimisations give amortised O(α(n)), where α is the inverse Ackermann function — at most 4 for any n anyone can name.

![Running it: the merging process and the resulting equivalence classes](/images/c-ds/union-find-equivalence/02-terminal-run.png)

## Two hazards in this implementation

**First, `size_` and the negative entry in `parent` store the same fact twice.** A root's true size lives in both `size_[ra]` and `-parent[ra]`, and both are updated on merge — but the attached root's `size_[rb]` is never cleared. The current code is unaffected, because `size_` is only ever read for roots and `rb` is no longer a root. **The moment someone reads `size_[2]` in a debugger, they will see the stale value 2 instead of 0.** Either drop `size_` and use `-parent[ra]`, or maintain both — never keep two copies of one fact.

**Second, the upward walks inside `union` bypass path compression.** `uf_union` runs its own `while (parent[ra] >= 0)`, uncounted and uncompressed. In real code that throws away the free win of flattening during merges — replace both with `uf_find_pc(ra)` and `uf_find_pc(rb)` and the two optimisations are finally on together.

Also note `if (ra == rb) return;`, which guards redundant pairs. Remove it and the size doubles on a no-op merge, leaving `parent[0] = -16` — an impossible value. **That is a useful self-check too: the root's negated value always equals its class size, and the class sizes must sum to n.**

## What I took away

**1. Union by size keeps trees from growing crooked; path compression keeps walked paths from being walked again.** One acts on merge, the other on lookup — they cover each other's blind spots, each costing one comparison or one extra scan.

**2. The logarithmic height bound comes from "doubles".** No need to memorise `log2 n`: remember that whenever a tree is attached under another, the set at least doubles, and the bound follows. Eight nodes reaching exactly 3 hops shows it is tight.

**3. 12 → 7 can be checked by hand.** Write down the step count for each node and add them — both numbers match. **A complexity claim you can verify by hand beats "it feels faster" every time.**

**4. Keeping one fact in two places invites bugs.** The `size_` / `-parent` duplication only survives here because nobody reads the size of a non-root. That kind of redundancy eventually bites.

**5. Path compression is a side effect of querying.** `find` is no longer a pure read: calling it reshuffles the parent array. If anything else relies on the original parent links — traversing them as a tree, for instance — think it through first.

**6. The value is not in this chapter, it is in being a general tool.** Any question phrased as "are a and b the same class" can use it: cycle detection in Kruskal, connected-component counting in images, type equality in compilers, network reachability. **One implementation, one-sentence description, usable everywhere.**

## Where this departs from the textbook

- The textbook wraps `parent` and `n` in a `MFSet` struct; I use globals, which halves the code at the price of only ever having one instance
- The textbook's `find_mfset` only climbs, with compression presented separately as an optimisation; I implemented both versions with separate counters so 12 → 7 prints on sight
- In union by size the textbook compares `parent[ra] > parent[rb]` (since the stored values are negative sizes, more negative means larger); I keep a separate `size_` array, which reads more plainly at the cost of one array — and that trade-off is what prompted the section on redundant state above
- The textbook never mentions that `uf_union`'s internal climb is uncompressed; I flagged it and showed that calling `uf_find_pc` there is what completes the pair of optimisations