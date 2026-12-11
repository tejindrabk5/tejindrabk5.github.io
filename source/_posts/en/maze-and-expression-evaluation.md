---
title: "3.2.4–3.2.5 Two stack applications: a maze solved in 15 backtracking steps, and why 3+4*2 is 11"
date: 2026-12-12 06:20:00
tags: [C, data structures, stack, maze, expression evaluation, textbook]
categories: [C Data Structures]
---

Section 3.2 packs in five examples: base conversion, bracket matching, line editing, mazes, and expression evaluation. The first three are short (bracket matching got its own post; base conversion and line editing share another), so this post takes the last two. **Both of them need the stack to remember the way back.**

It is also the first place in the chapter where the stack is not storing data but storing decisions. Storing data is trivial. Storing state is where this section actually turns.

## The maze: the stack holds the path and, with it, the retreat

```
Maze (* = path, . = unvisited, x = dead end):
   # # # # # # # #
   # * * * * * x #
   # # . # # * # #
   # # . * * * # #
   # # # * # # # #
   # . . * # . . #
   # # # * * * * #
   # # # # # # # #
Path in the stack, 15 steps: (1,1)(1,2)(1,3)(1,4)(1,5)(2,5)(3,5)(3,4)(3,3)(4,3)(5,3)(6,3)(6,4)(6,5)(6,6)
```

The `x` at `(1,6)` is a dead end: step east from `(1,5)` into `(1,6)`, find walls on all four sides, back out and mark it. **That "back out" is backtracking.** Without a stack you have no record of where to back out to.

![Source in the terminal: maze DFS alongside postfix evaluation](/images/c-ds/maze-and-expression-evaluation/01-terminal-code.png)

```c
typedef struct { int r, c, d; } Pos;       /* row, column, and which direction we are trying */
...
if (p->d > 3) { maze[p->r][p->c] = -1; top--; continue; }   /* all four directions tried: pop */
r = p->r + dir[p->d][0]; c = p->c + dir[p->d][1]; p->d++;
if (maze[r][c] == 1) { maze[r][c] = 2; st[++top] = (Pos){r, c, 0}; }
```

**The `d` field is the whole trick.** The stack does not just hold positions visited; it holds how many directions have been tried at each one. On the way back you must not restart from direction zero, or you bounce between two cells forever.

This is the difference between maze search and ordinary DFS, and where most people get it wrong. Plain DFS only needs a `visited` array because its goal is "visit every node" and revisiting is harmless. A maze needs a path, which means knowing which step led to which — and that information can only live in the stack.

Direction order is east, south, west, north (`{0,1},{1,0},{0,-1},{-1,0}`), which is why the path runs east to the wall first, then south.

**The 15 is worth a look.** The Manhattan distance from `(1,1)` to `(6,6)` is 5+5 = 10; the actual path is 15. The extra five are detours around the vertical wall at column 3 and the horizontal wall at row 5. **Shortest path and "the first path DFS finds" are different things.** DFS guarantees a path, never the shortest one; for shortest you switch to BFS, which is 7.3 graph traversal territory.

## Expression evaluation: two stacks, operator precedence

```
  3+4*2        = 11
  (3+4)*2      = 14
  10-2*3+1     = 5
  100/7        = 14
```

`3+4*2 = 11` rather than 14 comes down to one rule:

```c
while (ot >= 0 && op[ot] != '(' && prec(op[ot]) >= prec(s[i])) apply();
op[++ot] = s[i];
```

When `*` arrives the top of the operator stack is `+`, and `prec('+') = 1 < prec('*') = 2`, so **nothing is popped** and `*` is pushed. Hence `4*2` first, then `3+8`.

When `+` arrives and the top is also `+`, `1 >= 1`, so it **pops and evaluates first**. That is how `10-2*3+1` becomes `2*3=6`, then `10-6=4`, then `4+1=5`.

**The `>=` is what makes operators left-associative.** Change it to `>` and `10-2-3` evaluates as `10-(2-3) = 11`. That equals sign is the one character in the whole program that compiles, runs, and is wrong only on specific inputs — subtraction and division expose it, addition and multiplication never will.

`100/7 = 14` is integer truncation, not a bug: the stack holds `int`. Exact division means `double`, which means `prec()` and `apply()` change types too. Keeping `int` in teaching code makes the truncation visible in the output instead of hiding it.

![Running it: maze path length and expression results](/images/c-ds/maze-and-expression-evaluation/02-terminal-run.png)

## The two examples depend on each other

The maze and expression evaluation share a section for a reason. **When evaluation meets a closing bracket, it pops until it finds the opening one:**

```c
while (op[ot] != '(') apply();
ot--;                       /* drop the opening bracket */
```

If the brackets do not match — `(3+4*2` missing a closer, or `3+4)*2` with an extra one — that `while` runs past the bottom of the stack and `op[-1]` is an out-of-bounds read. **Real code has to check bracket balance first, and that check is example 3.2.2.**

So the three examples form a chain: bracket matching, then expression evaluation. (Base conversion and line editing are side branches.) **Deciding what "unbalanced input" does before writing the evaluator beats bolting on an `if` afterwards.**

## What I took away

**1. Stacks suit problems that must remember the way back.** Mazes, expressions, bracket matching, undo, browser history — all of them are "handle the most recent unfinished thing first". The test is simple: **does the problem involve retreating or nesting?** If yes, use a stack.

**2. The maze's `d` field could be replaced by a `visited` array plus retrying all four directions.** That is shorter code, but it retries directions already known to fail, up to 4× the work. **Trading state for time is the general optimisation in this family of searches.**

**3. Expression evaluation uses two stacks but could compress to one.** Storing numbers and operators in a single stack and popping two numbers when an operator arrives saves a stack, but the element type becomes a union and readability collapses. The textbook's two stacks are right; the teaching value outweighs the saved space.

**4. Infix to postfix is the same algorithm.** Take the operator-stack logic above and change "evaluate as you pop" to "print as you pop" and you have postfix output. **Most people think these are two algorithms; they are one algorithm used two ways.**

**5. Boundary case: a closing bracket means "pop to the opening bracket".** With unbalanced input, `ot--` skips past the stack bottom and `op[-1]` goes out of bounds. Real code checks bracket balance first — example 3.2.2. **These examples sit together because one depends on the other.**

**6. The crash point: the maze border must be wall.** My first version made the outer ring walkable, so DFS ran off the array and wrote to `maze[-1][...]`; `zsh` reported 138 (SIGBUS). **Any search that terminates on a border value needs that border set to impassable first.**

## Where this departs from the textbook

- The textbook's 3.2.4 `maze` uses the opposite 0/1 convention; I settled on 0 for wall and 1 for open purely so the `printf` character choice stays simple
- The textbook's `NextPos` returns the next coordinate; I store the direction index directly in the stack element
- The textbook's 3.2.5 keeps separate `OperandType` and `OperatorType` stacks; mine handles multi-digit positive integers and the four operations, with no decimals and no unary minus
- The textbook uses a two-dimensional precedence table; I hard-code priorities in `prec()`
