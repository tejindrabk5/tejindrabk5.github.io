---
title: "7.5 Topological sorting and critical paths: a 9-day schedule, three critical activities, and the longest of four paths"
date: 2026-12-18 06:40:00
tags: [C, data structures, topological sort, critical path, AOE, textbook]
categories: [C Data Structures]
---

Section 7.5 covers the two standard applications of a directed acyclic graph (DAG): topological sorting on an AOV network to order tasks, and the critical path on an AOE network to find the bottleneck of a project.

Topological sorting is easy to follow. The critical path is where people usually stall, buried under four symbols — `ve`, `vl`, `e`, `l` — that all say one thing: **an activity whose earliest start equals its latest start cannot slip by even one day; it is critical.**

I built a small project with 6 events and 8 activities and printed everything: the topological order, both `ve`/`vl` tables, and the per-activity slack.

## The project

The adjacency list is:

```
v0 → v1(3)  v2(2)
v1 → v3(2)  v4(3)
v2 → v3(4)  v4(3)
v3 → v5(3)
v4 → v5(1)
```

That is 8 activities: `v0→v1(3)`, `v0→v2(2)`, `v1→v3(2)`, `v1→v4(3)`, `v2→v3(4)`, `v2→v4(3)`, `v3→v5(3)`, `v4→v5(1)`. Among the 6 events, v0 is the source and v5 is the sink; v1 and v2 run in parallel in the middle, then v3 and v4 do the same.

There are only four paths from v0 to v5. Compute their lengths now, because everything later leans on them:

| Path | Length |
|---|---|
| `v0→v1→v3→v5` | 3+2+3 = 8 |
| `v0→v1→v4→v5` | 3+3+1 = 7 |
| `v0→v2→v3→v5` | 2+4+3 = 9 |
| `v0→v2→v4→v5` | 2+3+1 = 6 |

The longest is 9, so the project takes 9 days. The job of the critical path algorithm is to discover that "which path is longest" from the graph itself, rather than having a person enumerate every path.

## Topological sort: pop anything with in-degree zero

```
AOV：入度 v0=0 v1=1 v2=1 v3=2 v4=2 v5=2 
拓扑序列：v0 v1 v2 v3 v4 v5 
出队 6 个顶点（无环，拓扑排序成功）
```

The algorithm is an in-degree array plus a queue: push every vertex of in-degree zero, and when one leaves the queue decrement the in-degree of each of its successors; whichever hits zero gets pushed. In this run, after v0 leaves, v1 and v2 enter together, v1 is popped first, then v2, which releases v3 and v4, so the printout reads `v0 v1 v2 v3 v4 v5`.

But that output is only **one** valid topological order, not the answer. Enumerating all legal orders after v0 gives four:

```
(0, 1, 2, 3, 4, 5)   (0, 1, 2, 4, 3, 5)
(0, 2, 1, 3, 4, 5)   (0, 2, 1, 4, 3, 5)
```

The reason is plain: v0 must come first; v1 and v2 do not depend on each other, so either order works; v3 and v4 both wait for v1 and v2, and they do not depend on each other either; v5 must come last. That is `2 × 2 = 4`.

**"Number of vertices popped equals number of vertices" is the only cycle test you need.** If a cycle exists, the vertices on it never drop to in-degree zero, and the pop count ends up below n. A concrete case: add an edge `v3→v1` to this graph and the cycle `v1→v3→v1` appears. The in-degrees become v1=2, v2=1, v3=2, v4=2, v5=2, so the queue starts with v0 only. Popping v0 lowers v1 to 1 and v2 to 0; popping v2 lowers v3 and v4 from 2 to 1 each; the queue is empty and the run stops with just 2 of 6 vertices popped (v0 and v2). The program prints 「有环，排序失败」. Two numbers side by side make the point better than any prose.

## Critical path: push `ve` forward, pull `vl` backward

