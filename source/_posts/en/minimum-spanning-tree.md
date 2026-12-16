---
title: "7.4 Minimum spanning trees: Prim and Kruskal both land on 15, and this graph's MST is actually unique"
date: 2026-12-17 06:40:00
tags: [C, data structures, minimum spanning tree, Prim, Kruskal, textbook]
categories: [C Data Structures]
---

The first half of 7.4 covers connectivity and spanning trees (DFS spanning trees, articulation points); the second half presents the two classic minimum spanning tree algorithms, Prim and Kruskal.

After implementing both, the interesting question is not "which is faster" but "**on the same graph, why do their edge orders differ so much while the result must be identical**". Pseudocode cannot answer that; you have to print every edge as it is chosen.

## A 6-vertex, 10-edge weighted graph

```
A-B 6   A-C 1   A-D 5   B-C 5   B-E 3
C-D 5   C-E 6   C-F 4   D-F 2   E-F 6
```

The ten weights add up to 43. With 6 vertices and 10 edges the cycle rank is `10 - 6 + 1 = 5`, so choosing which 5 edges (`n-1`) survive as the spanning tree is exactly what the algorithms are for.

## Prim: grow outward from one vertex

Prim's bookkeeping resembles Dijkstra's: `lowcost[i]` is "the cheapest edge from vertex i into the chosen set". Each round picks the smallest such value and pulls that vertex in, then relaxes the rest using the newcomer. The code keeps a parallel array `near[i]` recording which chosen vertex supplies that cheapest edge — it is what prints the edge names and reconstructs the final set.

```
Prim（从 A 出发）：
  加入 A-C 权 1
  加入 C-F 权 4
  加入 F-D 权 2
  加入 C-B 权 5
  加入 B-E 权 3
  Prim 总权 15
```

