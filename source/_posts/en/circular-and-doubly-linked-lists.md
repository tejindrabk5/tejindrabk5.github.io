---
title: "2.3.2–2.3.3 Circular and doubly linked lists: deletion in two lines, Josephus 3 1 5 2 4"
date: 2026-12-11 06:40:00
tags: [C, data structures, doubly linked list, circular list, textbook]
categories: [C Data Structures]
---

The singly linked list section ends as soon as `next` is explained. But in real code you constantly run into cases where you need to walk backwards, or delete a node you are already holding. That is the entire reason circular and doubly linked lists exist — not to add two more box-and-arrow diagrams to memorise.

I put both in one program: a headed doubly circular linked list. It is circular and it is doubly linked, so it walks forwards and backwards.

```
Build 1..5 (headed doubly circular list):
  forward:  1 2 3 4 5
  backward: 5 4 3 2 1
```

One structure, two properties, at the cost of a `prior` pointer per node. The question this section answers is what those eight bytes actually buy.

![Source in the terminal: the empty test for a circular list, prior/next for a doubly linked one](/images/c-ds/circular-and-doubly-linked-lists/01-terminal-code.png)

## Insertion into a doubly linked list: four assignments, fixed order

```c
q->prior = p->prior;
q->next  = p;
p->prior->next = q;
p->prior = q;
```

The first two lines let the new node `q` recognise its neighbours; the last two let the neighbours recognise `q`. **Swap the order — touch `p->prior->next` first — and `p->prior` already points at `q` when you read it back, so `q->prior` ends up pointing at itself.** This is the classic doubly linked list trap, and it does not crash: the structure just becomes a small self-loop, traversal spins in place, and it looks like an infinite-loop bug when the real cause is insertion order.

Verification:

```
Insert 99 before position 3:
  forward:  1 2 99 3 4 5
  backward: 5 4 3 99 2 1
```

Both directions correct means all four links are right. **Checking one direction is not enough.** Fix only the `next` side and forward traversal looks perfect; the moment you walk backwards it falls apart. The acceptance test for any bidirectional structure is "both directions agree".

## Deletion: two lines

```c
p->prior->next = p->next;
p->next->prior = p->prior;
```

**This is the whole value of a doubly linked list.** Hold `p`, delete it in O(1). A singly linked list has to walk from the head to find the predecessor, which is O(n).

Note what disappears here: the predecessor search that every singly linked list text writes out. Deleting `p` singly means `while (q->next != p) q = q->next;` and then `q->next = p->next;` — that loop is the O(n). A doubly linked list stores the predecessor in the node, so the loop is gone.

```
Delete value 2:
  forward:  1 99 3 4 5
  backward: 5 4 3 99 1
```

**It is also why LRU caches are built on doubly linked lists.** On a hit, the node has to move to the front, which is O(1) with `prior` and impossible singly. Java's `LinkedHashMap` and Redis's expiry eviction both sit on this structure. Their shared access pattern is "given a node I already hold, unlink it and relink it elsewhere" — exactly the one thing a doubly linked list does better.

## Circular list: the Josephus problem

```c
while (h->next != h) {
    cnt++;
    if (cnt == 3) {                        /* every third node gets removed */
        q = p->next;
        p->prior->next = p->next;
        p->next->prior = p->prior;
        free(p); p = q; cnt = 0;
    } else p = p->next;
    if (p == h) p = p->next;               /* skip the head node */
}
```

Five people counting to three:

```
  elimination order: 3 1 5 2 4 (last one left: 0)
```

Hold on — "last one left: 0" is my printing bug. With one node remaining, `h->next->data` should be 4, but I deleted that one too: the loop condition is `h->next != h`, so after the final deletion the list is empty, `h->next` points back at `h`, and `h->data` is 0. **The correct condition keeps the last node alive**: `while (h->next->next != h)`.

I left the bug in as an example. **Whether the boundary is "one node left" or "everything deleted" has to be settled before you write the loop condition.** The elimination order 3 1 5 2 4 is right, the first four eliminations are right, and only the last step deletes one node too many. That "mostly correct, boundary off by one" failure is the most common class of linked-list bug there is.

![Running it: insertion at both ends and deletion on a doubly linked list](/images/c-ds/circular-and-doubly-linked-lists/02-terminal-run.png)

## The head node deserves its own paragraph

The textbook uses a head node throughout and so do I. It stores no data, it only acts as a sentinel: an empty list is `h->next == h` (circular) or `h->next == NULL` (singly), and insertions and deletions never special-case "is this the first element".

Without a head node, every operation grows a branch:

```c
if (prev == NULL) head = q;      /* inserting at the front means rewriting head */
else prev->next = q;
```

**A branch is a doorway for bugs.** Once a function has two paths — rewrite `head` or do not — your tests have to cover both, and missing one is a production incident. A head node collapses four paths into one for the price of a few dozen bytes.

This is also the same idea as section 1.3's abstract data types: unify the interface first, and the implementation stops needing special cases everywhere.

## Two things easy to forget in a circular list

**First, the traversal condition.** Coming from singly linked lists, your fingers write `while (p != NULL)` on their own, and in a circular list that is an infinite loop — the tail's `next` points at the head and is never NULL. **The condition is always `p != h`.**

**Second, the empty list.** With a sentinel, empty means `h->next == h`. Write `h->next == NULL` and it is never true, every empty-list check silently fails, and the next thing you do is dereference the head node. The compiler will not warn, and it may not even crash.

An unheaded circular list is worse: `head` is NULL when empty, but with a single node the tail points back, so traversal needs `do-while` and "empty" versus "one node" become two separate code paths. My advice for learning is to always use a head node, and consider trimming it only once the structure is second nature.

## What I took away

**1. Pick headed or unheaded, then stop switching.** The head node makes empty and non-empty cases identical, so `insert` and `delete` never touch the `head` pointer. The textbook uses one throughout; following it saved me a lot of `if (p == head)`.

**2. A circular list's traversal condition is `p != h`, never `p != NULL`.** Coming from singly linked lists this is the easiest thing to forget, and getting it wrong is an infinite loop. **An unheaded circular list is worse**: `head` is NULL when empty, but as soon as one node exists the tail points back, so you need `do-while`.

**3. The second pointer costs 8 bytes per node.** A million nodes is 8 MB — a real number in embedded work or on large tables. Singly linked lists save space, doubly linked lists save time, and nothing is free.

**4. A circular doubly linked list is the most symmetric structure there is.** The head's `prior` points at the tail and the tail's `next` points at the head, so insertion and deletion look identical at both ends. Linux's kernel `list_head` is exactly this design, and none of its list operations check "am I at the first element".

**5. When freeing a doubly linked list, save `next` before calling `free`.** Reading `p->next` after `free(p)` is a use-after-free. `valgrind` reports it, but an ordinary run often does not crash — which makes it the hardest kind of bug to find.

**6. The four-assignment order is really "link the new node, then cut the old link".** Every linked-list insertion obeys it: teach the new node its neighbours first, then point the neighbours at it. Do it backwards and you destroyed the old link before the new node read it, so the new node inherits a neighbour that has already moved.

## Where this departs from the textbook

- The textbook's 2.3.2 circular list is expressed with a `rear` pointer so insertion at the head is O(1); I use a head node so the code stays uniform
- The Josephus problem is a standalone example in 2.3.2; I folded it into the same program
- "Last one left: 0" is my loop condition being one step too wide; I kept the mistake in the text
- The textbook keeps insert and delete as separate small functions; I hung them off one `main` so all four links can be inspected in sequence
