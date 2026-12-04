---
title: "Stacks and recursion: every step count correct, every move wrong"
date: 2026-11-02 20:40:00
tags: [C, data structures, stack, recursion, hanoi]
categories: [C Data Structures]
---

This section wants to make one point: recursion is not magic, the system is maintaining a stack for you. Rewrite the same process with a stack of your own and the two are equivalent.

I wrote both versions that way, then did the laziest possible reconciliation: run n from 1 to 12 and compare the number of moves.

Twelve out of twelve matched, all equal to `2^n-1`.

At that point I assumed the work was done.

## I reconciled the wrong thing

At `n=3` I printed the full sequence from both versions:

![Terminal: recursion, the wrong stack version, the fixed one, plus a step-count check and timings](/images/c-ds/stack-recursion-hanoi/02-terminal-run.png)

```
递归版:   A->C A->B C->B A->C B->A B->C A->C
我的栈版: A->C A->C B->C A->C B->C B->C A->C
```

They diverge at the second move. Recursion moves the disk from A to B to free up C; my version moved A->C again.

Both take seven steps, both "finish the job", and the routes have nothing to do with each other. The step count carries almost no information here — the count for Hanoi is fixed, so any implementation that keeps shoving disks around without getting stuck will hit `2^n-1` eventually.

The sequence is what should have been compared.

## Where it went wrong

![Xcode: the recursive version beside the hand-rolled stack version; the swap_field line is the original bug](/images/c-ds/stack-recursion-hanoi/01-xcode-hanoi.png)

Recursion reads:

```c
hanoi_rec(n - 1, from, to, via);   /* move n-1 disks onto via first */
Step(from, to);                    /* then move the largest onto to */
hanoi_rec(n - 1, via, from, to);   /* finally move n-1 from via onto to */
```

Rewriting it with a stack, the first subtask has to be pushed with `(n-1, from, to, via)`. I pushed `(n-1, from, via, to)` — `via` and `to` swapped.

That mistake is essentially unwritable in the recursive form, because the parameters have names and both the compiler and your eye catch it. Once it becomes a `Frame` struct, all four fields are `char`, and what the compiler sees is four character constants. Pass them in the wrong order and it has nothing to say.

I left a `swap_field` switch in `hanoi_iter`; passing 1 reproduces that first version. With it at 0:

```
改对后：整串一致
```

## The hand-rolled stack is exactly twice as slow

Printing off, n=22 (4,194,303 moves), timing only:

```
递归        0.007 秒
自己开栈    0.014 秒
```

I had assumed it would be the other way round — the textbook keeps hinting that recursion pays a function-call overhead.

The reason it is slower is not that "a stack is slow". It is that each level in my version does far more than a call: push a four-field Frame, check the stage, pop it, check again. `call`/`ret` are single instructions, and the return address and arguments are already in registers and the return-stack buffer.

The real risk with recursion is not speed either, it is the bounded stack. The default thread stack is 8MB, and a function with tiny frames like Hanoi can go tens of thousands deep; put a large array in the frame and a few thousand levels will blow it. That is when you need an explicit stack — in order to **put the stack on the heap where you control the size**, not to go faster.

## What this section is really about

The textbook puts stacks and recursion together, which makes it easy to assume the point is "how to turn recursion into a stack" (and interview questions certainly love that).

What I took away from running it is something else: **to verify an implementation, pick the dimension it is most likely to get wrong.**

Step count is the most useless dimension available — it is fixed by the problem, not by the implementation. The sequence exposed the difference, and the difference was in the second move. Had I stopped at "all twelve match", this post would have been a false demonstration, complete with a line claiming it had been verified.

## Next

3.4 queues. For the circular queue's "leave one slot empty to tell full from empty" convention, I want to write the counter-example: what happens if you take the intuitive route and let `front == rear` mean both empty and full.

---

**Reproducing it**: [hanoi.c](/c-ds/stack-recursion-hanoi/hanoi.c), zero warnings at `-O2`. Pass 1 as the last argument of `hanoi_iter` to see the original wrong sequence.
