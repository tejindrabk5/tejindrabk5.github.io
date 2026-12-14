---
title: "6.1 Defining a tree: 12 nodes, 11 edges, and why the degrees come first"
date: 2026-12-15 06:40:00
tags: [C, data structures, trees, parent representation, textbook]
categories: [C Data Structures]
---

Section 6.1 has almost no algorithms in it — only definitions: node, degree, level, depth, forest, ordered versus unordered trees. Every one of those words comes back in 6.2 on binary trees, in 6.4 on trees and forests, and in 7.1 on graphs. **One vague definition here means stopping to reconstruct it in every later section.**

So I built a twelve-node tree, loaded it into a **parent representation** (one array where each entry holds a value and its parent's index), then computed degrees, leaves, levels and height to see whether the textbook's claims actually hold. A definition you can compute is a definition you understand.

## Parent representation: one array holds a whole tree

```c
typedef struct { int data; int parent; } PTNode;
typedef struct { PTNode nodes[MAXN]; int r, n; } PTree;
```

The parent array is `{-1, 0, 0, 0, 1, 1, 2, 3, 4, 4, 5, 5}`, which draws as:

```
        0
      / | \
     1  2  3
    /|  |   \
   4 5  6    7
  /| |
 8 9 10 11
```

Node 0 is the root with three children; 1 has two; 2 and 3 have one each; 4 and 5 have two each; 8 through 11 are leaves. Twelve nodes, eleven edges.

Two fields, and the definition of a tree is already fully encoded: **every node except the root has exactly one parent.** `parent` is that sentence written as data. Finding a parent is O(1); finding the children means scanning the whole array, O(n).

## The numbers it printed

```
结点 双亲   度数 层次
0      -1       3      0
1      0        2      1
2      0        1      1
3      0        1      1
4      1        2      2
5      1        2      2
6      2        0      2
7      3        0      2
8      4        0      3
9      4        0      3
10     5        0      3
11     5        0      3

结点数 n = 12，边数 = 11，n-1 = 11
度数之和 = 11（等于边数，因为每个非根结点贡献一条边）
叶子结点 6 个，分支结点 6 个
树高（根为第 0 层）= 3，按课本“层次从 1 起”是 4
```

Four textbook claims line up at once:

1. **A tree with n nodes has n-1 edges.** A tree is "a finite set of n nodes with exactly one root, the rest partitioned into m disjoint subtrees" — every non-root node has exactly one edge to its parent, hence n-1 edges. Twelve nodes, eleven edges.
2. **The degrees sum to the edge count.** A node's degree is how many children it has, which is how many edges leave it downward; summed over all nodes that is the total number of edges. In the code the loop `deg[par[i]]++` also increments `edges`, so the two values are equal by construction — **which makes them a consistency check: if they ever differ, the parent array holds an illegal index.**
3. **Leaves plus branch nodes equals n.** Sounds tautological, yet people still compute leaves while forgetting that **a node of degree 1 counts as a branch.** Two nodes here have degree 1 (2 and 3); treat them as leaves and the count becomes 8, and every later formula inherits the error.
4. **Height counted by levels differs by one depending on whether levels start at 0.** The program prints 3, the textbook says 4, because the textbook puts the root at level 1. **Not a mistake, a convention** — but pick one and keep it, or "which level" becomes an endless source of off-by-one confusion.

## The leaf formula for general trees (not in the book)

Binary trees have the tidy `n0 = n2 + 1`; general trees do not, but there is a general relation. Let `n_i` be the number of nodes of degree `i`:

```text
n0 = 1 + n2 + 2*n3 + 3*n4 + ... + (m-1)*n_m
```

Two lines of derivation: the node count is `n = n0 + n1 + n2 + ...`; the edge count is both `n - 1` and the sum of out-degrees `n1 + 2*n2 + 3*n3 + ...`. Subtract, `n1` cancels, and what is left is the formula above.

Check it on this tree: `n0 = 6`, `n2 = 3` (nodes 1, 4, 5), `n3 = 1` (node 0), and `1 + 3 + 2*1 = 6`. It matches. Note that `n1 = 2` never appears — **degree-1 nodes contribute nothing to the leaf count, which is also why `n1` is absent from the binary-tree identity.**

You would never write this in production code (nobody counts every degree class just to derive the leaf count), but it is the template for the conservation argument that produces `n0 = n2 + 1` in 6.2 and the Catalan count in 6.8.

## The sentinel has to be a value that cannot be an index

```c
int par[MAXN] = {-1, 0, 0, 0, 1, 1, 2, 3, 4, 4, 5, 5};
```

The root's parent is `-1`, and that is not an arbitrary choice. **Mark the root as `parent = 0` — pointing at itself — and the test `nodes[0].parent == 0` also succeeds**, so the root becomes its own parent and the `while (p != -1)` level loop never terminates. The program does not crash; it hangs.

`-1` is better because it can never be a legal array index in C: `par[-1]` faults immediately, which is far safer than reading `par[0]` and getting a plausible-looking value. **Pick sentinels on the criterion "misuse fails loudly", not "misuse looks different".**

## What level computation costs

```c
for (i = 0; i < MAXN; i++) {
    depth = 0; int p = i;
    while (p != -1) { depth++; p = par[p]; }
    dep[i] = depth - 1;
}
```

Each node walks up to the root, O(h) per node and O(n·h) overall. With twelve nodes and height 3 that is a few dozen iterations and irrelevant. **But turn it into a 100,000-node chain (h = n) and this loop is 5×10⁹ operations** — orders of magnitude slower than building the tree.

Two fixes: **memoise**, recording the level of every node on the path as you climb so each node is computed once for amortised O(n); or **switch to a child representation and run one BFS**, where levels fall out naturally. The textbook uses the second idea in 6.4 — **level is a by-product of BFS and should not be recovered by climbing parents.**

![The source in the terminal: parent representation with degree and level statistics](/images/c-ds/tree-type-definition/01-terminal-code.png)

## Choosing among the three representations

Section 6.4 presents three, and the trade-offs are practical:

| Representation | Find parent | Find children | Suits |
|---|---|---|---|
| Parent array | O(1) | O(n), full scan | upward-only work, e.g. union-find |
| Child lists (multilist / adjacency list of children) | O(n) | O(degree) | downward-only work, e.g. traversal |
| First-child next-sibling | awkward | O(1) first child + O(1) next sibling | tree-to-binary-tree, forest traversal |

This post uses the parent array because degrees and levels are both "walk up" operations: O(1) to the parent, climb to the root and you have the level. With a child representation, computing levels means pushing level numbers down through a traversal — an extra pass for nothing.

**The real dividing line is which direction your main operations travel**, not which structure sounds more advanced. Union-find is the parent array taken to its limit — it drops `data` entirely and keeps only `parent`. Traversal wants child lists. Tree-to-binary-tree wants first-child next-sibling, because "left child, right sibling" *is* a binary tree shape.

![Running it: degrees, levels and height for twelve nodes](/images/c-ds/tree-type-definition/02-terminal-run.png)

## What I took away

**1. Definitions are the baseline for every formula that follows, not memorisation material.** Miscount the degrees once and 6.2's `n0 = n2 + 1`, 6.6's Huffman `2n-1` and 6.8's Catalan numbers are all off — and invisibly, because the formulas are right and the input was wrong.

**2. The edge-count identity is where every tree formula comes from.** Node count, edge count and the sum of degrees must agree, and any tree result can be derived from "edges = n-1 = sum of out-degrees". **Knowing that one relation beats memorising ten conclusions.**

**3. Choose levels starting at 0 or at 1 and never mix.** My program counts from 0 internally (easier depth arithmetic) and prints both. Mix them and you get output nobody can explain, like "height 4 but the largest level is 3".

**4. Sentinel values should be the ones that crash when misused.** `-1` as a parent index faults instantly on misuse; `0` silently turns the root into its own parent. **Same mistake, one produces an error and the other an infinite loop — the second costs far more.**

**5. The parent array is great for single upward queries and bad for bulk level computation.** One query is O(1), all n queries degrade to O(n·h), which is O(n²) on a chain. Memoisation or BFS is the right answer.

**6. Twelve nodes is enough to expose every definitional question.** Small enough to check by hand, large enough to cover degrees 0, 1, 2 and 3 — **a test case for definitions needs coverage, not size.**

## Where this departs from the textbook

- The textbook keeps trees abstract and illustrates with family relations; I use integer indices plus a parent array so everything can be printed, counted and self-checked
- The textbook numbers levels from 1; I number from 0 for easier depth arithmetic and print both, so readers do not have to convert
- The textbook gives no leaf formula for general trees; I added `n0 = 1 + Σ(i-1)*n_i` and verified it on this tree (6 = 1 + 3 + 2)
- The textbook does not mention the two implementation traps here — a bad sentinel causing an infinite loop, and climbing parents costing O(n·h) — both of which only appear once you write the code
- I did not implement the ordered/unordered distinction from 6.1; it is pure terminology and has no expression in code