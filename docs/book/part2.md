# 8. Translating expressions

*Source: `expressions.cpp`.*

## 8.1 Priorities are in the call structure

Each priority level is one function, and each calls the next higher one:

| Function | Operators | Code |
|---|---|---|
| `ASSIGNEXPRESSION` | `=` `+=` `-=` `*=` `/=` `%=` `?:` | store; jumps |
| `OREXPRESSION` | `\|\|` | `orjump` |
| `ANDEXPRESSION` | `&&` | `andjump` |
| `BOOLEXPRESSION` | `==` `!=` `<` `<=` `>` `>=` | `cmpeq` ... `cmpge` |
| `SIMPLEEXPRESSION` | `+` `-` | `add`, `sub`, `add3` (pointers) |
| `TERM` | `*` `/` `%` | `times`, `intdiv`, `realdiv`, `intmod` |
| `FACTOR` | constants, names, calls, `( )`, unary operators, casts | loads |

For `a + b * 4`, `SIMPLEEXPRESSION` calls `TERM`, which returns after `a` because `+` is not its
operator. `SIMPLEEXPRESSION` sees `+` and calls `TERM` again. This time `TERM` handles all of
`b * 4`. Only then does `SIMPLEEXPRESSION` emit `add`. The multiplication is emitted first and
therefore executed first. The order of emission *is* the order of evaluation: the output is the
expression in **postfix** notation, `a b 4 * +`.

Unlike C, `==` and `<` have the same priority in C\*.

## 8.2 Addresses: arrays, structs, pointers

A selector turns the address on the stack into the address of a part:

