---
title: "Bracket matching: the brackets pair up, and the program still says no"
date: 2026-10-30 21:10:00
tags: [C, data structures, stack, bracket matching]
categories: [C Data Structures]
---

Bracket matching is the first example in every textbook that teaches stacks. It is simple enough to skim past as a demo problem.

I was not satisfied with that, so I wrote a version without a stack first: count the brackets, `(` adds one, `)` subtracts one, going negative means too many closing brackets, ending at zero means valid.

It got `()`, `(()` and `)(` right. Then I ran `([)]` through it — legal, it said.

## The two versions side by side

![Xcode: the counting version above, the stack version below](/images/c-ds/stack-bracket-matching/01-xcode-bracket.png)

The counting version has a single `left` variable. It remembers how many brackets were opened, but not which kind, or in what order. So `([)]` looks like two opening brackets and two closing ones, balanced.

The stack version pushes every opening bracket and, on a closing one, pops the top and compares the type. In `([)]` the top is `[` when the `)` arrives, the types disagree, and the input is rejected immediately.

![Terminal: six cases, plus a deep-nesting case I added later](/images/c-ds/stack-bracket-matching/02-terminal-run.png)

```
输入     | 数括号 | 用栈
()       | 合法   | 合法
([)]     | 合法   | 不合法
([]{})   | 合法   | 合法
(()      | 不合法 | 不合法
)(       | 不合法 | 不合法
(空)     | 合法   | 合法
```

Exactly one of those six rows disagrees, and it is the only input that separates "the counts balance" from "the structure nests".

## Three checks, and dropping any one leaks

The stack version is about ten lines, and three separate things can fail:

```c
if (!Pop(&S, &top)) return 0;      /* 1. a closing bracket with an empty stack */
if ((c == ')' && top != '(') ||    /* 2. wrong type on top */
    (c == ']' && top != '[') ||
    (c == '}' && top != '{')) return 0;
...
return StackEmpty(&S);             /* 3. opening brackets left at the end */
```

The first check is `)(`: a closing bracket as the very first character, with nothing on the stack.

The second is `([)]`.

The third is `(()`: everything matches until the input ends and one bracket is still sitting on the stack. That is the line my first version omitted — I just `return 1` at the end, so every input with too many opening brackets was declared valid. This is the most common failure of the three in practice: one missing closing bracket sends someone hunting for half an hour.

## The stack itself

The textbook's array stack has `top` pointing at the top element, with `-1` for empty. I changed it so `top` points at the next free slot, with `0` for empty:

```c
int Push(SqStack *S, char e) {
    if (S->top >= MAXSIZE) return 0;
    S->data[S->top++] = e;
    return 1;
}
int Pop(SqStack *S, char *e) {
    if (S->top == 0) return 0;
    *e = S->data[--S->top];
    return 1;
}
```

Both conventions are fine, only the boundary arithmetic differs. But the position of `++` cannot be mixed up: `Push` stores then increments, `Pop` decrements then reads. Swap them and the errors are perfectly symmetric — one overwrites the element below, the other pops a slot nothing was ever written to.

## Then I added 40 levels of nesting, and it fell over

The last line of that screenshot is a case I added afterwards:

```
40 层嵌套: 数括号 合法，用栈 不合法
```

The input is forty `(` followed by forty `)`. Unambiguously valid. The stack version says it is not, for a stupid reason: `MAXSIZE` is 32, so the 33rd opening bracket cannot be pushed, and I never checked what `Push` returned.

```c
Push(&S, c);          /* returns 0 when full; the return value was thrown away */
```

Once the stack is full, the remaining eight opening brackets vanish silently, and of course the pops do not line up. No error, no warning, one wrong answer.

The textbook does not hit this because its stack is allocated with `malloc` and cannot fill up. I swapped in a fixed array to save a few lines, and imported a boundary condition along with it.

Two ways out: check `Push`'s return value and bail out when full, or do what the textbook does and grow with `realloc`. The first is simpler; the second is the real sequential stack. I took the first, which means inputs deeper than 32 are rejected outright instead of quietly computed wrong.

## Why this problem deserves a pause

The textbook spends half a page on it, landing on "last in, first out". What actually stopped me is that **the same problem can be solved without a stack, and the stackless version looks simpler**.

For a single kind of bracket, a counter is faster and easier to read. The stack only becomes necessary when there are several kinds and nesting order matters — in other words, it was never solving "count them", it was solving "remember the most recent context".

Once that clicks, expression evaluation follows naturally: the operator stack is also remembering "the most recent operators not yet applied", exactly the same shape, only comparing precedence instead of bracket type.

## Next

3.3 is stacks and recursion, with the Towers of Hanoi as practice. One thing I want to test: run the recursive version and an explicit-stack rewrite for the same n, and see whether the textbook's claim that "the system stack and a user stack are the same thing" actually holds.

---

**Reproducing it**: [bracket.c](/c-ds/stack-bracket-matching/bracket.c), zero warnings. Change `MAXSIZE` to 64 and run again — that last row flips back to "valid", which is the proof of the bug.