Laying out `lowcost`/`near` round by round makes the picture sharper (A is chosen; the initial values are A's direct edge weights, unbounded edges as 99999):

| Round | Picked | Via | Weight | lowcost afterwards (B,C,D,E,F) |
|---|---|---|---|---|
| init | — | — | — | 6, 1, 5, ∞, ∞ |
| 1 | C | A | 1 | 5, 1, 5, 6, 4 |
| 2 | F | C | 4 | 5, 1, 2, 6, 4 |
| 3 | D | F | 2 | 5, 1, 2, 6, 4 |
| 4 | B | C | 5 | 5, 1, 2, 3, 4 |
| 5 | E | B | 3 | all picked |

Look at the order: `A-C(1)` → `C-F(4)` → `F-D(2)` → `C-B(5)` → `B-E(3)`. It does not climb monotonically — `F-D(2)` is cheaper than the preceding `C-F(4)` — but D's cheap neighbour is only visible after F joins the set. Notice also that round 3 changes nothing in `lowcost`: neither `D-B(5)` nor `D-C(5)` beats the current values. Prim spreads along the boundary, not along globally cheapest edges.

That is the essence of Prim: **it only asks which edge on the boundary of the chosen set is cheapest**, so the sequence inevitably radiates outward from the start vertex.

## Kruskal: start from the cheapest edge

```
Kruskal（边按权排序后逐条试）：
  加入 A-C 权 1
  加入 D-F 权 2
  加入 B-E 权 3
  加入 C-F 权 4
  跳过 C-D 权 5（两端已连通，加了成环）
  加入 B-C 权 5
  Kruskal 总权 15，选了 5 条边
```

Kruskal follows the weights: 1, 2, 3, 4, 5, 5… The program's double-loop exchange sort is not stable, so the three weight-5 edges happen to come out as `C-D, B-C, A-D`. It tries `C-D(5)` first; by then C and D are already connected through `C-F-D` (both C-F and D-F are in), so adding it would close a cycle and it is skipped. Next comes `B-C(5)`, which is taken. Five edges collected, loop stops, and `A-D(5)` is never even examined.

The edge sets the two algorithms select are in fact **identical**: `{A-C, C-F, F-D, C-B, B-E}`. Only the order differs — Prim takes `C-F` before `F-D`, Kruskal takes `D-F` before `C-F`.

## This graph's MST happens to be unique

When I first wrote these notes I added a casual remark: "there are three weight-5 edges (`A-D`, `B-C`, `C-D`), so if the input order changes Kruskal would probably take `C-D` instead, and the two algorithms really would disagree." Then I enumerated all 252 five-edge subsets (`C(10,5) = 252`) and found that claim is false:

```
枚举 252 个 5 边子集，能构成生成树且总权 = 15 的只有 1 棵：
  A-C, B-C, B-E, C-F, D-F
```

Only `B-C` among the three weight-5 edges can enter the MST; the other two cannot, no matter the tie order. The reason is that the four cheaper edges (`A-C 1`, `D-F 2`, `B-E 3`, `C-F 4`) already split the vertices into two components: `{A, C, D, F}` and `{B, E}`.

- `A-D(5)` has both ends inside the first component and closes the cycle `A-C-F-D-A`, so it is always skipped
- `C-D(5)` also has both ends inside the first component (C-F-D already connects them) and is always skipped
- the only weight-5 edge crossing between the two components is `B-C(5)`, and it is taken

So **no matter how tied edges are ordered, Kruskal lands on the same tree**, and Prim started from A produces the same edge set. This is the cut property in action: the unique cheapest edge across any cut belongs to every MST, and in this graph every cut has a unique cheapest edge.

"Equal weights can make the MST non-unique" is true as a possibility — **but whether it actually happens depends on whether another equal-weight edge can substitute**, not on spotting a tie.

![The source in the terminal: Prim's lowcost array and Kruskal's union-find](/images/c-ds/minimum-spanning-tree/01-terminal-code.png)

![Running it: two algorithms, two orders, one total weight of 15](/images/c-ds/minimum-spanning-tree/02-terminal-run.png)

## What I took away: why Kruskal needs union-find

Kruskal asks exactly one question per edge: **are these two endpoints already connected?**

Answering it with DFS/BFS each time costs `O(e·(n+e))` over n vertices and e edges — tolerable on sparse graphs, hopeless on dense ones. Union-find answers it in near-constant time (with the two optimisations from 6.5), leaving "sorting the edges" as the bottleneck at `O(e log e)`.

That explains why 6.5 sits where it does: **it lives in the tree chapter, but its main battlefield is the graph chapter.** This program reuses the negative-size convention from 6.5: `uf[root] = -size`, `find` walks `while (uf[x] >= 0) x = uf[x]`, and merging is just `uf[ru] = rv`. It does neither union-by-rank nor path compression, because on a 10-edge graph every answer is correct anyway; at scale both are mandatory or the union tree degenerates into a chain.

## Choosing between Prim and Kruskal

| | Prim | Kruskal |
|---|---|---|
| Complexity | O(n²) with a matrix | O(e log e) |
| Fits | dense graphs (e near n²) | sparse graphs (e far below n²) |
| Structures | adjacency matrix + lowcost array | edge list + union-find |
| Start | must pick a starting vertex | no starting vertex |

My Prim uses the adjacency matrix because finding the minimum `lowcost` scans n entries, and that scan is where the `O(n²)` comes from. With a heap (priority queue) it drops to `O(e log n)` — the same trick as the heap version of Dijkstra in 7.6.

One clarification against 7.3, worth repeating: **Prim's `lowcost` is not Dijkstra's `dist`**. `lowcost[i]` is always the minimum single edge from i into the chosen set, and a relaxation simply assigns the edge weight; Dijkstra's `dist[i]` is a whole path length from the source, and a relaxation writes `dist[u] + w(u,i)`. The two routines look ninety percent the same; the difference is that one line — write an accumulation in Prim's relaxation, or a bare weight in Dijkstra's, and you get a program that runs and lies.

## Articulation points: the other half of 7.4

Section 7.4 also defines an articulation point: remove it and the graph falls apart. The algorithm maintains `low[]` and `dfn[]` during DFS, where `low[v]` is the earliest discovery time reachable from v's subtree through back edges.

Criterion: for a DFS tree edge `(u,v)`, if `low[v] >= dfn[u]` then u is an articulation point (the root is special: it is one only when it has two or more DFS children).

For this weighted graph I brute-forced the check — delete each vertex in turn and see whether the remaining five stay connected: **removing any of A, B, C, D, E, F leaves the rest connected**, so there are no articulation points. Similarly, deleting any single edge does not disconnect it, so there are no bridges. The graph is 2-vertex-connected and 2-edge-connected, which also explains its five independent cycles.

I did not put articulation-point code here because it is tightly coupled to DFS from 7.3, and half of it would duplicate that post; it belongs beside the traversal write-up.

## Where this departs from the textbook

- The textbook stores Prim's frontier in a `closedge` array of `{adjvex, lowcost}`; I keep two parallel arrays `near[]` and `lowcost[]` with the same meaning, but the per-round table is easier to check
- The textbook hands out Kruskal as pseudocode without a concrete union-find implementation (6.5 already covered it); I reused 6.5's `uf[]` negative-size convention
- The line "skipped C-D weight 5" is printed so the cycle rejection is visible; the textbook omits it
- The textbook says equal weights may make the MST non-unique; I enumerated all 252 subsets, showed this graph has exactly one MST, and corrected my own earlier claim that a different sort would pick `C-D`
- Added the brute-force articulation-point / bridge check (this graph has none) and pointed out that Prim's lowcost and Dijkstra's dist differ in one relaxation line