---
title: "6.2 Binary trees: n0 = n2 + 1 counted, not memorised — 15 nodes give 8 and 7"
date: 2026-12-15 06:40:00
tags: [C, data structures, binary tree, complete binary tree, textbook]
categories: [C Data Structures]
---

Section 6.2 carries the densest set of formulas in the book: five properties — `n0 = n2 + 1`, at most `2^(i-1)` nodes on level `i`, at most `2^k - 1` nodes for depth `k`, the `2i` / `2i+1` indexing of a complete binary tree, and `⌊log2 n⌋ + 1` levels.

All of that is useful in an exam and almost absent from code. Nobody writing a program needs `n0 = n2 + 1`; they need a traversal. So I did it the other way round: **build a tree that can be traversed, then use the counts from the traversal to check the formulas.** A formula you have only memorised tells you nothing until you verify which one you actually remembered.

## Building by complete-tree indexing

Complete binary trees have a built-in property: numbered level by level from 1, node `i` has children `2i` and `2i+1`. So a character array in level order is enough to build the linked structure with a single recursion:

```c
BiTree build(char a[], int i, int n) {
    if (i > n || a[i - 1] == '#') return NULL;
    p = malloc(sizeof(BiTNode));
    p->data = a[i - 1];
    p->lchild = build(a, 2 * i, n);
    p->rchild = build(a, 2 * i + 1, n);
    return p;
}
```

`'#'` marks an empty slot — return `NULL` there — so the same function builds both a perfect tree and a partial one with missing children. Fifteen nodes, characters `A` through `O`, filled at indices `1..15`: A at the root, B and C below it, D through G on level three, H through O on level four.

## Preorder and inorder both agree

```
完全二叉树 15 个结点（编号 1..15）
先序：ABDHIEJKCFLMGNO
中序：HDIBJEKALFMCNGO
```

A correct preorder means the structure was wired correctly; a correct inorder on top of that means left and right were not swapped. **Those two sequences are the cheapest possible structural self-test:** a wrong preorder means the linking order is wrong, while a right preorder with a wrong inorder means the children are reversed — and that second failure is especially easy to produce, since swapping `2i` and `2i+1` in `build` compiles cleanly, runs cleanly, and reports nothing.

## Three counts: n0, n1, n2

```c
n = count(T, &n0, &n1, &n2);   // 一次遍历顺带数三类结点
```

```
结点数 n=15，n0=8，n1=0，n2=7
性质5：n0 = n2 + 1 → 8 = 7 + 1 成立
高度 = 4，log2(15+1) = 4
编号关系：结点 5 的孩子是 10、11；结点 5 的双亲是 2
```

`n1 = 0` is the signature of a perfect tree: every internal node has two children, so no node has exactly one. That also gives a special case for complete trees in general: **when the node count is odd, `n1` must be 0**, because `n = n0 + n1 + n2 = 2*n2 + 1 + n1`, and an odd `n` forces `n1 = 0`. Fifteen is odd, so `n1 = 0` here.

The derivation of `n0 = n2 + 1` fits in one sentence: **edges are conserved.** With `n` nodes, every node except the root has one edge coming from its parent, so there are `n - 1` edges. On the other side, each degree-2 node emits 2 edges, each degree-1 node 1, each leaf 0, so there are `2*n2 + n1` edges. Set them equal:

```text
n0 + n1 + n2 - 1 = 2*n2 + n1  =>  n0 = n2 + 1
```

This derivation is worth far more than the conclusion. The Huffman result in 6.6 — "n leaves produce a Huffman tree with `2n-1` nodes" — falls straight out of it: leaves `n0 = n`, therefore `n2 = n - 1`, therefore the total is `n + (n-1) = 2n - 1`. **Fifteen leaves always produce a 29-node Huffman tree.** No counting required.

Two more properties check out just as easily: a perfect tree of height 4 should hold `2^4 - 1 = 15` nodes, which it does; and level `i` holds at most `2^(i-1)` nodes, so level four holds `2^3 = 8`, and H through O is exactly 8. **A perfect tree is the ideal test case because it turns every bound into an equality**, and an equality catches a misremembered formula where a loose example never would.

![The source in the terminal: building by index and counting the three node classes in one pass](/images/c-ds/binary-tree/01-terminal-code.png)

## Sequential storage: empty slots still occupy space

Section 6.2.3 says sequential storage keeps nodes in a one-dimensional array by index, leaving gaps. The important half of that sentence is **the gaps still occupy cells** — it does not "store only what exists and skip the holes".

Stretch the same fifteen nodes into a right-leaning chain (each node has only a right child) and the `k`-th node lands at index `2^k - 1`, so the fifteenth sits at index `32767`:

```
若这 15 个结点长成一条右斜链，顺序存储要 32767 个槽（2^15 - 1），只用了 15 个 → 密度 0.05%
```

