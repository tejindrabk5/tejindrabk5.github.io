---
title: "Circular queues: why one slot has to stay empty"
date: 2026-11-05 21:25:00
tags: [C, data structures, queue, circular buffer]
categories: [C Data Structures]
---

The sentence that grates in this section is "to distinguish empty from full, one element of space is usually left unused".

My first reaction was: who gets to waste a slot? I allocated the array, so a capacity of 10 holds 9 — how is that not waste.

So I wrote the intuitive version, intending to prove that nothing needs wasting.

## The intuitive version accepts nothing at all

`front == rear` marks an empty queue; no argument there. And when the queue fills up, rear wraps around and catches front, which is also `front == rear` — so use that for full as well.

```c
int BQ_Empty(BadQueue *Q) { return Q->front == Q->rear; }
int BQ_Full(BadQueue *Q)  { return Q->front == Q->rear; }   /* same as above */
```

Running it:

```
=== version 1: front == rear used as empty AND full ===
  push 1 rejected: FULL
  push 2 rejected: FULL
  push 3 rejected: FULL
  ...
  front=0 rear=0
  is_empty: yes   is_full: yes
  pop rejected: EMPTY
```

At initialization both `front` and `rear` are 0, so both conditions hold. The queue is empty and full from the moment it is born: nothing goes in, nothing comes out.

Not a profound bug, but it shows something: **empty and full really are the same state if all you look at is pointer position**. It is not a matter of whether I want to waste a slot; the information is not there.

## So either store more information, or store one element less

Three options:

1. Leave one slot unused, test full with `(rear + 1) % N == front` — the textbook's approach, at the cost of one slot.
2. Add a `count` field, increment on push, decrement on pop, empty when `count == 0`, full when `count == N`. No capacity lost.
3. Add a `tag` recording whether the last operation was a push or a pop, which also distinguishes the two.

I took option 1. The reason is unglamorous: `count` and `tag` both add a variable that has to be maintained on every push and pop, which is one more place to forget; "one slot short" is a fact fixed at compile time and impossible to get wrong. When the tenth element is refused, `Q_Full` says so honestly, with no silent error.

The cost is real — a 10-slot array stores 9. If memory is tight (a UART buffer on an embedded target, say), the `count` version is worth more. That is a trade-off, not a correctness question.

## Watching the pointers wrap

Capacity 9, fill it, pop four, push four, tracking front and rear:

![Terminal: both versions in full, showing how front and rear move across pushes and pops](/images/c-ds/circular-queue/02-terminal-run.png)

```
  op       front  rear   length   result
  push     0      9      9        ok
  push     0      9      9        REJECTED (full)
  pop      1      9      8        got 1
  ...
  pop      4      9      5        got 4
  push     4      0      6        ok (wrapped)
  push     4      1      7        ok (wrapped)
  push     4      2      8        ok (wrapped)
  push     4      3      9        ok (wrapped)
  drain: 5 6 7 8 9 10 11 12 13
```

The moment `rear` goes from 9 to 0 is the wrap, and `% N` pulls it back. The queue's actual contents are `5 6 7 8 9 10 11 12 13` — the first four out were 1 to 4, the four new ones 10 to 13 attach at the tail, and the order is intact.

## That `+ N` is not decoration

`Q_Length` is:

```c
int Q_Length(Queue *Q) { return (Q->rear - Q->front + N) % N; }
```

I first wrote `(rear - front) % N`, which looks cleaner. It fails in exactly one situation: `rear` has already wrapped past the front. With front=8 and rear=1, the difference is negative.

C's `%` does not do mathematical modulo on negatives; it keeps the sign:

```
  (-3) % 10        = -3
  (-3 + 10) % 10   = 7
  front=8 rear=1: (r-f)%N = -7   (r-f+N)%N = 3
```

So the length comes back as -7. Use that as a loop bound, a `memcpy` length or a `for` count and it is a disaster. Adding `+ N` is enough, because `rear - front` bottoms out at `-(N-1)`, and adding N always brings it back positive.

![Xcode: both definitions side by side — the broken full check above, the sacrifice-one-slot version below](/images/c-ds/circular-queue/01-xcode-queue.png)

This off-by-one species of trap is everywhere in data structures — array indices, list sentinels, and the endless argument over whether KMP's next array starts at 0 or 1, which we will run into again shortly.

## Next

4.2, pattern matching in strings. The brute-force algorithm has little to say for itself, so I will focus on why it is slow: build a deliberately nasty string and print the number of times the pointers fall back.

---

**Reproducing it**: [queue.c](/c-ds/circular-queue/queue.c), `clang -std=c99 -Wall -Wextra`, zero warnings.
