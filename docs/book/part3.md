# 15. Known defects: debugging exercises

No real compiler is free of bugs. The following five were found while this book was written. Each
was confirmed by running the program shown. They are left in the code **on purpose**, as exercises of
realistic size: a program that shows the bug, a cause that must be found by reading, and a
correction of a few lines. After a correction, run all the tests (Section 17.1).

1. **`int * char` is not multiplied.**
   `main() { int n; char c; c = 'A'; n = 3 * c; cout << n << endl; }` stops with "POINTER ERROR".
   `RESULTTYPE(INTS, CHARS)` is CHARS, and `TERM` emits a multiplication only for INTS and REALS. One
   operand too many stays on the stack, and the store takes the wrong word as the address. *This is
   what breaking the stack invariant of Section 8.3 looks like.* Question: what should be the type of
   `'a' + 1` and of `'a' * 2`? What does C say?

2. **`recv` into a float leaks a word.** With `int stream s; float x;`, each `recv(s, x)` leaves one
   word on the stack. A loop with more than 28 receives stops with "STACK OVERFLOW DURING EXPRESSION
   EVALUATION". In `STANDPROC`, case 4, one of the branches lacks a `pop`. Question: why does a program with
   three receives seem to work?

3. **`break` outside a loop is not reported.** It compiles to `jmp 0`, and the program starts again and
   again. The corrected version is worked out in Section 16.3.

4. **`#define N 10-2+3` gives 5.** `CONSTANT` is right recursive and has no priorities, so the value is
   10 − (2 + 3); and `2*3+4` gives 14. Rewrite it as two functions, a constant sum and a constant term,
   each with a loop. Compare Section 8.1.

5. **A table without a guard.** `ENTERCHANNEL` compares with `CMAX` (6000, the size of `CODE`) instead of
   `CHMAX` (150, the size of CTAB). A program with more than 150 pointer casts and string literals writes
   behind the table. In C++ this is undefined behaviour: it may work, crash, or change another
   variable. Build with AddressSanitizer (Section 17.3), and it is reported at once.

Suspicions, for further study (found by reading, not confirmed): `GETLIST` stores the characters of a
string initializer without checking `INITMAX`; the depth of nested loops is not checked against `LOOPMAX`;
`BREAKSTATEMENT` inside the body of a `forall` that is itself inside a loop jumps out of the child's code;
`HOPS` in `mpi.cpp` treats a full network like a hypercube, while `COMMDELAY` counts one hop.

# 16. Extending C\*

This section makes three real changes, from small to larger. Each was built and passes the
complete test suite. The changes are in `docs/extensions/` as patches, with a test program for each.
Try them yourself first, and then compare:

```
git apply docs/extensions/pow.patch      apply it (git apply -R takes it back)
sh build.sh                              or build.bat
```

The patches are independent of each other; apply one at a time.

## 16.1 A library function: pow

C\*'s `math.h` lacks `pow`. A library function needs three things:

**1. A prototype**, so that the compiler can check the arguments (`include/math.h`):

```
float pow(float x, float y);
```

**2. A number.** The compiler replaces a call by `callblk` of a function with a negative address,
−47. Free numbers are those not in Reference E. In `INITCOMPILER` (`program.cpp`), and
with `LIBMAX` increased to 91 in `cs_defines.h`:

```
LIBFINIT(91, "POW           ", 47);
```

**3. An implementation** in `EXECLIB` (`library.cpp`). The arguments are on the stack, and the result
replaces them:

```
case 47:  // pow(x, y): two float arguments in [T-1] and [T], one result
    CURPR->T--;
    il->RS[CURPR->T] = pow(il->RS[CURPR->T], il->RS[CURPR->T + 1]);
    il->S[CURPR->T] = RTAG;
    if (!std::isfinite(il->RS[CURPR->T]))
        il->PS = InterpLocal::PS::OVRCHK;
    break;
```

What about `pow(9, 0.5)`? The prototype says `float`, so `CALL` emits `cnvi2r` for the 9. That is why the
code can use `RS` without a test. In simulated time the function costs the same as `sqrt`. You could
add `TIMEINC(il, n)` for a more expensive one.

