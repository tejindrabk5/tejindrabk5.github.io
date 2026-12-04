---
title: "A singly linked list: swap two assignments and the list bites its own tail"
date: 2026-10-24 20:15:00
tags: [C, data structures, linked list]
categories: [C Data Structures]
---

Last post ended with "a linked list trades those moves for pointers", said as if it were easy. Sitting down to actually write one, the list itself is not hard. What is hard is the order of two assignment lines.

The textbook's `ListInsert` ends like this:

```c
s->next = p->next;
p->next = s;
```

I did not copy that. I tried it the other way round. The program did not crash and printed no warning. The run came out as:

```
沿着 next 往下走，最多打印 12 个：
99 99 99 99 99 99 99 99 99 99 99 99
卡住了：这个结点的 next 指着它自己
```

The chain of 1 2 3 4 5 was gone. The whole list had become a single node biting its own tail.

## What the dummy head node buys you

Start with the less alarming part.

Without a head node, inserting at the first position and deleting at the first position both have to modify `L` itself, which forces the parameter to be `LinkList *L` and fills the code with `(*L)->next`. Add a dummy head node and `L` always points at a node that holds no data, so "insert at position 1" and "insert at position 5" become the same job: find the predecessor, change its `next`.

![ListInsert in Xcode: p starts at the head node and stops at i-1](/images/c-ds/linked-list-pointer-order/01-xcode-insert.png)

The price is one extra node per list, and every traversal has to start from `L->next` rather than `L`. I got that wrong on the first pass: `PrintList` began with `p = L`, so the first item printed was always garbage, because the head node's `data` was never assigned.

## The order of those two lines

Back to the 99s.

`p` sits at position i-1. `s` is the freshly malloc'd node.

The correct order is: connect the new node first, break the old link second. `s->next = p->next` ties the new node onto whatever followed p, and only then does `p->next = s` point p at the new node.

Write it the other way and the first statement `p->next = s` has already replaced `p->next` with `s`. The second statement `s->next = p->next` therefore reads `s` itself, so you get `s->next = s`. Everything that used to follow p loses its last reference and leaks.

Nothing tells you. It just quietly prints twelve 99s — twelve because my print loop had `k < 12`, otherwise it would spin until you hit Ctrl+C.

![Terminal: the working version runs, then the version with the cycle](/images/c-ds/linked-list-pointer-order/02-terminal-cycle.png)

One aside: in a real project this bug usually surfaces as "the program hangs" or "memory keeps climbing", and by the time you go looking, you are nowhere near those two lines.

## A subtler mistake on delete

Insert has its two lines swapped. Delete has them in the right order but puts `free` in the wrong place.

The textbook does this: reconnect the chain, copy the value out, then free.

```c
q = p->next;
p->next = q->next;      /* reconnect first */
*e = q->data;           /* then take the value */
free(q);
```

I changed it to free first, take the value second, and ran it:

```c
free(q);
*e = q->data;
```

Zero warnings, runs fine, and sometimes even returns the right value — the block has not been handed to anyone else yet. Rather than trust luck, I rebuilt with `-fsanitize=address` and ran again:

![Terminal: AddressSanitizer catches the heap-use-after-free](/images/c-ds/linked-list-pointer-order/03-asan.png)

```
ERROR: AddressSanitizer: heap-use-after-free
READ of size 4
    #0 main uaf.c:22
freed by thread T0 here:
    #1 main uaf.c:21
```

The first time I used ASan I stared at that `freed by ... uaf.c:21` line for a while, because it prints both stacks: who let go of the memory, and who peeked at it afterwards. Without it, this class of bug waits quietly for some late-night crash.

## Insert at head vs insert at tail

The textbook's `CreateList` inserts at the head, so the order comes out reversed. I had assumed it would build 1 2 3 4 5 in order, and when it printed `5 4 3 2 1` I went looking for a mistake in my code.

```
[尾插] 1 -> 2 -> 3 -> 4 -> 5 -> NULL
[头插] 5 -> 4 -> 3 -> 2 -> 1 -> NULL
```

Thinking about it for a second makes it obvious: head insertion always stuffs the new node right behind the head, so the first one in gets pushed to the very back.

Tail insertion needs a maintained tail pointer `r`. Without it every insert walks from the head to the end, and building n nodes becomes `O(n^2)`. At small sizes you cannot see this at all; at ten thousand elements the difference is "instant" versus "about a second".

## Compared with a sequential list

The textbook's table says: index lookup is `O(1)` for the array and `O(n)` for the list; insert and delete cost a batch of moves for the array and a pointer change for the list.

That last claim has a precondition — **you already hold the predecessor**. If all you know is "insert at position i", you still have to walk to i-1, which is `O(n)` again.

I measured the index lookup. Requesting the 9th element returns ERROR because the list only holds 7, and the boundary check is right:

```
取第2个 5
取第9个 -> ERROR
```

One more thing the textbook never mentions: every node is a separate malloc, scattered across the heap, so a traversal mostly misses cache. At equal element counts, walking a list is often several times slower than walking an array, and that is the part the saved pointer work does not necessarily win back. I did not time this one, so treat it as experience rather than measurement — flagged as such.

## Next

2.4 is polynomials and their addition. The textbook stores coefficients and exponents in a singly linked list with a dummy head, and adding two polynomials is really a merge — except the step "drop the node when the coefficient becomes zero", which is wordier to write than you would expect.

That post prints the whole `1 + 2x - 3x^5` plus `-1 + 2x^3 + 3x^5` run, so you can watch it merge node by node.

---

**Reproducing it**: three files in `tools/02-03-linklist/` — [linklist.c](/c-ds/linked-list-pointer-order/linklist.c) is the working version, [cycle.c](/c-ds/linked-list-pointer-order/cycle.c) is the swapped-order version, [uaf.c](/c-ds/linked-list-pointer-order/uaf.c) is the misplaced `free`. The third one only reveals itself under `-fsanitize=address`.
