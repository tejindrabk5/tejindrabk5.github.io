---
title: "1.3 Abstract data types: swap the representation, the caller never notices"
date: 2026-12-10 06:40:00
tags: [C, data structures, ADT, textbook]
categories: [C Data Structures]
---

The textbook writes ADTs in a class-Pascal pseudo-syntax: `ADT Complex { data objects: ... basic operations: ... }`. It reads like documentation, not like something that compiles. And C has no classes, so how does this section land on disk?

My approach: build the same complex-number type twice, identical interface, one backed by `double` and one by `long` scaled a thousandfold. Then see whether the caller has to change.

## Fix the interface first

```c
typedef struct Complex *Cx;   /* opaque handle: callers cannot reach the members */

Cx   cx_new(double re, double im);
Cx   cx_add(Cx a, Cx b);
void cx_print(Cx z);
```

`struct Complex` appears in the header as a name only, with no members. Writing `z->re` in the caller does not compile — deliberately. What the textbook calls hidden representation is, in C, this single forward declaration.

`main` has three meaningful lines:

```c
Cx a = cx_new(1.5, -2.25), b = cx_new(-0.5, 4.0), c = cx_add(a, b);
```

## Swap the internal representation

Version two is compiled with `-DSCALED`: `struct Complex` goes from two `double`s to two `long`s, with values stored thousandfold.

```c
struct Complex { long re, im; };
static long sc(double x) { return (long)(x * 1000.0 + (x >= 0 ? 0.5 : -0.5)); }
```

Build both:

```
% clang -std=c99 -Wall -Wextra -o adt adt.c && ./adt
a = (1.500, -2.250i)
b = (-0.500, 4.000i)
a+b = (1.000, 1.750i)
representation: double

% clang -std=c99 -Wall -Wextra -DSCALED -o adt_scaled adt.c && ./adt_scaled
a = (1.500, -2.250i)
b = (-0.500, 4.000i)
a+b = (1.000, 1.750i)
representation: long fixed point, scaled x1000
```

`main` did not change a single character and the output is identical. That is what an abstract data type buys: **changing the representation does not change the interface.**

![Terminal: cat -n over the source, both versions behind #ifdef](/images/c-ds/abstract-data-type/01-terminal-code.png)

![Terminal: the same main, two representations, byte-identical output](/images/c-ds/abstract-data-type/02-terminal-run.png)

## The traps in the fixed-point version

The fixed-point build looks tidy and hides two problems, both of which I hit while writing it.

**One: rounding direction.** My first version was `(long)(x * 1000.0)`, which truncates rather than rounds. `-2.25 * 1000 = -2250` divides exactly, so nothing showed; feed it `-2.2505` and it truncates to `-2250`, with the error biased toward zero. Adding 0.5 (subtracting 0.5 for negatives) is the correct form.

**Two: `static pool[16]`.** Both versions allocate from a 16-element static pool with `n++ % 16` inside `cx_new`. During testing I created 20 complexes and then printed the first five:

```
created 20, printing the first 5:
keep[0] = (16.000, -16.000i)
keep[1] = (17.000, -17.000i)
keep[2] = (18.000, -18.000i)
keep[3] = (19.000, -19.000i)
keep[4] = (4.000, -4.000i)
keep[0] and keep[16] are the same memory: 1
```

The first four were overwritten by calls 17 through 20, and pointer comparison confirms they are literally the same address. No crash, no warning, the numbers just quietly became someone else's.

That pool is my shortcut, not the textbook's. In a real project this is `malloc`, with `free` added. The textbook's linked lists in 2.3 use `malloc` precisely because a static pool breaks the moment you need to grow.

## The order I write in now

This section fixes an order: pin the interface, then choose the representation, then write the implementation. It sounds slow and saves time — once the interface is fixed, swapping the representation is one `.c` file and `main` never moves.

Every chapter afterwards follows that order: declare the struct (or handle) and operations, write the implementation, then a minimal `main` that runs. The difference later is failure handling, returning `Status` instead of a handle. Section 1.3 drops error codes because no failure path exists to test.

When I wrote this I did not yet see where the order would pay off. It was 2.2, sequential lists: the interface stayed, the fixed-size array became a `malloc`'d dynamic array, and the caller changed nothing.

## Notes

**1. An ADT is three parts: definition (what it does), representation (what stores it), implementation (how it does it).** The textbook splits them for a reason — **it forces you to say what the caller can see before you write a line of code.**

**2. C has no classes, but an opaque handle gets you the same abstraction.** `typedef struct cx *CX;` hides the struct body in the `.c`, and the header exposes only a pointer and functions. **Callers cannot even compute `sizeof`, so they cannot depend on the layout** — the closest thing C has to private fields.

**3. Swapping an implementation without touching the interface is the only honest test of abstraction.** Float to fixed point, `main` unchanged. **If a new implementation forces the caller to change, the interface leaked an internal detail** — a returned internal pointer, or a parameter carrying implementation-specific structures.

**4. Fixed point is not "floating point for the poor", it is a different trade.** Fixed point has no precision loss but a fixed range; floating point has a wide range with rounding error. **Embedded work on money or coordinates often chooses fixed point because reproducibility beats range.**

**5. The header is a contract; editing it is amending the contract.** Add a parameter or change a return type and every caller must follow. **So keep headers narrow**: return `int` rather than a struct, pass by value rather than by pointer.

**6. Abstraction costs, so don't build an ADT around three functions.** One-off scripts and single-site helpers should just be written. **An ADT earns its keep when there are two or more callers, or when the implementation might change.**

## Where this departs from the textbook

- The textbook's ADT operations return `Status` (`OK`/`ERROR`); `cx_new` returns a handle directly, because there is no failure branch to report.
- The textbook's complex-number example stops at the definition in 1.3; `adt.c` is the implementation I wrote against it.
- The second version (fixed point) is mine, added solely to demonstrate that a different representation leaves the interface untouched.