| Source | Code after the address of the variable |
|---|---|
| `a[i]` (array) | the code of `i`; `pushaelstkloc r`: check `LOW <= i <= HIGH` in ATAB[r], address = address + (i − LOW) · ELSIZE |
| `s.f` | `pushimm offset`; `addint` |
| `p->f` | `pushind` (the value of `p` is the struct's address); then as `s.f` |
| `p[i]`, `*(p + i)` | `pushind`; the code of `i`; `add3 size` |

@@code e03_array

In line 7, two `pushaelstkloc` instructions, for ATAB rows 1 and 2, compute the address of
`m[2][3]`: 8 + 2·5 + 3·1 = 21. A run-time error "INVALID INDEX" comes from the bounds check in this
instruction. A pointer has no bounds, but the simulator checks each access through a pointer in a
different way: the word must belong to memory that is allocated (`STARTMEM`), else "POINTER ERROR".

## 8.3 Short-circuit operators

`a && b` must not evaluate `b` if `a` is false. The code is

```
      <a>
      andjump END      top is 0: jump and leave it as the result;  else: pop it
      <b>
END:                   exactly one word, the result, on both paths
```

Checking that **every path leaves the same number of words** is the most important invariant of
stack code. The Java virtual machine verifies it when it loads a class. C\* does not check it, and
Section 15 shows what happens when it is violated.

## 8.4 Assignments

`x = e` is `<address of x>; <e>; stindstk`. The compiler has already emitted the address when it sees
the `=`, so nothing has to be moved. For `x += e` the old value is needed, and the address must
still be there for the store. `pushfm[T]` pushes the word at the address on top *without* removing
the address:

```
<address of x>;  pushfm[T];  <e>;  add;  stindstk
```

The address is thus computed once, which is correct if it has side effects, as in `a[next()] += 1`.

### Exercises

13. The conditional expression `c ? x : y` also needs the invariant of Section 8.3. Write its code
    template, then compare it with `ASSIGNEXPRESSION`.
14. **Constant folding.** `2 * 3` produces three instructions. Change `TERM` so that two constant
    operands give one `pushimm`. How do you know that the last two instructions are constants?
    What if a jump goes to an address between them?
15. **Peephole optimization.** Write a function that replaces `pushstkloc l,o; pushind` by one
    instruction `pushvar l,o` (opcode 1). Which tables hold code addresses that must be corrected
    when an instruction disappears? What does it do to the parallel time of a program?

# 9. Translating statements

*Source: `statements.cpp`.*

## 9.1 Jumps and backpatching

A jump forward has a target that is not known when it is emitted. The solution is
**backpatching**: emit the jump with target 0, remember its address, and store the target when the
code gets there (`CODE[LC2].Y = LC`).

@@code e02_control

| Statement | Code |
|---|---|
| `if (e) s1 else s2` | `<e>; popjmpfalse ELSE; <s1>; jmp END; ELSE: <s2>; END:` |
| `while (e) s` | `TOP: <e>; popjmpfalse END; <s>; jmp TOP; END:` |
| `do s while (e);` | `TOP: <s>; CONT: <e>; popjmpfalse END; jmp TOP; END:` |
| `for (i; e; st) s` | `<i>; TEST: <e>; popjmpfalse END; jmp BODY; STEP: <st>; jmp TEST; BODY: <s>; jmp STEP; END:` |

The `for` loop (lines 11–14) shows the price of a single pass. The step `i++` is written before the
body but executed after it. A compiler with a syntax tree would compile the body first. Here the
code must be emitted in the order of the text, and two extra jumps per iteration repair the order.
They cost simulated time, so a `while` loop is slightly faster than a `for` loop in C\*. Textbook
timings include this effect.

## 9.2 break and continue

A loop may contain several `break`s, all waiting for the same target. No extra table is needed:
while the target is unknown, the `Y` operands of these jumps form a **linked list inside the code**.
`BREAKLOC[k]` points to the last `break` of the k-th open loop, and its `Y` to the one before.
At the end of the loop, `FIXBREAKS` walks along the list and writes the target into each. `continue`
works in the same way with `CONTLOC`. For the `switch` statement only `BREAKLOC` is used.

## 9.3 switch

@@code e08_switch

The cases are compiled first, and their values and addresses are collected in `CASETAB`. After
the last case the compiler writes them as a table *into the code*: pairs of the never-executed
opcode 13. `switch 24` pops the value and searches the pairs from address 24. A pair whose `X`
is −1 is the default. This is a linear search. Production compilers choose between a jump table
(dense values), binary search and comparisons (few values).

Opcode 13 appears as `str2stk` in the listing, its other use. A listing is only as good as its table
of names, which is a lesson for people who debug with one.

### Exercises

16. Rotate the `while` loop: test at the bottom, `jmp TEST; TOP: <s>; TEST: <e>; popjmptrue TOP`.
    How many instructions per iteration are saved? You need one new instruction (Section 16.2).
17. If a loop contains a `switch`, a `continue` inside it must go to the loop, but a `break` to the
    end of the switch. Explain how the two arrays achieve this.

# 10. Functions, blocks and frames

*Source: `declarations.cpp`, `block.cpp`, `CALL` in `expressions.cpp`; at run time
`allocCallFrame` and `returnFromCall` in `execute.cpp`.*

## 10.1 The frame

Every active function call has a **frame** (activation record) in the simulated memory:

```
      B+0   the caller's stack limit
      B+1   return address
      B+2   the display entry that this call replaced (static link)
      B+3   the caller's B (dynamic link)
      B+4   TAB index of the function (for the debugger)
      B+5   number of processes that use this frame
      B+6   length of the frame
      B+7   the caller's T
      B+8   parameters (PSIZE = first word after them)
      ...   local variables (VSIZE = first word after them)
      ...   30 words (WORKSIZE) for the evaluation of expressions; T points here
```

A frame normally lies on *the* stack, on top of the caller's. In C\* it cannot: the children of a
`forall` run at the same time, each calls functions, and all share the frame of the parent. Their
frames form a tree (a "cactus stack"), so each is allocated separately (`FINDFRAME`). Go and
other languages with cheap threads have the same problem.

## 10.2 A call

@@code e04_function

For `fact(n - 1)`, addresses 10–16:

| Instruction | Effect |
|---|---|
| `getstkfrm 26` | allocate the frame of TAB row 26 (`fact`). `T` moves to the last word of its prefix |
| the argument's code | leaves its value in the next word, which *is* the parameter `n`, at B+8 |
| `callblk 26,8` | fill in the prefix, clear the locals, set the display, jump |
| `movdspbas 1,2` | after the return: restore the display of the caller |

Evaluating the arguments directly into the new frame saves copying them. `returnv` releases the
frame and pushes the result on the caller's stack.

**The display.** A variable is addressed as (level, offset). At run time each process has an array
`DISPLAY`, where `DISPLAY[level]` is the base address of the frame at that level. So a global
variable is found with one memory access, from any depth of recursion. In C\* only two levels
exist for functions, since functions cannot be nested, but the inner blocks of `forall` and
`fork` add more.

**Parameters.** Simple variables, pointers and structs are passed by value. An array is passed as
its address, unless it is declared `value`. On a multicomputer a function executed by another
processor cannot use the address, and the simulator stops with "REFERENCE TO A NONLOCAL
VARIABLE". Then the array must be a `value` parameter, and its copy is part of the message that
creates the process.

## 10.3 The start of the program

The frame of the globals exists from the start. The compiler emits the initializations of
globals in the order of the source; each function body is skipped by a `jmp`. After the last
declaration it emits a call of `main` and `end`. With `mpi.h`, opcode 9 comes first and creates one
process for each processor, so all of them execute this call.

### Exercises

18. Draw all the frames when `fact(1)` returns, for the call `fact(3)`.
19. **Tail calls.** `return f(x);` could reuse the frame of the caller. In which cases is this wrong in
    C\*? (Think of reference parameters and of word B+5.)

# 11. The parallel constructs

*Source: `FORALLSTATEMENT`, `FORKSTATEMENT`, `MOVESTATEMENT` in `statements.cpp`; `CALL`;
`STANDPROC`; at run time `op_process.cpp`.*

The compiler does not decide what can run in parallel; the programmer says it with `forall` and
`fork`. The compiler's task is to generate code that creates processes, gives each its own data,
and waits for them. This is the same division of work as in OpenMP.

## 11.1 forall

@@src e05_forall

@@code e05_forall

The code has two parts that are executed by different processes:

```
parent:   push &i, first, last, group size      4 words that control the loop
          clrchnoseq                            remember: no child yet
          forgrp-test END                       nothing to do: skip
   GROUP: findprctb                             choose a processor, push its number
          forall                                create a process that starts at BODY
          jmp NEXT
child:
   BODY:  ... a[i] = i * i ...
          ltincr-jmp BODY                       next index of my group
          procend-forall                        end of the child
parent:
   NEXT:  forgrp-incr GROUP                     next group; loop
   END:   waitall                               sleep until all children have ended
```

`forall` (opcode 74) sets the child's program counter to the instruction *after* the parent's
next one, so the child skips the `jmp`. In other words, one instruction returns in two processes at
different places, which is how `fork()` works in Unix.

**The index.** All 12 iterations use the same variable `i`, but each process needs its own value. The
child gets two words in its private memory: its current index and the last index of its group.
The compiler knows from `TAB[i].FORLEV` that `i` is a forall index and emits `pushclsr` (73) for it,
instead of `pushstkloc; pushind`. At run time each private copy remembers, in `SLOCATION`, the
address of the variable that it replaces; `pushclsr` searches the copies for that address. If a
`forall` is nested in another, the child inherits copies of the outer indices as well.

**Granularity** is visible in this code. Creating a process costs the parent several instructions plus
the creation time, all in sequence. The body for one index takes about 10 units. Without `grouping`
the parent needs longer to create a process than the process needs to run, so the speedup cannot be
large however many processors there are. With `grouping 4`, one creation is shared by four indices.
Here are both, measured:

@@run e05_forall grouping

## 11.2 A function call as the body

@@code e09_forallcall

When the body of a `forall` or `fork` is a call, `forall` gets the operand 1. The child then
**starts on the parent's processor**, evaluates the arguments there, and moves to its own
processor with `wakepar`, immediately before `callblk`. The reason is the multicomputer: the
arguments are in the memory of the parent's processor, and the new processor could not read them.
The delay of the move is computed from the size of the arguments. This is a small **remote procedure
call**: marshalling is done by the child, and the frame is the message.

## 11.3 fork and join

@@code e06_fork

`fork` creates one child; the parent continues at once with `jmpseqon`. Between `seqoff` and
`jmpseqon`, instructions are not counted as sequential time, because a sequential program would
not execute them. `join` waits for one child. The clause `fork [i] ...` gives the child a copy of
`i`, with the mechanism of the forall index. Without it, a loop such as `for (i...) fork f(i);`
has a **race**: the parent may change `i` before the child has read it.

## 11.4 Streams

@@code e07_stream

A stream variable holds the number of a channel. `send` pops the value and the address of the
stream. `recvch` blocks until a message has arrived and pushes its value. Then the compiler
needs address and value in the other order, hence the `swap`. What `send` and `recv` do is
described in Section 13.

## 11.5 Locks

`lock(L)` compiles to the address of `L` and `lock[T]` (opcode 101), `unlock(L)` to the address and
`unlock[T]` (102). The lock instruction tests and sets the word in one step. The simulator executes one
instruction at a time, so every *instruction* is atomic, but not a statement: `sum = sum + x` is
six instructions, and the scheduler may switch processes between any two of them. Load, load,
add, add, store, store is the classic lost update, and here you can see it in the listing.

### Exercises

20. How many instructions does the parent execute for each child in `e05_forall.c`? Estimate the
    best possible speedup for n indices without grouping, and check with the simulator.
21. Remove the `jmp NEXT` in the template, by thought. What would the parent do?
22. Write a program with a lost update that gives the wrong sum, and show with `CODE`, `STEP` and
    `STATUS` at which instruction the switch happened. (The command `VARIATION ON` helps.)
23. **A parallel-loop checker.** At compile time, report a `forall` body that assigns to a simple
    global variable without a lock. Where in `ASSIGNEXPRESSION` would you test it? Give a program
    for which the warning is wrong.

# 12. The machine and the scheduler

*Source: `execute.cpp`, `scheduler.cpp`, `op_*.cpp`, `runtime.cpp`.*

## 12.1 Memory

| Array | Contents of word a |
|---|---|
| `S[a]` | an int, a char, an address, or the tag `RTAG`, meaning "a float" |
| `RS[a]` | the float value, if `S[a] == RTAG` |
| `SLOCATION[a]` | on a multicomputer, the processor whose memory holds the word; `TESTVAR` checks it. For forall copies, the original address |
| `STARTMEM[a]` | the allocated block that the word belongs to; 0 if free. The words of a frame prefix are negative, so a wild pointer cannot change them |

All 8 million words are one memory, for multicomputers too. The private memories are simulated by
the ownership check in `SLOCATION`.

## 12.2 The execution loop

`EXECUTE` is an interpreter in the classic form:

```
loop
    if the process has used its time: SLICE        choose another process
    IR = CODE[PC];  PC = PC + 1                    fetch
    TIME = TIME + 1                                count
    debugger checks (breakpoint, step, trace)
    OPCODE_TABLE[IR.F](il, el, CURPR)              decode and execute
    while status is RUN
```

`OPCODE_TABLE` maps each opcode to the function of its group, for example `op_arith`, which
contains one `case` for each. All instructions with their exact effect are in Reference D.

## 12.3 Processes

A process is a `PROCESSDESCRIPTOR`: its registers (`PC`, `T`, `B`, `DISPLAY`), its processor, its
own time, its state, and its parent. The states are

```
READY <-> RUNNING -> TERMINATED
             |  ^
             v  |
   BLOCKED (waits for a message, a child ...)   DELAYED (until time WAKETIME)
   SPINNING (waits for a lock, uses its processor)
```

## 12.4 Simulated time

This is the heart of a *parallel* simulator on a sequential computer. There is a global `CLOCK`, and
each process has its own `TIME`.

1. A running process executes instructions as long as its `TIME` is less than `CLOCK`.
2. Then `SLICE` goes to the next process in the circular list of active processes.
3. When the list has been walked once, `CLOCK` advances by 10 units (`TIMESTEP`).

So all processors advance together, in steps of 10 units, although the host computer executes
them one after another. This is a **time-stepped simulation**. The step is a compromise: a step
of 1 would be exact but slow, a large step would let a process see values from the "future" of
another.

If more than one process is on a processor, they share it: after 50 units (`SWITCHLIMIT`) the
scheduler switches, at a cost of 5 (`SWITCHTIME`).

At the end:

```
parallel time   = TIME of the main process, which waited for all others
sequential time = the sum of the instruction times of all processes, except those between
                  seqoff and seqon and other parallel overhead
speedup         = sequential time / parallel time
```

The sequential time is thus not measured by a second run. It is the time that the *same program*
would need without parallel overhead on one processor. If your parallel algorithm does more work
than the best sequential one, the reported speedup is too good. Compare the *times* of two programs
in this case.

## 12.5 Deadlock

If `SLICE` finds that no active process is running, ready or delayed, nothing can ever happen again.
The program is in a **deadlock**, and the simulator reports it; `STATUS` then shows
where each process waits. Detection is this
easy only because the simulator sees all processes at once; for a real distributed system it is a
research topic.

### Exercises

24. Add up by hand the time of `e06_fork.c`. Compare with `PARALLEL EXECUTION TIME`.
25. Change `TIMESTEP` to 1 and to 100, rebuild, and run a few textbook programs. Which results
    change, and why? Which become wrong?
26. Print a line whenever `SLICE` switches the process on a processor. Draw a Gantt chart of a run.

# 13. The network, streams and MPI

*Source: `op_channel.cpp`, `COMMDELAY` in `scheduler.cpp`, `mpi.cpp`.*

**The delay.** A message from processor p to q needs

```
delay = (hops(p, q) + (packets - 1) / 2) * D         D = 10 by default (command DELAY)
```

with one packet for each 3 words. `hops` depends on the topology: |p − q| on a line, the smaller way
round on a ring, the number of different bits on a hypercube, the sum over the dimensions on a mesh or
torus, 1 on a full network. The second term models a pipeline of packets. With `CONGESTION ON`, each
packet reserves the links on its path, and later messages wait.

**Life of a message.** `send` computes the arrival time and puts the message in the list of the channel,
which is sorted by arrival. The sender does not wait (**asynchronous**, buffered). Messages from the
same sender stay in order. `recvch` looks at the head of the list. No message: the process is
BLOCKED until somebody sends. A message that is still travelling: DELAYED until it arrives. In both
cases `PC` is set back by one, so the process executes the *same instruction again* when it wakes. This
trick avoids saving a half-finished instruction.

**Where is a stream?** Its messages must be delivered to some processor. It is the processor of the first
reader, or the one named by `move`. A program that sends before the reader is known pays the wrong
delay; therefore use `move` first.

**MPI.** With `#include <mpi.h>` each processor runs the whole program (SPMD). `MPI_Send` and
`MPI_Recv` use the channels above. Channel p belongs to processor p, and messages carry source, tag
and type. A collective operation blocks each process until the last one has called it, then
wakes them at the time that a tree algorithm on this topology would need (`GRPDELAY`). `forall`, `fork`
and streams are not allowed in the same program (error 145): the compiler checks it with the set
`NONMPISYS`.

### Exercises

27. Compute by hand the delay of a 10-word message from processor 0 to 5 on HYPERCUBE(3), then
    check it with a program that prints `clock`.
28. Add a topology, for example a complete binary tree: a word in `OPTIONS`, a case in the hop
    count and one in the path for congestion.

# 14. CUDA, debugger and workbench

## 14.1 A second execution model

@@src e10_cuda

@@code e10_cuda

The CUDA part shows how to add a whole programming model to the system. Its goals were: the same
source as CUDA C wherever C\* allows it; the same stack machine, so that a GPU thread executes the
same instructions as a C\* process; correct results, because every thread really runs; and times
in proportion to those of a real GPU, from a separate performance model.

**The front end** is small:

| CUDA construct | Compiler (file) | Code |
|---|---|---|
| `__global__` | scanner: keyword `CUGLBSY`; `block.cpp` marks the function `TAB[f].CUDA = 1` | — |
| `__device__`, `__host__`, `__forceinline__`, `__restrict__`, `__constant__` | scanner: `CUSKIPSY`, skipped | — |
| `k<<<g, b>>>(args)` | `expressions.cpp`, `CALL` | push 6 sizes; `getstkfrm`; arguments; `launch` (op 119) |
| `threadIdx.x` ... `gridDim.z` | `CUDABUILTIN` in `expressions.cpp` | `cudaidx` (op 120) with Y = 3·k + axis |
| `__shared__ float s[256];` | `SHAREDDECLARATION` (`block.cpp`), `declarations.cpp` | level `SHLEV`, offset in the block's shared area |
| `atomicAdd(&x, v)` | library functions 80–85; the compiler adds a flag: float or int target | `callblk` → `EXECLIB` → `EXECCUDA` |

A launch with an int, a `dim3` variable or `dim3(x, y, z)` pushes three numbers for the grid
and three for the block (`CUDALAUNCHSIZE`). `cudaidx` reads the index of the *current GPU
thread*. The interpreter keeps it outside the process descriptor, in `G.CUR`.

**Shared memory and the display.** A C\* variable's address is `DISPLAY[LEV] + ADR`. A
`__shared__` variable gets the reserved level `SHLEV` (= 15, the last display entry), and the
launch sets `DISPLAY[SHLEV]` of every thread to its block's shared area. All threads of a
block therefore see the same array, with no new instruction.

> **Case study: a reserved display entry.** A call (`callblk`) clears every display entry
> above the callee's level, and that included `DISPLAY[SHLEV]`. Inside a `__device__`
> function a `__shared__` array was then addressed from −1. Usually this halted with a
> pointer error. In one lab it silently used other memory and still printed the right sum.
> The fix stops the clearing below `SHLEV`, and the compiler no longer lets blocks nest
> that deep (`tests/cuda/c03_SharedInDevice.c`).

**The executor** (`cuda.cpp`) is large. A launch does not create C\* processes. `CUDALAUNCH` (op 119) runs the whole grid before the host continues:

```
for each block b (in order):
    allocate a frame for every thread of the block, copy the arguments into it
    set DISPLAY[SHLEV] of every thread to the block's shared memory (zeroed)
    RUNBLOCK: repeat
        for each warp w (32 consecutive threads): WARPSTEP until all its threads end or wait
        if threads wait at __syncthreads: release them all (a barrier) and continue
    until every thread has returned
```

`WARPSTEP` is the heart of SIMT execution. A warp's threads share one instruction stream, so
`WARPSTEP` finds the lowest `PC` among the warp's runnable threads and executes that
instruction for every thread whose `PC` equals it. Threads on the other side of a branch
wait. They catch up when the warp reconverges, because the lowest PC always runs first.
A step that runs only some of the threads is counted as *divergent*. A shuffle
(`__shfl_down_sync`, ...) is executed once for the whole warp, so each lane can read another
lane's value before any lane changes it.

Executing every instruction for all the threads of a warp at once has one visible side
effect: in `cout << "i = " << i << endl;` each `<<` is one instruction, so the threads'
outputs would be interleaved piece by piece, and `cout.width` set by one thread would be
used by another. So, for the `cout` instructions, `WARPSTEP` points `GPUOUT` (in
`op_io.cpp`) at a text buffer of the thread and swaps in the thread's own width and
precision. `FLUSHOUT` writes the buffer one whole line at a time. CUDA's `printf` behaves
the same way: the text of one call is never mixed with another thread's.

While a kernel runs, `il->GPURUN` is true. `TIMEINC` then charges nothing to the host process:
GPU time is computed by the model below and added to `gpu_clock()` at the end of the launch.

The executor *uses the same functions* `op_data`, `op_arith` ... as the processes, so each
instruction is implemented only once.

Compare the two models with the same loop: `forall` creates a process for each group, at a cost that
the programmer must consider; a launch starts thousands of threads for a fixed cost, but they run
in lockstep.

## 14.2 The GPU timing model

For every warp instruction, `WARPSTEP` records what the hardware would have to do.

* **Issue slots.** `ISSUEWEIGHT` estimates how many real GPU (SASS) instructions the C\*
  instruction stands for. Stack-machine operand moves are free, because a GPU keeps
  operands in registers. A multiply followed by an add is one fused multiply-add. Loops are
  taken as unrolled about 4 times, as nvcc does, so their test, jump and counter cost a
  quarter per iteration. An integer division costs 1 to 12, depending on whether the
  divisor is a constant power of 2.
* **Global memory.** The addresses of the warp's 32 threads are grouped into 32-byte
  *sectors* (coalescing). Each sector goes through the SM's 32 KB L1 cache and the 4 MB L2.
  Misses fetch 64 bytes from DRAM. Stores are written back to DRAM once per launch, and a
  partly written 64-byte chunk must first be read.
* **Shared memory.** The words of a warp request are spread over 32 banks. Different words in
  the same bank need extra *wavefronts* (bank conflicts).
* **Atomics.** They are counted per sector. Operations on the same address form a chain that
  the L2 atomic unit executes one after another.
* **Latency.** Each warp has its own clock and a scoreboard of when each stack value will be
  ready: about 450 cycles for a DRAM load, 200 for L2, 32 for L1, 25 for shared memory. An
  instruction that needs a value waits for it.

`KERNELTIME` turns these counts into a time:

```
SM time      = for the busiest SM, max( issue / 2 + shared wavefronts,  L1 lines × 1.8,
                                        latency of its waves of resident blocks )   [cycles / 1.59 GHz]
DRAM time    = DRAM bytes / 257 GB/s
L2 time      = L2 bytes / 1100 GB/s
atomic time  = max( longest same-address chain,  atomic sectors × 0.37 ns )
kernel time  = 3 µs launch + (SM³ + DRAM³ + L2³ + atomic³)^(1/3)
```

The last line is a smooth maximum. The slowest resource dominates, and a second resource that
is almost as busy adds a little. **Occupancy** enters through `RESIDENT`: an SM holds as many
blocks as its 1024 threads, 16 block slots and 64 KB of shared memory allow. With too few
warps the waves are short, and the latency of a single warp shows. `gpu_trace(1)` prints all
these quantities for every launch, and the "bound by" line names the largest term. Host↔device
copies cost 10 µs + bytes / 4.7 GB/s.

The constants come from the T4's specifications and from calibration on the course's T4
measurements of Labs 1–6. The model reproduces the speed ranking of every lab's kernel
versions, and their times to within about 20 percent.

Large grids take long to simulate, because every thread runs. `gpu_sample(n)` simulates only
the first `n` blocks (rounded up to whole waves on the 40 SMs) and scales the counts to the
whole grid. Use it for timing only: the other blocks' results are not computed.

## 14.3 The debugger

The debugger (`commands.cpp`, `displays.cpp`) needs no support from the generated code. A breakpoint is
an address, found through `LOCATION[line]`, that `EXECUTE` compares with `PC`. `WRITE x` finds `x` in TAB,
the frame through the display of the process, and prints the word according to its type.
A compiler that produces machine code must write this information into the object file for the
debugger (DWARF, PDB); here the tables are still in memory.

## 14.4 The workbench

`cstar --gui prog.c` opens an editor with breakpoints, a console, a debugger view and profile
charts in the web browser. It is an example of adding a user interface to a command-line
program without changing how that program works.

The simulator already has a complete command language (`OPEN`, `RUN`, `BREAK`, `STEP`, `WRITE`,
`PROFILE`, ...). The GUI therefore does not call the simulator's functions directly. It types
commands, exactly as a student would, into a second copy of the program:

```
browser page  ──HTTP──>  cstar --gui  (server)  ──pipe──>  cstar --gui-child  (the ordinary shell)
              <─ JSON ──                        <─ output + records ──
```

Three processes, three simple jobs:

| Part | File | Job |
|---|---|---|
| the page | `src/interpreter/gui_page.html` | editor, buttons, tabs, charts; sends commands, shows results |
| the server | `src/interpreter/gui_server.cpp` | serves the page, starts the child, passes commands in and output out |
| the child | `src/interpreter/gui_child.cpp` + the usual shell | runs the commands; reports its state |

The separation pays off in robustness. A program that crashes the simulator or makes a fatal
compile error ends only the child; the server notices, reports it to the page and starts a new
child. The page is plain HTML and JavaScript, so it runs in any browser on Windows, macOS and
Linux, and needs no GUI library in the C++ code.

**The child: state records.** In `--gui-child` mode `main.cpp` sets `readCommand = GUIREADLINE`. Before reading each command,
`GUIREADLINE` (in `commands.cpp`) calls `GUIIDLE`, which writes a **state record**: whether a
program is open and has run, the current line and process, the simulated clock, the sequential
and parallel times, the breakpoints, the lines where a breakpoint can be set, a table of the
processes (as `STATUS` would list them) and the utilization of each processor.

The output of the simulator and of the student's program goes down the same pipe, so a record
must be told apart from ordinary text. Each record is framed by two control characters that
text never contains:

```
0x1E  'S'  {"seq":3,"open":true,"line":25,"processes":[...],...}  0x1F
```

The letter gives the kind: `S` for state, `P` for one row of the profile (in GUI mode
`EXECUTE` writes the profile as records, one per interval, instead of printing the text table).

`seq` is the number of commands the child has read. It lets the page attribute output to
commands: everything that arrives after the record with `seq = k` was printed by command
`k + 1`. This is how a `WRITE` typed by the Debug tab's watch list gets its value back without
the value appearing in the console, even while other commands are queued.

**Stop.** The Stop button must interrupt a program that may never ask for input. A thread in
the child reads its standard input and passes it on through a pipe, except for the byte 0x03,
which sets the atomic flag `GUISTOP`. The fetch-execute loop `EXECUTE` tests the flag (every
65536 instructions it also flushes the output, so the console stays current) and, when it is
set, stops as if it had reached a breakpoint. The student can then inspect the program or
continue it.

**The server.** `gui_server.cpp` is a minimal HTTP/1.1 server on sockets (Winsock on Windows, BSD sockets
elsewhere), one thread per connection. Its interface:

| Request | Answer |
|---|---|
| `GET /` | the page (compiled into the program from `gui_page.inc`) |
| `GET /api/poll?since=n` | the events after event n (output, records, the child ending) |
| `POST /api/cmd?n=k` | k command lines for the child; refused while the child is busy |
| `POST /api/input` | a line for the running program (`cin`) |
| `POST /api/stop` | sends the stop byte |
| `POST /api/restart` | starts a new child, in a given folder |
| `GET /api/ls`, `GET/POST /api/file` | list a folder, read and save a file |
| `POST /api/quit` | ends the child and the server |

A reader thread collects the child's output into a list of numbered events. The page **polls**
for new events several times a second. Polling is simpler than a WebSocket and is fast enough
for a human watching a program.

**Security.** A local web server can be reached by any web page the student opens, and by
other users of the same computer. So the server listens on 127.0.0.1 only, accepts only Host
headers `127.0.0.1:port` and `localhost:port` (this stops "DNS rebinding" attacks), and requires
a random 128-bit token on every request. The token is part of the address the server opens in
the browser, so only that tab knows it.

**The page.** The page keeps a queue of commands and sends the next only when the child is idle. A **Run** is
a small script of commands: `PROFILE 0:last step` (or `PROFILE OFF`), then `RUN`. **Compile**
sends `CLOSE`, `MPI ON` or `MPI OFF`, and `OPEN name`, then reads the error lines and marks them
in the editor. Breakpoints clicked in the gutter become `BREAK` and `CLEAR BREAK` commands. The
charts of the Profile tab are drawn on a `<canvas>` from the `P` records: one row per interval,
one value per processor.

`gui_page.html` is edited as an ordinary file. `tools/embed_page.py` turns it into the C++ raw
string literals of `gui_page.inc`, which the server includes, so the simulator remains a single
executable with nothing to install.

### Exercises

29. Write a kernel whose threads take different branches according to `threadIdx.x % 2`. Compare
    `gpu_trace(1)` for this kernel and for one with `blockIdx.x % 2`.
30. Add a command `REGS` that shows `PC`, `T`, `B` and the display of the current process.
31. In `WARPSTEP`, find where a step is counted as divergent. Predict the divergence percentage of
    the kernel of exercise 29, then check it.
32. `GpuModel` holds the T4 constants. Make a "T4 with twice the DRAM bandwidth". Which kernels of
    `tests/cuda` become faster, and why not the others?
33. Add `__threadfence()` as a library function that does nothing but costs one issue slot.
34. Why does the child test `GUISTOP` only in `EXECUTE`, between two instructions? What could go
    wrong if a stop could happen in the middle of an instruction?
35. Add a field to the state record, for instance the number of messages sent so far, and show it
    in the Debug tab.
