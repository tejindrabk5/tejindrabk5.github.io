---
title: "7.2 Graph storage: a 36-cell matrix is 144 bytes; 16 arc nodes plus 6 heads come to 352"
date: 2026-12-17 06:40:00
tags: [C, data structures, graphs, adjacency matrix, adjacency list, textbook]
categories: [C Data Structures]
---

Section 7.1 is all vocabulary (vertex, arc, degree, path, connectivity, spanning tree); 7.2 delivers the two storage layouts: the adjacency matrix and the adjacency list.

Vocabulary is best verified not by reciting it but by **counting degrees and edges in code** and checking identities such as "sum of degrees = 2 × number of edges". Storage, on the other hand, deserves an actual space calculation — "adjacency lists suit sparse graphs" means nothing until you know how sparse, and the break-even point is different on a 64-bit machine than on the 32-bit hardware the textbook was written for.

## A 6-vertex, 8-edge undirected graph

Edges: `AB AC BC BD CE DE DF EF`.

The adjacency matrix is symmetric, because an undirected edge `(u,v)` is equivalent to two arcs `u→v` and `v→u`:

```
邻接矩阵（6 x 6 = 36 个格子，其中 16 个是 1）：
     A B C D E F
  A  0 1 1 0 0 0
  B  1 0 1 1 0 0
  C  1 1 0 0 1 0
  D  0 1 0 0 1 1
  E  0 0 1 1 0 1
  F  0 0 0 1 1 0
```

The adjacency list is built by head insertion, so every chain is reversed:

```
  A(2) → C B ^
  B(3) → D C A ^
  C(3) → E B A ^
  D(3) → F E B ^
  E(3) → F D C ^
  F(2) → E D ^
```

The number in `A(2)` is the degree. In the list the degree is the chain length; in the matrix it is the count of ones in the row, and the two agree:

```
度数（无向图：矩阵该行 1 的个数 = 邻接表链长）： A=2 B=3 C=3 D=3 E=3 F=2
度数之和 = 16 = 2 * 边数 8
```

The handshake identity (every edge contributes two to the degree sum) is elementary, yet in code it is **the single best self-check**: an odd degree sum means a reverse arc went missing while building the graph. A few more numbers fall out of the same output:

- the matrix holds exactly `2E = 16` ones, and the diagonal is all zeros (no self-loops)
- the two degree-2 vertices are A and F; the other four have degree 3. Max degree 3, min degree 2, average `16/6 ≈ 2.67`
- the graph is connected (BFS from A reaches all six), and the cycle rank is `e - n + 1 = 8 - 6 + 1 = 3` — the same "3 edges to delete before it becomes a tree" that comes back in the spanning-tree section

## Space: only arithmetic tells you what "sparse" means

```
空间对比：矩阵 36 个 int（144 字节）；邻接表 16 个边结点（每点 16 字节）+ 6 个头
```

The program's own figure counts only the arc nodes (256 bytes) and omits the six heads. I printed `sizeof` to close the gap: `sizeof(ArcNode) = 16` (4 bytes for `adjvex` + 8 for the pointer + 4 bytes of padding), `sizeof(VNode) = 16` (1 byte `data` + 7 bytes padding + 8 byte pointer), and the whole `ALGraph = 6×16 + 2×4 = 104` bytes. So:

- adjacency matrix: `6 × 6 × 4 = 144` bytes
- adjacency list: 16 arc nodes × 16 = 256 bytes, plus 6 heads × 16 = 96 bytes, total 352 bytes

**352 against 144 — the list is 2.4 times the matrix, so the matrix wins here.** That feels backwards next to "adjacency lists suit sparse graphs", but "sparse" is relative to three constants that are easy to forget:

- the matrix costs `4n²`, independent of the edge count
- each undirected edge creates **two** arc nodes, and a 64-bit arc node is 16 bytes, so every extra edge costs 32 bytes; on top of that each vertex carries a 16-byte head
- solve `4n² = 32e + 16n`: the break-even is `e = n(n-4)/8 ≈ n²/8`

Plug in n = 6: `e = 6×2/8 = 1.5`, meaning that with six vertices the list is already bigger once the graph has more than one edge — so this loss is no accident. The familiar textbook threshold `e ≈ n²/4` belongs to 32-bit machines: an `ArcNode` of int 4 bytes + pointer 4 bytes is 8 bytes, so each edge costs 16 bytes, and `4n² = 16e` gives `e = n²/4`, twice today's threshold. **On 64-bit the pointer doubles and alignment adds 4 bytes of padding, which halves the break-even density.**