## 16.2 A statement: repeat

We want `repeat (n) statement`, which executes the statement n times. This passes through *every*
part of the system.

**Design first.** The grammar rule is `repeat = "repeat" "(" expression ")" statement`. Is it LL(1)? Yes, a
new keyword starts it. Where is the count kept? On the stack, below everything that the body pushes.
The template is

```
      <n>
TOP:  rpttest END        if [T] > 0: subtract 1 and go on;  else jump to END
      <statement>
      jmp TOP
END:  pop                remove the count
```

Check the invariant: at `END` the count is on the stack, whether we come from `rpttest` or from a
`break`. A `continue` goes to the `jmp TOP`. `return` in the body releases the whole frame. All is well.
If `rpttest` itself had popped the count, `break` would leave a word behind, as in defect 2.

**1. Scanner.** Add `REPEATSY` at the end of `enum SYMBOL`, increase `SYMBOLCNT` and `NKW` by one, insert
`"REPEAT        "` into `KEY` between `NEW` and `RETURN` (the table must remain *sorted*), and the symbol at the
same index of `KSY`; the following entries move up by one.

**2. Parser sets.** `STATBEGSYS[REPEATSY] = true` (it can start a statement) and
`EXECSYS[REPEATSY] = true` (its line may have a breakpoint). If you forget the first, the error is "Syntax
Error" at the word `repeat`, although everything else is right.

**3. Parser and code generator.** A line in `STATEMENT` that calls the new function in `statements.cpp`:

```
void REPEATSTATEMENT(BlockLocal *bl)
{
    ITEM X;
    int TOP;
    SYMSET su;
    INSYMBOL();
    if (SY == LPARENT) INSYMBOL(); else ERROR(9);
    su = bl->FSYS;
    su[RPARENT] = true;
    EXPRESSION(bl, su, X);
    if (X.TYP != INTS && X.TYP != NOTYP) ERROR(34);
    if (SY == RPARENT) INSYMBOL(); else ERROR(4);
    BREAKPNT = BREAKPNT + 1;   BREAKLOC[BREAKPNT] = 0;
    CONTPNT = CONTPNT + 1;     CONTLOC[CONTPNT] = 0;
    TOP = LC;
    EMIT(118);                 // rpttest
    STATEMENT(bl, bl->FSYS);
    EMIT1(10, TOP);            // jmp
    CODE[TOP].Y = LC;
    FIXBREAKS(LC);
    FIXCONTS(LC - 1);
    EMIT(111);                 // pop
}
```

**4. Instruction.** Opcode 118 is free. In `opcode_table.inc` change its row to `op_control`, and add to
`op_control.cpp`:

```
case 118: {
    if (il->S[CURPR->T] > 0) il->S[CURPR->T]--;
    else CURPR->PC = el.IR.Y;
    break;
}
```

Add its name and meaning to the table in `tools/opcodes.py` and run it. It updates the names in the
listings, `docs/opcodes.md`, and the comment above the `case`.

**5. Test.** `docs/extensions/repeat_test.c` tests nesting, `break`, `continue`, a count of 0, and `return`
from inside the loop. The inner loop `repeat (4) n++;` becomes

```
     16         44      24  pushimm                0     4
     17         45     118  rpttest                0    50
                46       0  pushstkloc             1     9
                47     108  incr                   1     1
                48     111  pop                    0     0
     18         49      10  jmp                    0    45
                50     111  pop                    0     0
```

Its overhead is 2 instructions per iteration. The equivalent `for` loop needs 11. This shows that a
suitable *instruction* can make a program faster, which is why processors get new instructions.

What is missing? The workbench colours keywords from its own list (`gui_page.html`), and a kernel that
uses `repeat` works, but the GPU timing model charges the default cost for the new opcode.

## 16.3 A correction: break outside a loop

For defect 3, start from the symptom. The program

```
int i;
main() {
  i = 1;
  if (i > 0) break;
  cout << "end" << endl;
}
```

