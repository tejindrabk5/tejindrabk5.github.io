---
title: "3.5 Discrete-event simulation: 20 customers, 3.5 minutes of average waiting, 81.7% counter utilisation"
date: 2026-12-13 06:40:00
tags: [C, data structures, queue, discrete-event simulation, textbook]
categories: [C Data Structures]
---

Section 3.5 closes chapter 3 and is the one part of the book that reads like an exam word problem: a bank keeps a single teller, customers arrive one after another, the teller serves them one at a time, and we want the average waiting time.

What it actually is, is **the first lesson in event-driven programming**. I wrote it as a program that really runs and prints six columns per customer — arrival, service, start, finish, wait:

```
客户  到达  服务  开始  离开  等待
   1     0     4     0     4     0
   2     4     6     4    10     0
   3     5    10    10    20     5
   4    13     8    20    28     7
   5    21     4    28    32     7
   6    28     7    32    39     4
   7    30    10    39    49     9
   8    37     6    49    55    12
   9    41     6    55    61    14
  10    43    10    61    71    18
  ...
  20   162     7   162   169     0

平均等待 3.50 分钟，最长队列 2 人，空转 31 分钟
营业时长 169 分钟，柜台利用率 81.7%
```

![Source in the terminal: event timeline plus queue plus an LCG for the random numbers](/images/c-ds/discrete-event-simulation/01-terminal-code.png)

## Exactly two kinds of event

Only two things ever happen on this timeline: **a customer arrives**, and **a customer leaves the counter**. Everything reduces to one sentence — **whichever time is earlier gets processed first.**

```c
if (qempty(&q) && i < NC && now < c[i].arrive) {
    idle += c[i].arrive - now;        /* 柜台空转，时间跳到下一位到达 */
    now = c[i].arrive;
}
while (i < NC && c[i].arrive <= now) { qpush(&q, i); ... i++; }
if (!qempty(&q) && busy_until <= now) { /* 接客，算等待，更新 busy_until */ }
now = busy_until;                      /* 直接跳到“下一位离开”的时刻 */
```

**That last line, `now = busy_until`, is the whole trick.** Without it the only option is to advance one minute at a time, which means 169 iterations to cover a 169-minute day — the vast majority of them doing absolutely nothing except incrementing `now`. Slow, and worse, unreadable. **The heart of event-driven design is: do not wait, jump straight to the next moment when something happens.**

This is also where simulation stops matching its everyday reputation. A simulation does not "update the world once per time step"; it **wakes up only at the moments the world actually changes**. Traffic flow, CPU scheduling, packet loss, inventory replenishment — identical skeleton: **an event queue, a state machine, a set of counters.**

## The first five customers, by hand

The code slides past too easily, so work the first few rows manually. There is exactly one rule: `start = max(arrive, busy_until)`, and `wait = start - arrive`.

| Customer | Arrive | Service | `busy_until` when he walks in | Start | Wait |
|---|---|---|---|---|---|
| 1 | 0 | 4 | 0 | 0 | 0 |
| 2 | 4 | 6 | 4 | 4 | 0 |
| 3 | 5 | 10 | 10 | 10 | 5 |
| 4 | 13 | 8 | 20 | 20 | 7 |
| 5 | 21 | 4 | 28 | 28 | 7 |

Customer 3 is the turning point: he shows up at minute 5, but customer 2 is busy until minute 10, so he waits five minutes. **From that row onward `busy_until` exceeds `arrive`, and the queue starts to matter.** Had every customer arrived while the counter stood empty, the queue would never hold anything and this section would have nothing to teach — **the entire difficulty of simulation comes from the instant arrivals outpace service.**

The `max(arrive, busy_until)` formula buys one more thing for free: **the start time can never precede the arrival time.** Time running backwards is the most common and most invisible bug in simulation code — the computed wait goes negative, the negatives drag the average down, and the final number looks reassuringly sensible while being complete nonsense. The `max` makes it structurally impossible.

## Reading 81.7%

The counter is open 169 minutes and idles for 31, so it is genuinely serving for `169 - 31 = 138` minutes: `138 / 169 = 81.66%`, rounded to 81.7%.

**Utilisation is the single most useful number in queueing, because it almost entirely determines the shape of waiting time.** At 50% waiting is noise. At 80% it becomes noticeable. Past 95% it stops being "a bit longer" and goes **exponential** — for a single server the average wait scales roughly with `ρ / (1 - ρ)` times the service time, which is a factor of 19 at `ρ = 0.95` and 99 at `ρ = 0.99`. **Every step toward 100% doubles the wait.**

That is why a bank opens four windows instead of making one teller four times faster. **The goal is not to lower utilisation; it is to make the waiting time controllable.** Four windows means four independent queues: one stuck customer delays his own line and nobody else's.

The parameters here are an interarrival gap of 2–14 minutes (mean 8) against a service time of 2–10 minutes (mean 6). Arrivals come slightly slower than service completes, so the queue occasionally reaches two people and never runs away — **an average wait of 3.50 minutes is exactly the "pleasantly busy" regime.**

