---
title: "5.4 Generalised lists: ((a,b),c,(d,(e))) has length 3, depth 3 and 8 nodes"
date: 2026-12-14 06:40:00
tags: [C, data structures, generalised list, recursion, textbook]
categories: [C Data Structures]
---

The generalised list is the only data type in this book whose **structure is itself recursive**: a list can be empty, it can be an atom, or it can be a list containing lists.

The textbook definition is one sentence: `LS = (a1, a2, ..., an)`, where each `ai` is either an atom or a sublist. The difficulty shows up the moment you write code, because "length" and "depth" sound like they describe the same thing and in fact describe two different things.

```
原表 L = ((a,b),c,(d,(e)))
  长度 len(L)   = 3（最外层元素个数）
  深度 depth(L) = 3（括号最多套几层）
  原子个数      = 5
```

![Source in the terminal: length, depth and CopyGList for a generalised list](/images/c-ds/generalized-lists/01-terminal-code.png)

## Length and depth are not the same measurement

The outermost level of `((a,b),c,(d,(e)))` holds three elements: `(a,b)`, `c`, `(d,(e))`. So **length 3** — length counts comma-separated items at the top level and does not care what is inside them.

Depth counts how many parentheses nest: outer level 1, `(a,b)` level 2, the `(e)` inside `(d,(e))` level 3. So **depth 3**.

**The classic mistake is `(a,b)`, a sublist containing only atoms — its depth is 2, not 1**, because the outer parentheses already used up one level. By the same definition, the empty list `()` has depth 1, not 0.

```c
static int depth(GList l) {
    int max = 1, d;
    for (; l; l = l->tp) {
        if (l->tag == LIST) { d = depth(l->v.hp) + 1; if (d > max) max = d; }
    }
    return max;
}
```

The `max = 1` initial value is exactly "the empty list has depth 1". **Write `max = 0` out of mathematical habit and the empty list returns 0, a list of pure atoms returns 0, and every depth is off by one.** Initial values that encode definitions will silently shift everything — **which is why a recursive function's base value comes from the definition, not from intuition.**

## Storage: a tag, a union, two pointers

```c
typedef struct GLNode {
    Tag tag;
    union { char atom; struct GLNode *hp; } v;   /* hp 指向子表 */
    struct GLNode *tp;                           /* tp 指向同层下一个 */
} GLNode, *GList;
```

This is the **head-tail linked representation**: `hp` descends into a sublist, `tp` walks to the next sibling. Two orthogonal pointer directions — which makes a generalised list a first-child next-sibling binary tree in memory. **The generalised list in 5.4 and the tree in 6.4 are the same shape.**

`tag` cannot be omitted. `atom` and `hp` share storage inside the union, so **without `tag` there is no way to know whether the bytes are a character or a pointer**: read as a character, a pointer is truncated to one byte; read as a pointer, a character becomes a wild address. **This is the archetypal undefined behaviour in C, and it usually stays silent until the dereference — hundreds of lines away from the actual mistake.**

The textbook also presents an "extended linear" variant with three fields per node, where atoms get their own node. **The only difference is whether an atom occupies a node of its own**: head-tail saves nodes, extended linear makes traversal uniform. I use head-tail, because the savings are real.

While here, count the eight nodes — almost nobody does:

| Part | Nodes |
|---|---|
| Outer `((a,b), c, (d,(e)))` | 3 (sublist, atom c, sublist) |
| `(a,b)` | 2 (a, b) |
| `(d,(e))` | 2 (d, sublist) |
| `(e)` | 1 (e) |
| Total | **8** |

## Copying: no copy means sharing, and sharing means aliasing

```c
static GList copy(GList l) {
    for (; l; l = l->tp) {
        n = malloc(sizeof(GLNode));
        n->tag = l->tag; n->tp = NULL;
        if (l->tag == ATOM) n->v.atom = l->v.atom;
        else n->v.hp = copy(l->v.hp);      /* 子表递归复制 */
        ...
    }
}
```

Verified:

```
把 C 的第一个原子改成 z 后：
  L = ((a,b),c,(d,(e)))
  C = ((z,b),c,(d,(e)))
```

Changing `C` leaves `L` untouched, so this is a deep copy. **Write `n->v.hp = l->v.hp` instead — sharing the sublist — and changing `C`'s `a` also changes `L`'s**, because both lists now have `hp` pointing at the same sublist.

