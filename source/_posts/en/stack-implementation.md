---
title: "3.1 Stacks: growing the array, and the two lines that recompute top"
date: 2026-12-12 06:00:00
tags: [C, data structures, stack, textbook]
categories: [C Data Structures]
---

Section 3.1 covers the stack ADT and both implementations in one go: the array stack (`base`/`top`/`stacksize`) and the linked stack (push and pop at the head only). The code is short enough to memorise, but it contains a trap every textbook mentions and almost nobody actually triggers.

When the array stack fills up it calls `realloc`, and after `realloc` the `base` pointer moves — **`top` has to be recomputed**. I read that sentence three times, decided it was obvious, then omitted the line myself and watched `pop` return garbage.

## The three-part array stack

```c
typedef struct { int *base, *top; int stacksize; } SqStack;
```

Empty is `S->top == S->base`, full is `S->top - S->base >= S->stacksize`, size is `S->top - S->base`. All three are the same sentence: the number of elements is `top` minus `base`.

The benefit is that there is no separate `count` field. Any of the three members can be derived from the other two, so "someone forgot to keep `count` in sync" cannot happen. The cost is that `top` is not directly indexable — every read pays a subtraction.

## The two lines that grow the array

```c
int *p = realloc(S->base, (S->stacksize + STACKINCREMENT) * sizeof(int));
if (!p) return 0;
S->base = p; S->top = S->base + S->stacksize; S->stacksize += STACKINCREMENT;
```

The third line on that last row is the point. `realloc` may move the whole block elsewhere, so the old `base` is dead; and `top` holds an **absolute address**, which after the move points at something meaningless in the new region.

My first version omitted `S->top = S->base + S->stacksize`. Zero compiler warnings, and `push` "worked" — `*S->top++ = e` simply writes to a wild address, and a small test never segfaults. The damage only shows up at `pop`, where `*--S->top` hands back garbage.

The second failure mode is sneakier: writing the two lines in the wrong order.

```c
S->top = S->base + S->stacksize;      /* compute top first */
S->stacksize += STACKINCREMENT;       /* then change capacity */
```

This looks harmless, but `top` was computed from the **old** `stacksize` while the actual capacity is already `stacksize + 2`, so `top` sits two slots below where it belongs. The stack then reports fewer elements than it holds: push four, size says two, and `push` keeps writing. Still no warning.

The right order uses the old `stacksize` to place `top`, then bumps the capacity. Say it out loud while typing — "place with the old value, then change the capacity" — and it stops going wrong.

## Running it

Initial capacity 4, increment 2, push ten values:

```
  push  1  sq=1 ls=1  array stacksize=4 len=1
  push  4  sq=1 ls=1  array stacksize=4 len=4
  push  5  sq=1 ls=1  array stacksize=6 len=5
  push  7  sq=1 ls=1  array stacksize=8 len=7
  push  9  sq=1 ls=1  array stacksize=10 len=9
  push 10  sq=1 ls=1  array stacksize=10 len=10

popping everything:
  seq: 10 9 8 7 6 5 4 3 2 1
  link: 10 9 8 7 6 5 4 3 2 1
```

`sq=1 ls=1` is a running check that the two stacks agree after each step. They push the same values in the same order, so they must pop identically. **That column exists so a divergence shows up on the step where it happens**, instead of forcing you to diff two long output lines at the end.

Same pop order, same interface. The difference is growth: the array stack pushed ten values, grew three times, and moved memory three times; the linked stack did ten `malloc`s and ten `free`s.

![Source in the terminal: realloc in the array stack, malloc in the linked one](/images/c-ds/stack-implementation/01-terminal-code.png)

![Running both stacks through ten pushes and a full drain](/images/c-ds/stack-implementation/02-terminal-run.png)

## Two things the textbook leaves out

**First, what happens when `realloc` fails.** The textbook writes `if (!S.base) exit(OVERFLOW)` and quits. Mine returns 0 and lets the caller decide. The difference: after `exit` it no longer matters whether the old block leaked; after a 0 return the stack is still usable — the contents are intact, only this one push failed, so the caller can report, retry later, or take another path.

**Second, an empty `pop` returning 0 is ambiguous.** Returning 0 means failure here, but if the stack genuinely contains 0 the caller cannot tell. That is exactly why the textbook uses `Status` plus an out-parameter `e`: success and value travel separately. C has no references, so you need a pointer:

```c
int pop(SqStack *S, int *e) {          /* 0 = failure, 1 = success, value into *e */
    if (S->top == S->base) return 0;
    *e = *--S->top;
    return 1;
}
```

Verbose, but "did it work" and "what came out" are fully separated, forever unambiguous. **Any function whose return value has to encode both status and data should have two exits.** That is not style, it is correctness.

## Why a linked stack can skip the head node

Section 3.1.2 gives both the headed and unheaded versions. A linked stack gets away without a head node because **a stack only operates at one end**: insert and delete both happen at the front, never "insert in the middle" or "delete at the tail". A singly linked list needs a head node precisely because it has operations like `insert(pos)` that would otherwise special-case the first position.

```c
int ls_pop(LinkStack *S, int *e) {
    Node *p = S->top;
    if (!p) return 0;
    *e = p->data;                      /* read first */
    S->top = p->next;
    free(p);                           /* then free */
    return 1;
}
```

The order matters: reading `p->data` after `free(p)` is a use-after-free. In single-threaded code it often "looks fine" because the memory has not been reused yet and the value is still sitting there — until the allocator changes strategy and it crashes.

## What I took away

**1. Recompute `top` after `realloc`.** `top` holds an absolute address and `realloc` may relocate the block. **Place `S->top = S->base + S->stacksize` with the old capacity, then increment `stacksize`** — reverse the two and `top` lands two slots off, silently.

**2. Bugs like this are invisible in small tests.** With the line missing, `push` wrote to a wild address and "succeeded" because nothing segfaulted; the garbage only appeared on `pop`. **A stack writes now and reads later, so the error surfaces late.** Test the path "fill → grow → drain everything".

**3. `pop` returning 0 for failure collides with a real 0 on the stack.** This is the classic C case of one return value carrying two meanings. **The textbook separates status and value with `Status` plus a reference parameter**; in C you use an `int *e` out-parameter and return `OK/ERROR`.

**4. Array stack versus linked stack is not about pop order, it is about growth cost.** Ten pushes: three reallocations and three memory moves versus ten `malloc`s and ten `free`s. **One is "expensive occasionally", the other is "slightly expensive every time"** — which is why embedded code prefers the array stack (no fragmentation) while linked structures suit unpredictable sizes.

**5. A failed `realloc` leaves the old block alive.** The textbook's `exit(OVERFLOW)` gives up; returning 0 lets the caller decide, keeps the data, and allows a retry. **"Fail and quit" is a teaching simplification; production code usually degrades and retries.**

**6. `top - base` is the entire state of the stack.** Empty, full, length — three functions, one sentence. **That is not a coincidence, it falls out of expressing a count as a pointer difference.** Whenever a difference can express it, do not also maintain a `count`.

## Where this departs from the textbook

- `STACK_INIT_SIZE` is 100 and `STACKINCREMENT` is 10 in the textbook; mine are 4 and 2 so growth is visible immediately
- My linked stack has no head node (the textbook's 3.1.2 offers that version too), and `ls_pop` reads before it frees
- Both stacks run in one `main` so the output can be compared side by side; the textbook keeps them as separate examples
- The per-step checksum column is mine; the textbook has nothing like it, and it is what catches a divergence at the step it happens