```
ve（最早开始）：v0=0 v1=3 v2=2 v3=6 v4=6 v5=9 
工程总工期 = 9
vl（最迟开始）：v0=0 v1=4 v2=2 v3=6 v4=8 v5=9 
```

- `ve`: sweep forward with `ve[v] = max(ve[u] + w(u,v))`. Two edges enter v3: through `v1→v3` it is 3+2=5, through `v2→v3` it is 2+4=6, so take 6. Event v3 cannot happen until every predecessor has finished.
- `vl`: sweep backward with `vl[u] = min(vl[v] - w(u,v))`. Two edges leave v1: to v3 it is 6-2=4, to v4 it is 8-3=5, so take 4. Vertex v1 has to protect all of its successors.

`ve[5] = 9` is the project duration, and `vl[5]` must also be 9 because the sink cannot slip. Subtracting gives each event's slack:

| Event | v0 | v1 | v2 | v3 | v4 | v5 |
|---|---|---|---|---|---|---|
| `ve` | 0 | 3 | 2 | 6 | 6 | 9 |
| `vl` | 0 | 4 | 2 | 6 | 8 | 9 |
| `vl - ve` | 0 | 1 | 0 | 0 | 2 | 0 |

The zero-slack events (v0, v2, v3, v5) line up exactly as `v0→v2→v3→v5`, matching the table above: it is the length-9 path, the longest one. Event v1 has one day of slack and v4 has two.

## Activity table: `l - e = 0` marks the critical ones

```
  活动       e   l l-e 权 是否关键
  v0→v1    0   1   1   3 
  v0→v2    0   0   0   2 ★
  v1→v3    3   4   1   2 
  v1→v4    3   5   2   3 
  v2→v3    2   2   0   4 ★
  v2→v4    2   5   3   3 
  v3→v5    6   6   0   3 ★
  v4→v5    6   8   2   1 

关键活动 3 项 / 共 8 项；关键活动权之和 = 9，工期 = 9，两者相等（关键路径上不能有空转）
```

Here `e` is an activity's earliest start (the `ve` of its tail event) and `l` is its latest start (the `vl` of its head event minus its duration). Only three of the eight activities have zero slack: `v0→v2`, `v2→v3`, `v3→v5`. They chain into `v0→v2→v3→v5` with 2+4+3=9. The program's last line — "sum of critical weights equals project duration" — is a handy self-check, **as long as the critical path is unique**.

![The source in the terminal: topological sort and the two sweeps](/images/c-ds/topological-sort-and-critical-path/01-terminal-code.png)

![Running it: the ve/vl tables and the critical-activity marks](/images/c-ds/topological-sort-and-critical-path/02-terminal-run.png)

## Changing one weight, watching the makespan move

A static table is only half the story. I changed a few edge weights and reran the same forward/backward computation. Four experiments say more than any paragraph:

| Change | Duration | Critical activities |
|---|---|---|
| Original graph | 9 | 3: `v0→v2`, `v2→v3`, `v3→v5` |
| Non-critical `v1→v4` cut from 3 to 1 | still 9 | unchanged (3) |
| Critical `v3→v5` cut from 3 to 2 | 8 | still 3 |
| Critical `v2→v3` cut from 4 to 3 | 8 | **5**: `v0→v1`, `v0→v2`, `v1→v3`, `v2→v3`, `v3→v5` |
| Non-critical `v1→v3` raised from 2 to 3 | still 9 | **5**, the same set as the row above |

Look at the third row: shortening `v2→v3` by one day drops the duration from 9 to 8, but the number of critical activities jumps from 3 to 5. Two critical paths now exist, both of length 8: `v0→v2→v3→v5` (2+3+3=8) and `v0→v1→v3→v5` (3+2+3=8), sharing the tail `v3→v5`. If you still check "sum of all critical weights equals duration", you get 3+2+3+4+3 = 15 against a duration of 8 — not an arithmetic error, but the precondition "critical path is unique" no longer holds. The correct self-check is "every critical path sums to the duration", not "all critical activities sum to the duration".

