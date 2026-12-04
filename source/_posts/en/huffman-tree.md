---
title: "Huffman trees: picking the two smallest nodes, and an equivalent set of codes"
date: 2026-11-21 22:10:00
tags: [C, data structures, huffman, encoding]
categories: [C Data Structures]
---

The textbook explains the method clearly: repeatedly take the two trees of smallest weight from the forest, join them under a new root whose weight is their sum, and do that n-1 times.

The only place the code needs thought is `Select` — **how to pull the two smallest out of a pile of nodes**. The textbook does one pass maintaining `min1`/`min2`:

```c
if (HT[i].weight < min1) { min2 = min1; *s2 = *s1; min1 = HT[i].weight; *s1 = i; }
else if (HT[i].weight < min2) { min2 = HT[i].weight; *s2 = i; }
```

`min1` is the current smallest, `min2` the second smallest. A new element smaller than `min1` pushes `min1` down into `min2`; smaller than `min2` only, and it takes `min2` directly. That displacement idiom is worth remembering; it shows up everywhere.

## Check the result first

Weights `5 29 7 8 14 23 3 11` over eight characters `A..H`:

```
  ch   weight code
  A    5      0001
  B    29     10
  C    7      1110
  D    8      1111
  E    14     110
  F    23     01
  G    3      0000
  H    11     001

  WPL = 271, Select scanned 35 nodes in total

  internal nodes: 8 15 19 29 42 58 100
```

I kept assuming I had the WPL wrong, because 271 is an ugly number. By hand: weight 5 has code length 4, 29 has 2, 7 has 4, 8 has 4, 14 has 3, 23 has 2, 3 has 4, 11 has 3 —

```
5*4 + 29*2 + 7*4 + 8*4 + 14*3 + 23*2 + 3*4 + 11*3 = 271
```

It adds up. Also note **the long codes go to the small weights**: `G` at weight 3 gets length 4, `B` at 29 gets length 2. That is the whole point of Huffman — frequent characters short codes, rare characters long ones.

The `internal nodes: 8 15 19 29 42 58 100` line lists the weights of the newly created internal nodes in creation order. That final 100 is the sum of all weights and also the root's weight, which makes a good assertion: **the root weight must equal the sum of all leaf weights**. 100 is `5+29+7+8+14+23+3+11`, correct.

`Select scanned 35 nodes` can be accounted for too: the first call scans 8, the second 9, so the total should be `8+9+...+14 = 77`? It is not — it is 35. Because merged nodes carry a `parent`, and `if (HT[i].parent) continue` skips them (the loop still runs over the index range, but those iterations never reach `g_scan`). I assumed 77 at first and only remembered where the counter sits after reading my own code: after the `continue`.

## An accidental discovery: the codes can be inverted wholesale

I wanted to try "what happens if the left and right children are built the other way round". Swapping `lchild`/`rchild` on every internal node and re-walking the paths:

```
  A: 0001   -> 1110
  B: 10     -> 01
  C: 1110   -> 0001
  D: 1111   -> 0000
  E: 110    -> 001
  F: 01     -> 10
  G: 0000   -> 1111
  H: 001    -> 110
  WPL still 271
```

Every bit flips, `A`'s `0001` becomes `1110`, `D`'s `1111` becomes `0000`. And the WPL does not move: still 271.

The conclusion: **Huffman coding is not unique**. Which child goes left is a convention; both code sets are legal, prefix-free, and equally optimal. If you see a different code for the same weights somewhere else, nobody necessarily made a mistake.

(The flip side: precisely because it is not unique, tests cannot compare code strings against a "standard answer". Compare the WPL and the prefix-free property instead.)

## That Select which looks fine at a glance

I wrote a "two passes" version next to it: first pass finds the smallest, second pass finds the second smallest. It reads more directly, but the second pass never excludes the node the first pass picked:

```c
for (...) if (!HT[i].parent && HT[i].weight < min2) { min2 = ...; *s2 = i; }
/* the min1 node is still in there */
```

So the second pass picks the same node again. The check in the program says:

```
=== Select that does not exclude its first pick ===
  -> picked the same node twice, tree is invalid
```

The `return -1` is a guard I added. Without it, `s1 == s2` gives one node two parents, and walking the path for codes later either loops forever or produces an empty code — **and it does not necessarily crash right away**.

This "two indices happen to be equal" class of bug is nasty because most data never triggers it (only when the two smallest are the same node), every test case you run passes, and it surfaces in production.

![Xcode: the displacement form of Select, and below it the version that does not exclude the first pick](/images/c-ds/huffman-tree/01-xcode-huffman.png)

![Terminal: the code table, WPL, internal weights, the swapped-children codes, and the duplicate-pick check](/images/c-ds/huffman-tree/02-terminal-run.png)

## Next

7.3, graph traversal. DFS and BFS themselves are short; the annoyance is the storage — adjacency matrix or adjacency list. I plan to write both and produce identical sequences on the same graph.

---

**Reproducing it**: [huffman.c](/c-ds/huffman-tree/huffman.c). Change the last argument of `BuildHuffman` to 1 to see the "same node picked twice" check fire.