A few scales show the trend (real byte counts on 64-bit macOS, list including head nodes):

| n | e | Adjacency matrix | Adjacency list | Winner |
|---|---|---|---|---|
| 100 | 400 | 39.1 KB | 14.1 KB | list, 2.8× smaller |
| 1000 | 3000 | 3.9 MB | 109 KB | list, 35.7× smaller |
| 1000 | 30000 | 3.9 MB | 953 KB | list, 4.1× smaller |
| 1000 | 100000 | 3.9 MB | 3.1 MB | list, 1.2× smaller |
| 1000 | 400000 | 3.9 MB | 12.5 MB | **matrix, 3.3× smaller** |

That last row is worth a second look: 1000 vertices and 400,000 edges is density `e/n² = 0.4`, past the `1/8` threshold, and the matrix spends 3906 KB instead of the list's 12.5 MB. **On dense graphs the matrix wins on space as well as on edge lookup.**

**Bottom line: at small scale, do not agonise over it; the list only pulls clearly ahead at larger scale.** And "larger" is decided by whether `e/n²` crosses 1/8, not by whether the edge count looks big. The textbook never says this, but it is worth knowing when writing code.

![The source in the terminal: matrix and adjacency list built side by side](/images/c-ds/graph-storage-structures/01-terminal-code.png)

![Running it: degrees, edge count and the space comparison](/images/c-ds/graph-storage-structures/02-terminal-run.png)

## What I took away: choosing among the four layouts

Section 7.2 lists four layouts: adjacency matrix, adjacency list, orthogonal list (directed graphs), and adjacency multilist (undirected graphs). The choice is practical:

| Layout | Space | Test u→v | Iterate v's neighbours | Best for |
|---|---|---|---|---|
| Adjacency matrix | O(n²) | O(1) | O(n) | dense graphs, frequent edge tests |
| Adjacency list | O(n+e) | O(deg) | O(deg) | sparse graphs, neighbour iteration |
| Orthogonal list | O(n+e) | O(out-deg) | both out and in | directed graphs needing in- and out-degree |
| Adjacency multilist | O(n+e) | O(deg) | one record per edge | undirected graphs needing edge deletion |

Later, 7.3's DFS/BFS use lists, 7.4's Prim uses a matrix (it repeatedly grabs the cheapest edge, and O(1) edge tests pay off), and 7.6's Dijkstra uses a matrix. No layout is simply "better"; it depends which operations the algorithm performs. DFS walks edges one at a time, so a list fits; Prim scans all vertices for the minimum edge each round, and a matrix does it in one flat loop.

One more thing easy to overlook: **the matrix's O(1) edge test only earns its keep on dense graphs.** On a sparse graph, testing "is there an edge between u and v" comes back instantly from the matrix while the list has to walk u's chain — but at density of a fraction of a percent the wasted space buys very little. Quantify the trade-off and it reduces to the table above plus the `e/n²` ratio.

## A real trap: head insertion reverses the order

When an adjacency list is built by head insertion, iterating a vertex's neighbours visits them in **reverse input order**. The output makes it visible: A's chain reads `C B`, while AB came first in the input.

That is harmless when all you need is the set of neighbours, yet it bites in three ways:

- two DFS runs over the same graph can produce different visit orders, depending on how the edges were entered
- comparing debug output against a hand calculation from the textbook fails on order, and it looks like your code is wrong when it is not
- reproducing a particular order requires reversing the edge table first, which is awkward

To keep input order, either use tail insertion (one extra tail pointer) or hang the edges by looping over the edge table backwards — the same trick I used in 6.4 when building the first-child next-sibling tree. `graph_store.c` deliberately does not use it, because this section wants to show the reversal, but it is worth remembering when reading traversal output.

## Where this departs from the textbook

- The textbook's `ArcType` carries information on the arc (a weight); here the graph is undirected and unweighted, so `adjvex` stores only a vertex index
- The textbook's `CreateUDN` reads edges interactively with `scanf`; I hard-code the edge table so every run prints the same thing
- The space comparison is mine — the textbook only says "adjacency lists suit sparse graphs" without numbers. I included the six head nodes via `sizeof` and derived the 64-bit break-even `e = n(n-4)/8`
- The textbook's `e ≈ n²/4` is the 32-bit figure; I spell out the difference between the two pointer widths
- Added connectivity and cycle rank (`e-n+1 = 3`), both verifiable from the same output