Fifteen nodes, 32767 slots, a density of five in ten thousand. **The worst case for sequential storage is `2^h - 1`, exponential in the node count**, while a linked representation always costs `3n` fields (`char` plus two pointers, 24 bytes per node after alignment).

That is precisely why sequential storage suits complete trees: every level but the last is full, gaps collect on the right of the last level only, and the waste stays under half. Bend the tree and the indices inflate by powers of two — a handful of nodes can consume tens of thousands of slots.

## Linked versus sequential: not a question of speed

| | Sequential storage | Linked representation |
|---|---|---|
| Find children | `2i` / `2i+1`, pure arithmetic | load a pointer, one access |
| Find parent | `i/2` | impossible without a parent pointer |
| Space | ≈ n for a complete tree, `2^n` for a chain | fixed 3 fields per node |
| Cache | contiguous, friendly | scattered, pointer chasing |

In practice I almost always use the linked form, because **the shape of the tree is not known in advance.** Sequential storage wins only when the structure is known to be complete or static — a heap (10.4 heapsort), a Huffman code table. Heapsort gets children of `i` as `2i` and `2i+1` with not a single `malloc` in the whole routine, precisely because this property flattens the tree into an array.

**So the real advantage of sequential storage is not saving space, it is avoiding allocation.** No `malloc`, no pointers, no cache misses, everything adjacent. Space is only saved for complete trees, but "zero allocation" is what actually matters in embedded code or anything where latency is bounded.

## Recursion depth equals tree height

`build` is recursive, so its depth equals the tree height. A perfect tree of fifteen nodes is four deep — safe. **But a 100,000-node chain is 100,000 deep**, and with the default 8 MB stack and a few dozen bytes per frame, it overflows long before that.

This coupling is easy to miss: **the recursive formulation of binary tree code silently assumes the tree is balanced.** Production code that loads a user-supplied tree — which may have been shaped into a chain on purpose — will blow the stack inside `build`. Either build iteratively with an explicit stack, or validate the depth first. The textbook never mentions this because it assumes trees arrive in random shapes.

## One detail that is easy to get backwards

Inside the recursion, `n` in `build(a, 2*i, n)` is the **array length**, not the node count. If the tree is sparse and contains `#`, then `2*i` can exceed the array length, so the guard order must be `i > n` first and `a[i-1]` second:

```c
if (i > n || a[i - 1] == '#') return NULL;   /* 顺序不能反 */
```

Reverse it and you read `a[i-1]` out of bounds. It is the same class of mistake as the `j*COL+i` in section 1.2, except this one happens on the heap, so it may read a plausible-looking garbage value and produce "the tree was built but the shape is wrong" — **ten times harder to diagnose than a crash**.

![Running it: fifteen nodes, n0/n1/n2 and property 5](/images/c-ds/binary-tree/02-terminal-run.png)

## What I took away

**1. `n0 = n2 + 1` has exactly one source: edge conservation.** Remember "every non-root node contributes one edge" and three of the five properties follow by yourself. Memorise the conclusions instead and you will recall them backwards after the exam — `n2 = n0 + 1` is the version people invent.

**2. A perfect tree is the best test case because every bound becomes an equality.** Fifteen nodes, height 4, `2^4 - 1 = 15`, eight nodes on the last level, `n1 = 0`, `n0 = 8` — six numbers that confirm each other, so any misremembered one shows up immediately.

**3. Sequential storage saves allocation, not space.** Space only approaches `n` for complete trees; the real value is that the whole tree is one contiguous block with no pointers, no `malloc` and no cache misses. That is half of why heapsort is fast.

**4. A skewed tree in sequential storage is an exponential waste; remember `2^h - 1`.** Fifteen nodes needing 32767 slots is not "a bit wasteful", it is "unusable": a chain of ten thousand nodes would need `2^10000` slots, a number with no physical meaning.

**5. Recursion depth equals tree height, and a chain overflows the stack.** The textbook assumes balance; real input does not guarantee it. **Any recursion over external data needs its worst-case shape considered first.**

**6. Guard order is not a style question.** `i > n` must come before `a[i-1]`, otherwise you have an out-of-bounds read rather than "one extra empty slot". C will not check for you; it will hand you a quiet, wrong value.

## Where this departs from the textbook

- The textbook uses `TElemType` (usually a `char` typedef); I write `char` directly, since this post is about structure rather than element type
- The textbook's `CreateBiTree` builds from a preorder sequence with `#` markers, one character per node; I build by level-order index because the premise is "a complete tree of fifteen nodes", which indexing guarantees
- The textbook says sequential storage "may waste space" without numbers; I computed `2^15 - 1 = 32767` slots and a 0.05% density, turning "may waste" into a magnitude you can judge
- The textbook never mentions that recursion depth equals tree height, nor the ordering of `i > n` against `a[i-1]`; both are implementation details you only meet when writing the code