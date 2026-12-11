# HW1 Report: Counting Twin Primes with POSIX Threads

- **Name: Thayot Khanthayot**
- **Student ID: 6610505420**
- **GitHub username: Monkeydono**
- **Final commit hash** (`git rev-parse HEAD`): f1a0cb59a1a5fcf115ef938bbb55b0eb4eef2308

---

## 1. Machine

Copy these lines from `results/machine.txt`:

```
Model name:          AMD EPYC 7763 64-Core Processor
CPU(s):              2
Thread(s) per core:  2
Core(s) per socket:  1
```

How many **physical** cores does your machine have? (Hint: CPU(s) ÷ Thread(s) per core.)

> Your answer: 2 ÷ 2 = 1 physical core. Hyper-threading is on, so the OS shows 2 CPUs, but
> they are two hardware threads of the same core. The "64-Core" in the model name
> is the host server's chip; this Codespace VM gets only one of those cores.

---

## 2. Results

Paste the table printed by `make plot`:

| Threads | Block time (s) | Block speedup | Block eff. | Dynamic time (s) | Dynamic speedup | Dynamic eff. |
|---:|---:|---:|---:|---:|---:|---:|
| 1 | 2.191 | 0.97 | 0.97 | 2.191 | 0.97 | 0.97 |
| 2 | 2.133 | 0.99 | 0.50 | 2.113 | 1.00 | 0.50 |

Sequential time (median): 2.12 s

![Speedup plot](../results/speedup.png)

---

## 3. Questions

Answer in your own words. 3–6 sentences each is enough. Use your numbers.

### Q1. Block partition
Your block version does **not** reach the ideal speedup, even though every
thread checks the same *number of candidates* p. Why? Which thread finishes last,
and why? (Hint: look at how long `is_prime()` takes for a small `n` compared with a large `n`.)

> Your answer: Every thread gets the same number of candidates, but not the same amount of work. is_prime() in common.h does trial division by odd numbers up to √n, so a prime near 1,000 needs about 15 divisions, while a prime near 10,000,000 needs about 1,580. To measure this on my machine I timed the sequential program on each quarter of the range (Section 4): the four blocks that the threads get with T = 4 take 0.300, 0.490, 0.627 and 0.674 s. So thread 3, which owns the largest numbers, has 2.25× the work of thread 0 and finishes last, while the others sit idle at the end. Even with 4 real cores the block version would need at least 0.674 s, so its speedup could be at most 2.091 / 0.674 ≈ 3.1 instead of 4. On my Codespace the measured block speedup is only about 1.0 for every T, because there is only one physical core (see Q4), which hides this imbalance behind an even bigger limit.

### Q2. Dynamic partition
Why does the dynamic version get closer to the ideal speedup?
A thread in the dynamic version gets chunks from all over the range, not one block.
How does your code make sure the final `largest` is still correct?

> Your answer: The dynamic version hands out the candidates in chunks of 1000 from a shared queue, so there are about 10,000 small pieces of work instead of T big blocks. A thread that got cheap chunks simply comes back for more, so the expensive numbers near N are shared by all threads, and they all stop within about one chunk's time of each other: about 0.27 ms for a chunk near 10,000,000 (0.674 s ÷ 2,500 chunks), compared with 0.674 s for the last block. On my 1-core Codespace the dynamic speedup is also only about 1.0, because there is no second core to take over the work; the advantage only shows with several real cores. For largest, each thread keeps its own local maximum and updates it with if (x > big) big = x, so the order of its chunks does not matter. After pthread_join, main takes the maximum of all args[i].largest: the overall largest p is the local maximum of whichever thread checked it, and a maximum gives the same result in any order.

### Q3. Chunk size
Run the dynamic version with your largest thread count `T` and three chunk sizes:

```bash
for c in 1 1000 1000000; do ./bin/twins_dynamic 10000000 T $c; done
```

| CHUNK | Time (s) |
|---:|---:|
| 1 | 2.279 |
| 1000 | 2.077 |
| 1000000 | 2.139 |

Explain why a very small chunk and a very large chunk are both slower than 1000.

> Your answer: CHUNK = 1 was clearly the slowest, about 0.2 s (10%) slower than CHUNK = 1000. With CHUNK = 1 the mutex is locked and unlocked once per candidate, about 10 million times, which works out to roughly 20 ns of extra time per candidate. That is a lot compared with the useful work, because most candidates are even or have a small factor and is_prime() returns almost at once. With CHUNK = 1,000,000 there are only about 10 chunks, so the queue behaves almost like the block version: the last chunks hold the most expensive numbers, and at the end one thread is still working while the other has nothing left to take. On my machine this cost only about 3% (2.139 s vs 2.077 s), which is within the run-to-run noise (for example, dynamic with T = 4 ranged from 2.105 to 2.240 s in the benchmark). With only one physical core, a thread left working alone gets the whole core, so almost nothing is wasted; on a multi-core machine the other cores would sit idle and the difference would be much larger. CHUNK = 1000 is the middle ground: only about 10,000 lock operations, and chunks small enough to keep the load balanced.