The fourth row shows a different lesson: `v1→v3` originally has one day of slack. Delaying it from 2 to 3 burns exactly that day. The duration stays 9, but the activity becomes critical. Non-critical does not mean "can be delayed freely"; it means "can be delayed within its slack".

The first and fifth rows together show that the bottleneck moves: shorten any critical activity and some path that used to have slack can step up as the new bottleneck. To actually compress a project you have to shorten every parallel critical path at once.

## Two ways to get it wrong

**First, the initial value of `vl`.** It must start at the project duration (`maxv`), not at zero. My first draft claimed "initialising `vl` to 0 makes all 8 activities look critical". I changed the code and ran it, and that is not what happens:

```
把 vl 初值从 maxv 改成 0（保留程序里那句 if (vl[i] < 0) vl[i] = 0;）：
vl（最迟开始）：v0=0 v1=0 v2=0 v3=0 v4=0 v5=0 
  活动       e   l l-e 权 是否关键
  v0→v1    0  -3  -3   3 
  ...
关键活动 0 项 / 共 8 项；关键活动权之和 = 0，工期 = 9，不相等，说明算错了
```

Every `vl` gets clamped to 0, so `l = vl[to] - w` becomes a string of negative numbers and not a single activity is marked critical. Remove the `if (vl[i] < 0) vl[i] = 0;` guard and the result is just as wrong in a different way: `vl` comes out as v0=-9, v1=-5, v2=-7, v3=-3, v4=-1, v5=0, again with zero critical activities. Both variants trip the final self-check ("0 does not equal 9, something is wrong"), but neither produces the "all eight marked critical" symptom I had imagined. The clamp only hides the negative garbage; initialise `vl` to `maxv`, or assert `vl[i] >= 0`, rather than papering over it.

**Second, the traversal order in the backward sweep.** The code loops `for (i = V-1; i >= 0; i--)`, i.e. by descending vertex number. That is valid only when the topological order happens to equal the vertex numbering — which is true here (v0, v1, v2, v3, v4, v5 is a legal topological order), but fails on a relabelled graph. The general version is: run the topological sort first and store its sequence, then sweep forward over that sequence for `ve` and backward over its reverse for `vl`. Only the loop bounds change; the formulas do not.

## What I took away: why the critical path deserves its own section

The critical path answers two questions at once: **how soon can this project finish, and which steps cannot be delayed at all**.

- Cutting a non-critical activity changes the makespan **not at all** (`v1→v4` is 3 days with a latest start of 5; shrinking it to 1 still leaves the total at 9).
- Cutting a critical activity shortens the project immediately.
- But once you cut it, **the critical path can move**: after shaving one day off `v2→v3`, the old length-9 chain drops to 8 and `v0→v1→v3→v5` steps up as a second 8-day critical path blocking the finish.

Project management calls that moving bottleneck the critical chain; this textbook barely mentions it. Real scheduling means recomputing the critical path over and over. In my program "recomputing" amounts to editing an edge weight and rerunning, which is manual, but it does make the "change one edge, watch the whole graph" causality visible.

## Where this departs from the textbook

- The textbook's `TopologicalSort` keeps zero-in-degree vertices on a stack; I use a queue. Both are correct; the only difference is which valid order comes out when several exist. I enumerated all four valid orders for comparison, which the textbook does not do
- The textbook's `CriticalPath` computes `ve` then `vl`; I do the same, but also print the activity table and the per-event `vl - ve` slack table. The textbook gives the algorithm without a table you can check by hand
- My backward sweep iterates by descending vertex number, which relies on the topological order matching the numbering; in general it should walk the reverse of the topological sequence (noted in the text)
- Added the length table for all four source-to-sink paths (8, 7, 9, 6) and four edge-weight experiments showing how the duration responds, how slack gets used up, and how the "sum of critical weights equals duration" check breaks once there are several critical paths
- Corrected my draft's claim that "initialising `vl` to 0 marks all 8 activities critical": the actual result is 0 critical activities, and the self-check reports failure