This is **the most common bug in copying recursive structures**, and it applies identically to trees, graphs, generalised lists and JSON objects. It is especially hard to find because right after the copy the two structures look independent; the aliasing only surfaces when you modify one and later read the other. **By then you are almost certainly blaming some unrelated piece of logic.**

The test is mechanical: every `malloc` in `copy` corresponds to one node in the source. **If a single `malloc` is supposed to duplicate a subtree, it must recurse.** A pointer assignment is sharing.

![Running it: length, depth, and the two structures compared after a deep copy](/images/c-ds/generalized-lists/02-terminal-run.png)

## Parsing: the cursor has to be global

```c
static const char *s;
static GList parse_list(void) {
    GList head = NULL, tail = NULL, node;
    s++;                                            /* 跳过 '(' */
    if (*s == ')') { s++; return NULL; }             /* 空表 */
    for (;;) {
        node = parse();
        if (!head) head = tail = node; else { tail->tp = node; tail = node; }
        if (*s == ',') { s++; continue; }
        if (*s == ')') { s++; break; }
    }
    return head;
}
```

`s` is a global cursor marching over the input, and `parse` and `parse_list` call each other.

**Why can it not be a local pointer?** Because after a recursive call returns, the enclosing level must know where the inner level stopped. Pass `char *p` by value, let the inner level advance it ten times, and the outer level still holds the original position — **so the outer level re-parses the `)` and `,` it already consumed, which means infinite recursion or a shifted structure.** Either a global cursor (as here), a `char **`, or a parser context struct threaded through every call. **Every recursive-descent parser needs this, whether it parses JSON, arithmetic expressions or a config language.**

The limitations deserve stating: no spaces (`( a , b )` breaks), and no nested empty list `(())` — the inner `()` returns `NULL`, and the enclosing level treats it as an empty sublist, which happens to work or happens not to. **The textbook's `CreateGList` is equally strict, because it assumes canonical input, and real input never is.**

## What I took away

**1. A generalised list is a special case of a tree, and also Lisp's s-expression.** `(a (b c) d)` is a list in Lisp; `car` takes the head, `cdr` the tail. **After this section, Lisp's core data structure is fully understood** — only macros and evaluation rules remain.

**2. `tag` plus `union` is how C expresses polymorphism.** The same pattern recurs in JSON parsers (number, string, array, object), compiler ASTs (expression, statement, declaration), protocol parsers (fixed, variable, TLV). **Recognise it: an `enum` for the kind, a `union` for the payload, a switch outside.**

**3. Decide what "empty" returns before writing a recursive function.** `len(NULL) = 0`, `depth(NULL) = 1`, `atoms(NULL) = 0` — three different answers, **because they follow from the definitions rather than from intuition.** Reading the definition first is cheaper than debugging afterwards.

**4. `Head` and `Tail` are enough to decompose any substructure.** `Head(L)` gives the first element (possibly a sublist), `Tail(L)` gives the rest (always a list). With recursion those two implement every traversal — **and they are the prototype of `car`/`cdr`, which is the core functional-design idea: express all structure through two primitives.**

**5. Recursive descent needs a global cursor or a double pointer.** A local pointer loses position on return, and that is the canonical failure of this parser shape. **The trap is language-independent; write the same parser in Python and it bites identically.**

**6. The test for a deep copy: one `malloc` per node.** One allocation per node, recurring on every substructure. **A pointer assignment is sharing, sharing is aliasing, and aliasing bugs always explode somewhere else.**

## Where this departs from the textbook

- Section 5.5 uses the head-tail representation; so do I, but `atom` is hard-wired to `char` (the textbook uses `AtomType`, which can hold anything)
- `CreateGList` reads from a string with strict formatting; mine is equally strict, rejecting spaces and nested empty lists, and the limits are written into the comments and this post rather than left implicit
- The textbook never demonstrates "copy, then modify one node"; I added that comparison, because **running it once proves the difference between deep and shallow copying better than any explanation of pointer semantics**
- The textbook leaves length, depth and atom count as exercises; I implement and print all three, and count the eight nodes as well — **the node count is the only evidence of what the head-tail representation actually costs in memory**