runs until "STORAGE OVERFLOW". `CODE` shows `jmp 0` for the `break`. Its target was never filled in, so
look at who fills it in: `FIXBREAKS`, called at the end of each loop. Here there is no loop.
`BREAKPNT` counts the open loops and is 0, and `BREAKSTATEMENT` does not look at it. The correction is

```
void BREAKSTATEMENT(BlockLocal *bl)
{
    if (BREAKPNT == 0)
        ERROR(6);  // Syntax Error: not in a loop or switch
    ...
```

`CONTINUESTATEMENT` has the same problem with `CONTPNT`. Correct it as an exercise, give both a
message of their own (`errors.cpp`, `ERMAX`), and add test programs with `EXPECT-COMPILE-ERROR`.

## 16.4 Where to change what

| To add | Change |
|---|---|
| a library function | `include/*.h`, `LIBFINIT`, `EXECLIB` (16.1) |
| a statement or operator | `SYMBOL`, `KEY`/`KSY` or `INSYMBOL`, the sets, a parsing function (16.2) |
| an instruction | `opcode_table.inc`, `op_*.cpp`, `tools/opcodes.py` (16.2) |
| a built-in value such as `self` | `ENTER` in `INITCOMPILER`, `FACTOR`, opcode 8 in `op_data.cpp` |
| a type | `TYPES`, `types.cpp`, `TYPF`, the loads and stores, input and output |
| a network topology | `OPTIONS` in `block.cpp`, `COMMDELAY` and `HOPS`, the group delays in `mpi.cpp` |
| a scheduling policy | `SLICE` and `findProcessor` in `scheduler.cpp` |
| a GPU model | the constants `GpuModel` in `cuda.cpp` |
| a debugger command | the command names and the `switch` in `commands.cpp` |
| a limit | `cs_defines.h`, then rebuild everything |

# 17. Finding bugs in the compiler and simulator

## 17.1 The tests

`python tests/run_tests.py` runs the test programs in the folders `regress` (language), `bugs` (one for
each corrected bug) and `cuda`. A further folder, `textbook`, with the programs of the textbook, is not
in the public repository. A test is a C\* program with its expected
output in a comment, `EXPECT: text`, or `EXPECT-HALT`, `EXPECT-COMPILE-ERROR`. When you correct a bug,
first write the test that fails.

The whole output of every test is also saved, in `tests/baseline`, and every run is compared with it.
This finds *unintended* changes, for instance of simulated times, that no `EXPECT` line mentions. Such a
program is listed as `CHANGED`, with the lines that differ. If you intended the change, run the tests with
`--update` to save the new outputs, and commit them together with the source. Dan Evans tests his version
of C\* in the same way. For a change that should not
affect behaviour at all, such as comments, you can compare the executables: the comments of this
edition were checked in this way with the reproducible-build option of Visual C++ (`/Brepro`).

## 17.2 From symptom to cause

| Symptom | Look first at |
|---|---|
| an error message for a correct program | the function for this rule; which `FSYS` did it get? `grep "ERROR(14)"` finds the places |
| the wrong result | `CODE` of the line. Is the code right? If so, the interpreter is wrong, else the compiler. *This one question halves the search* |
| "STACK OVERFLOW DURING EXPRESSION EVALUATION" | a statement that leaves a word on the stack; count along the listing |
| "POINTER ERROR" at an ordinary assignment | an operand too many or too few before the store |
| a wrong time | the `TIMEINC` calls of the instruction |
| results that vary with the topology | `TESTVAR`, or a missing `move` |
| a deadlock | `STATUS`; then which `send` or `procend` should have woken the process |

The tools: `CODE n:m`, `STEP`, `TRACE x`, `STACK a:b` and `STATUS` in the shell, and the options
`-Xa`, `-Xb`, `-Xc`, `-Xr`, `-Xs`, `-Xt` (Reference H).

## 17.3 AddressSanitizer

`build.bat asan` or `sh build.sh asan` builds a version that stops at the first access outside an array
of the simulator itself, with the C++ line. Run the tests with it (`--exe build/asan/cstar.exe`) after every
change of a table or limit.

## 17.4 Rules that keep the system correct

