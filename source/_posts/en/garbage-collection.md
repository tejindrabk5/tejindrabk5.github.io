---
title: "8.5 Garbage collection: mark-sweep reclaims 7 objects, reference counting gets stuck at 2"
date: 2026-12-19 06:40:00
tags: [C, data structures, garbage collection, mark-sweep, reference counting, textbook]
categories: [C Data Structures]
---

Section 8.5 is only a few pages in the book, yet it is the section with the longest life. Mark-sweep, reference counting, reachability, pause time — these words show up every day in the documentation of Java, Go, Python and Swift.

I built eight objects, two chains hanging off a root, and one cycle `1→3→5→6→7→1`, then ran mark-sweep and reference counting side by side. Every number below comes from the actual output of `gc.c`, followed by several experiments I ran on copies of the program.

```
  场景 1：根只有 0，环 1→3→5→6→7→1 挂在 0 下面，全部可达
    对象:  0(rc=0,m=0) 1(rc=2,m=0) 2(rc=1,m=0) 3(rc=1,m=0) 4(rc=1,m=0) 5(rc=2,m=0) 6(rc=1,m=0) 7(rc=1,m=0)
    指针:  0→1,2 1→3 2→4 3→5 4→5 5→6 6→7 7→1
  标记-清除：标记 8 个，回收 0 个（这次没有垃圾）

场景 2：把 0 的两条出边切断（模拟 0 被置空），1..7 全部不可达
  标记-清除：标记 1 个，回收 7 个
  引用计数：仍有 6 个对象 rc > 0（环里互相引用，谁都等对方先释放）
  环上 rc： 1:1 2:0 3:1 4:1 5:2 6:1 7:1
```

At first glance the headline is "mark-sweep frees 7, reference counting leaves 6". But if you actually run the reclamation loop on those `rc` values, the picture gets sharper: **reference counting does free 2 and 4, the two objects outside the cycle; the five objects inside the cycle are what it can never reclaim.** Let me separate the two claims.

## The object graph and a four-field struct

```c
typedef struct { int id; int mark; int rc; int nref; int ref[3]; } Obj;
```

- `mark`: mark bit, 0 = unmarked, 1 = marked
- `rc`: reference count, how many pointers point at this object
- `ref[]`: who this object points to; `nref` is the out-degree

The graph is fixed:

```
0 → 1, 2
1 → 3
2 → 4
3 → 5
4 → 5
5 → 6
6 → 7
7 → 1        ← the cycle 1→3→5→6→7→1
```

There are nine edges in total, and the `rc` values also sum to 9 (0+2+1+1+1+2+1+1). "Edge count equals the sum of `rc`" is the first sanity check that `add_rc()` is doing its job.

![The source in the terminal: recursive mark plus a rebuild of the reference counts](/images/c-ds/garbage-collection/01-terminal-code.png)

## Mark: start at the roots, everything reachable is alive

```c
static void mark(int id) {
    if (id < 0 || id >= NOBJ || heap[id].mark) return;    /* 越界/已标记就停 */
    heap[id].mark = 1;
    for (j = 0; j < heap[id].nref; j++) mark(heap[id].ref[j]);
}
```

Three lines: stop check, mark yourself, recurse into every child. Two details cannot be dropped:

1. **The already-marked check has to sit inside the recursive call.** In the cycle `1→3→5→6→7→1`, node 7 points back at 1; without the check this recurses forever and blows the stack. In scenario 1, `mark()` is called 10 times in total, and 2 of those calls return immediately: `7→1` hits an already-marked 1, and `4→5` hits an already-marked 5. The other 8 calls each mark one object.
2. **The bounds check `id < 0 || id >= NOBJ`.** A stray pointer passed in should return quietly instead of treating 8 as a valid index.

The deepest path is `0→1→3→5→6→7` (or `0→2→4→5→6→7`), six stack frames. With eight objects that is fine, but on a real heap a linked list of length n can push recursion depth to n — which is exactly why the textbook's `Mark` simulates the recursion with an explicit stack. I took the shortcut here because n is 8.

**Marking is just a DFS from the root set.** Mark-sweep = DFS plus one linear sweep. Nothing more.

## Sweep: whatever is unmarked is garbage

```c
for (i = 0; i < NOBJ; i++) if (!heap[i].mark) collected++;
```

The textbook's sweep also puts the garbage block back on the free list and clears the `mark` bits. I only count, because "how to give the memory back" belongs to the allocator, not to the collector.

**Note that sweep scans the whole heap, not only the live objects.** Here it checks eight array entries; on a real heap it walks the entire heap from end to end, so the cost is proportional to heap size rather than to the number of survivors. That is the origin of the long pause associated with mark-sweep.

In scenario 2, `heap[0].nref = 0` cuts both outgoing edges of 0. The root set is just 0 itself; `mark(0)` marks only 0, the sweep counts 7 unmarked objects, and `collected = 7`. None of the five cyclic objects or the two outside the cycle escape.

## Reference counting: 6 is only a snapshot, 5 remain after the cascade

```c
static void add_rc(void) {
    for (i = 0; i < NOBJ; i++) heap[i].rc = 0;
    for (i = 0; i < NOBJ; i++)
        for (j = 0; j < heap[i].nref; j++) heap[heap[i].ref[j]].rc++;
}
```