## Overload does not slow the system down, it breaks it

My first run used an interarrival gap of 1–8 minutes (mean 4.5) with service still at 2–10 (mean 6). Result: **average wait 24 minutes, longest queue 8, utilisation 100%.**

That is not "seven times slower", it is a different regime. Service intensity `ρ = λ × S = (1/4.5) × 6 ≈ 1.33 > 1`, and **once ρ exceeds 1 the queue grows linearly with time and never catches up** — the longer the day runs, the longer the line. There is no steady state to converge to.

A sanity check with Little's law: `L = λW`, where `λ ≈ 0.222 customers/minute` and `W = wait + service ≈ 24 + 6 = 30 minutes`, gives `L ≈ 6.7`. The run reports 8 in the system (including the one being served), same order of magnitude. **Which means the accounting is not off.** That check is worth doing every time: simulation numbers most often go wrong in "who exactly am I counting", and Little's law depends only on conservation, never on implementation details.

Switching back to 2–14 stabilises it immediately. **Two parameter sets that differ only slightly produce results an order of magnitude apart** — that is queueing behaviour near the critical point, and it is why capacity planning can never be done on average load alone. You plan for headroom.

![Actually running it: average wait 3.50 minutes, utilisation 81.7%](/images/c-ds/discrete-event-simulation/02-terminal-run.png)

## A detail nobody mentions: modulo 13 is biased

The random numbers come from a hand-rolled LCG:

```c
static unsigned seed = 20261208;
static int rnd_range(int lo, int hi) {
    seed = seed * 1103515245u + 12345u;
    return lo + (int)((seed >> 16) % (unsigned)(hi - lo + 1));
}
```

Writing my own instead of calling `rand()` is about **reproducibility**, not speed. `rand()`'s sequence is implementation-defined, so the same source prints a different average wait on macOS and on Linux, and every number in this post becomes unreproducible. Fixed seed plus a known LCG gives the same output anywhere.

But `(seed >> 16) % 13` is itself biased: `2^16 = 65536` and `65536 = 13 × 5041 + 3`, so **three of the thirteen residues occur 5042 times while the other ten occur 5041 times** — a maximum deviation of about `1/5041 ≈ 0.02%`.

Two hundredths of a percent cannot move a 3.5-minute average, **but the pattern is worth remembering: any modulus whose divisor is not a power of two is biased.** A rigorous simulator rejects the tail (draw again if you land past the largest multiple), at the cost of occasionally drawing twice. **The moment the same shortcut is used for Monte Carlo sampling, A/B bucketing, or random assignment, that bias stops being "doesn't matter" and starts being "the metric is not trustworthy".**

## What I took away

**1. Write your own random number generator.** Not for performance — for **reproducibility**. `rand()` changes with the compiler, and blog posts, benchmarks and regression tests all require "same seed, same numbers". An LCG is two lines.

**2. A queue means waiting; a stack means going back.** A bank is first-come-first-served, so it must be FIFO. Change the rule to "last arrival served first" and it becomes a stack. **Choosing a data structure is choosing a business rule, not choosing a performance profile.** That sentence carries far more weight in production than in coursework.

**3. The event table can be a linked list, or it can be two integers.** The textbook keeps an ordered list because a general event-driven system has hundreds of pending events. Here there are only "the next arrival" and "the current departure", so two integers suffice. **When there are two events, do not bolt on a linked list just to look like the textbook** — it turns thirty lines of logic into eighty and drags `malloc` in with it.

**4. Simulation output must check itself.** I deliberately print redundant columns: `start = arrive + wait`, `finish = start + service`. Every row can be verified by eye. **The typical simulation bug is "plausible number, wrong definition", and an invariant (here, the arithmetic between three columns) catches it far more reliably than a breakpoint.**

**5. This section is the prototype for every simulation you will ever write.** Once you have it, SimPy, AnyLogic, even a game engine's tick loop all read the same way: **a time-ordered event queue, a state, a bag of counters.** The rest is syntax.

**6. Tuning parameters matters more than the algorithm.** One program, one changed interval, and the answer goes from 3.5 minutes to 24. **The algorithm sets the ceiling; the parameters decide where you land.** When sizing a system, compute ρ before discussing optimisation.

## Where this departs from the textbook

- The textbook runs four windows and several tellers; I run one window. Multiple windows only means replacing one `busy_until` with four plus a "pick the earliest free one" step — the logic is unchanged
- The textbook draws interarrival and service times from `rand()`; I use a fixed-seed LCG so the results are reproducible
- The textbook reports average wait and average queue length; I add idle time and utilisation, which are the two numbers that actually tell you whether the system is healthy
- The textbook maintains the event table as an ordered linked list; I use two variables, because there are only two event types here
- The textbook never shows what overload looks like; I added the ρ > 1 parameter set, because **the failure case is the actual lesson in this section**