1. An expression leaves one word, a statement none, on every path.
2. On entry of a parsing function `SY` is the first symbol, on exit the one after the last.
3. Every forward jump is patched exactly once.
4. An instruction that blocks sets `PC` back and changes nothing else.
5. Whoever allocates a frame decides who releases it (word B+5 counts the users).
6. Every table has a check before its index is increased.

## 17.5 Three corrected bugs

Each of these was a few lines to correct, and much longer to find. The first two have a test in
`tests/bugs`.

> **Case study: string literals on multicomputers.** Instruction 13 (`str2stk`) copies a
> string literal onto the stack and sets the owner of the copied characters, except for
> the terminating `'\0'`. A process on any processor other than 0 halted when it reached
> the end of the string. The fix is one line in `op_data.cpp`
> (`tests/bugs/b03_StringLiteral.c`).

> **Case study: lost message order.** A stream's reader processor is unknown until its first
> `recv`, so a message sent earlier was timed for the route to processor 0. Later messages
> of the same sender were timed for the shorter route to the real reader and arrived first:
> the reader received 2 3 1. Streams must be FIFO per sender. The fix makes a new message
> arrive no earlier than the sender's previous message still in the stream
> (`tests/bugs/b01_StreamOrder.c`).

> **Case study: a memory leak that changed results.** `SCHEDULE` deletes busy intervals that
> lie in the past. When it found such an interval in the middle of a list, it made the list
> start after it. The earlier intervals were dropped, though they were still busy, and their
> memory was never freed. LeakSanitizer found the leak on Linux. The fix unlinks only the
> stale interval.

# 18. Using this system in a course

| Time | Compiler course | Parallel computing course |
|---|---|---|
| one lecture | Section 2 and the listing of an expression | Section 11.1: what `forall` costs |
| homework | exercises 1–6 | exercises 20–24 |
| one week | corrections of Section 15 | `pow` and an atomic `fetch_add` function (16.1) |
| two weeks | `repeat`, `++` on fields, a real `#define` with priorities | a new topology (28), a scheduling policy |
| a project | constant folding and peephole optimization with measurements (14, 15); a `for` loop without the extra jumps | reduction clause: `forall ... reduce(+: sum)`; work stealing; a race detector |
| a term | a syntax tree and an optimizer between parser and `EMIT`; a back end that translates `CODE` into x86-64, ARM or WebAssembly | a back end that translates `forall` into OpenMP or real CUDA; a timing model of a newer GPU |

**More project ideas**

1. **A cost table.** Every instruction costs 1 time unit. Give floating-point division and the math
   functions realistic costs, and observe how the speedups of the textbook programs change.
2. **Memory contention.** Charge extra time when two processes use the same memory module (the
   address modulo the number of modules) in the same time step.
3. **CUDA streams.** Let copies and kernels in different streams overlap on the GPU's timeline.
4. **A view of the network** in the workbench: draw the topology, and colour each link by the number
   of messages that crossed it.

**How C\* differs from a production compiler**

| C\* | GCC, LLVM/Clang |
|---|---|
| one pass, no tree | syntax tree, then one or more intermediate representations |
| code for a stack machine | SSA form with unlimited virtual registers, then register allocation |
| no optimization | dozens of passes: constant propagation, inlining, vectorization ... |
| linear symbol search, fixed tables | hash tables, memory that grows |
| parallelism only where the programmer writes it, run by its own scheduler | OpenMP, CUDA through run-time libraries; automatic vectorization |
| interpreter | machine code, linker, loader |

The left column is what makes C\* readable in a few weeks. The right column is a list of projects.

**Further reading.** N. Wirth, *Algorithms + Data Structures = Programs* (1976) and *Compiler
Construction* (1996), for the method used here. A. Aho, M. Lam, R. Sethi, J. Ullman, *Compilers: Principles,
Techniques, and Tools*, for the theory. R. Nystrom, *Crafting Interpreters* (free online), whose second
half builds a modern one-pass compiler for a stack machine. B. Lester, *The Art of Parallel
Programming*, for the language and the parallel algorithms.