The rule is simple: **someone points at me, `rc` goes up by one; that someone stops pointing, `rc` goes down by one; when `rc` hits zero, reclaim immediately.** The advantage is instant reclamation: the moment the last reference disappears the object can be freed, with no global pause to wait for. C++'s `shared_ptr`, Swift's ARC and CPython's object header all work this way.

Its blind spot is in the scenario 2 output — but there is a subtlety in reading it. The line "still 6 objects with rc > 0" is a **snapshot taken right after cutting 0's out-edges and recomputing rc**, not the result of running reclamation. I added a real cascade collector in a copy of the program:

- After the cut, `rc[2] = 0`, so 2 is reclaimed;
- Reclaiming 2 decrements what it points at, so `rc[4]` drops from 1 to 0 and 4 is reclaimed;
- Reclaiming 4 decrements `rc[5]`, which falls from 2 to 1 and stops there;
- In the end the objects reclaimed immediately are 2 and 4 (plus the empty shell 0 itself), **leaving five objects — 1, 3, 5, 6, 7 — every one with rc equal to 1.**

So the accurate statement is: **reference counting can clean up the tails outside the cycle; inside the cycle the five objects hold each other up and none of them can be reclaimed.** Also, the output line labelled "环上 rc" (rc on the cycle) lists object 2 as well even though 2 is not on the cycle; the label is a bit loose, and membership in the cycle is defined by the graph, not by that line.

The output also exposes an implementation detail: in scenario 1, **object 0 has `rc = 0`**. It is the root, nothing points at it, and a naive reference counter would free it on the first step. Real implementations count the roots as holders: globals, stack slots and registers all contribute to `rc`. In C++ the root is itself a `shared_ptr` variable; in Python the root is a reference in a module or stack frame. **Root references cannot be left out of the count.**

**Reference counting asks "does anybody point at me"; marking asks "is there a path from the root to me".** That one-word difference is why it loses on cycles.

![Running it: mark-sweep frees 7, reference counting leaves the cycle behind](/images/c-ds/garbage-collection/02-terminal-run.png)

## Cutting the cycle: one edge 7→1 is worth eight objects

Since the cycle is the only thing reference counting loses on, here is a second experiment on a copy: cut `0→1` and `0→2` as before, and also delete the single edge `7→1`. The recomputed counts are:

```
1:0 2:0 3:1 4:1 5:2 6:1 7:1
```

The cascade now runs to completion: 1 and 2 hit zero; reclaiming 1 sets `rc[3] = 0`; reclaiming 2 sets `rc[4] = 0`; reclaiming 4 takes `rc[5]` from 2 to 1 to 0, and then 5, 6, 7 fall one after another. **All eight objects are reclaimed.** Mark-sweep still marks 1 and collects 7.

The only difference between the two experiments is one edge, `7→1`. Break it and reference counting degenerates into an ordinary chain of frees; keep it and the counter waits forever for "the last reference" that never disappears. For the same seven garbage objects, marking does not care about shape — only reachability — so it collects them all; reference counting only looks at local in-degree and stays trapped by a five-node cycle.

## What I took away

**1. "Garbage" is defined by reachability, not by reference count.** That is the most valuable sentence in the section. For objects in memory, directory entries on disk, or rows in a database, "is this still useful?" should be answered by "can I get here from the roots?", not by "is someone pointing at it?".

**2. Mark-sweep has to stop the world.** Pointers cannot change during marking or objects get missed or mis-marked, and sweeping is linear in heap size. Eight objects finish instantly, of course, but this is the pause that Java's G1 and ZGC have spent over a decade shrinking.

**3. Reference counting suits acyclic structures; marking suits arbitrary graphs.** Directory trees and DAGs can use reference counts (a hard link is an rc), but once the object graph has a cycle you need marking. That is why CPython combines reference counting with a generational mark-sweep collector whose `gc` module exists specifically to handle cycles.

**4. Automatic GC in C is hard mainly because the roots cannot be found.** Pointers on the stack or in registers are not reported by the compiler, and pointers in globals cannot be enumerated reliably at run time. Conservative collectors like Boehm GC scan the entire stack and static area and treat every word that looks like a pointer as one — the price is false retention when an integer happens to look like an address.

**5. The generational hypothesis drops GC from O(heap) to O(survivors).** Most objects die young: put new objects in a young generation and collecting just that generation reclaims the overwhelming majority of garbage. That is the basis of Java's young/old split and V8's scavenger — absent from the textbook, but foundational to modern collectors.

**6. Tri-color marking is the core of concurrent GC.** White (unvisited), grey (visited, children pending), black (done). The mutator and the collector can run concurrently as long as a write barrier prevents missed marks. Go's collector is tri-color marking with a hybrid write barrier.

## Where this departs from the textbook

- The textbook builds mark-sweep on a heap plus free list; I model it with an object array, skipping real pointer manipulation and the free list
- The textbook mentions reference counting (8.5.1) but gives no concrete cycle; I constructed `1→3→5→6→7→1` and printed both methods side by side
- The textbook's `Mark` simulates recursion with a stack; I used plain recursion, which is safe for eight objects
- The textbook does not compare the two methods; I added three follow-up experiments — the reference-count cascade, the `rc = 0` root problem, and breaking `7→1` to reclaim everything — plus counts of `mark()` calls and early returns