### Q4. More threads than cores
Run the benchmark with more threads than you have physical cores, for example
`THREADS="1 2 4 8 16" make bench && make plot` (keep this plot separate, or
describe the numbers). What happens to the speedup, and why?

> Your answer: The speedup stays at about 1.0 for every thread count from 1 to 16, for both block and dynamic, so the efficiency falls as 1/T, down to 0.06 at T = 16. My machine has only one physical core, so extra threads add no computing power; the OS just takes turns running them on the same core. Even the second hardware thread from hyper-threading (T = 2) gives no gain here, because the two hardware threads share the core's execution units and is_prime() is almost all integer division, which they compete for. The time also did not get worse with 16 threads: a run lasts about 2 s and the OS switches threads only every few milliseconds, so the switching cost is tiny. The block version does not improve with more threads either, because smaller blocks only help when there are idle cores to give the work to, and here there are none.

### Q5. Data race
Run `./bin/race_demo 4` and paste the output:

```
(paste here)
4 threads x 2000000 increments
1. no lock             result=2028780    expected=8000000    WRONG  (0.014 s)
2. mutex every time    result=8000000    expected=8000000    OK     (0.301 s)
3. local + combine     result=8000000    expected=8000000    OK     (0.000 s)
```

Why is version 1 wrong? Why is version 3 much faster than version 2?
How did you use this idea in your HW1 code, for **both** the count and the largest pair?

> Your answer: Version 1 lets all threads run shared_counter++ on one shared variable without a lock. This is really three steps (load, add one, store), so two threads can load the same old value and both store old + 1, and one increment is lost; in my run only 2,028,780 of the 8,000,000 increments survived. Version 2 is correct because it locks the mutex around every increment, but that means 8 million lock/unlock pairs, and only one thread can increment at a time, so it took 0.301 s (about 38 ns per increment). Version 3 counts in a local variable and touches the shared counter only once per thread, 4 times in total instead of 8 million, so it finished in about 0.000 s. In HW1 I used the same idea for both results: each thread counts pairs in a local cnt and keeps its largest p in a local big, then writes them once, at the end, to its own args[i].count and args[i].largest. main adds up the counts and takes the maximum of the largest values after pthread_join, so the results need no lock at all: each thread writes only its own slot, and pthread_join guarantees it has finished. The only mutex, in the dynamic version, protects next_start, and it is taken once per chunk, not once per candidate.

---

## 4. (Optional bonus) Anything else you tried

For example: timing each thread separately to show the load imbalance,
a cyclic partition (thread i checks i, i+T, i+2T, ...), or running on your own laptop.

Measuring the load imbalance on a 1-core machine. With only one physical core the block version cannot show its imbalance as a lower speedup, so I measured the work in each block directly, without changing the code. I ran the sequential program for four values of N and took the differences:

for n in 2500000 5000000 7500000 10000000; do ./bin/twins_seq $n; done

| N | Sequential time (s) |
|---:|---:|
| 2,500,000 | 0.300 |
| 5,000,000 | 0.790 |
| 7,500,000 | 1.416 |
| 10,000,000 | 2.091 |

| Range of p | Block thread (T = 4) | Time (s) | Share of total |
|---|---:|---:|---:|
| 2 – 2.5 M | 0 | 0.300 | 14% |
| 2.5 M – 5 M | 1 | 0.490 | 23% |
| 5 M – 7.5 M | 2 | 0.627 | 30% |
| 7.5 M – 10 M | 3 | 0.674 | 32% |

The last block costs 2.25× the first. On a machine with 4 real cores, the block version would therefore be limited to a speedup of about 2.091 / 0.674 ≈ 3.1. With T = 2 the two halves cost 0.790 s and 1.301 s, so even on 2 real cores the block version could reach at most 2.091 / 1.301 ≈ 1.6, while the dynamic version could get close to 2. Each number comes from a single run, so it has some noise.

---

## 5. Declaration (required)

Change `[ ]` to `[x]` to confirm:

- [ ] I wrote the code and the answers in this report myself, without AI tools and without code from other students.

**Help I received** (classmates you discussed ideas with, TA or instructor help, websites or books other than the course materials; write "None" if none):

> I used Claude Assisting me for this Homework for all TODOs
> suggested the extra measurement in Section 4, and wrote the answers in Sections 1, 3 and 4 from
> the output of the commands I ran. I ran all the builds, benchmarks and
> measurements myself in my Codespace. I left the box above unticked because I
> did use an AI tool.

**Name: Thayot Khanthayot **
**Date: 11/12/2026**
