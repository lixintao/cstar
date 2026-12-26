# Changes from Dan Evans' version

This edition is based on <https://github.com/dde/cstar>.

## Additions

- CUDA: kernels, launches, shared memory, atomics and shuffles on a model of an NVIDIA Tesla T4;
- the browser workbench (`cstar --gui`): editor, debugger, profile charts, online help;
- the source divided into modules, with comments throughout; the book on the design;
- a test suite with saved outputs (`tests/baseline`), following Dan Evans' regression method;
- C\* in Jupyter notebooks (`jupyter`), an idea of Dan Evans.

## Corrections and smaller changes

Language and compiler:
- parameter lists like `int i, j` (one type for several names), as the textbook writes them;
- a float assigned, passed or returned to an `int` is truncated toward zero, as in C;
  `(int)` casts truncate toward zero;
- `&&` and `||` short-circuit (the right operand is skipped when the left decides);
- float literals such as `1e-3` (lower-case e) and literals beyond the int range;
- struct tags in their own name space (`struct node *next` inside `struct node`);
- pointer indexing `p[i]`, casts between pointer types, arrays passed as `void *`;
- a library function may be declared in two headers (e.g. `abs` in stdlib.h and math.h);
- `new T` and `delete p` work (they compiled to instructions the simulator did not have);
- identifiers longer than 14 characters no longer clash when their first 14 agree
  (`cudaMemcpyHostToDevice` vs. `cudaMemcpyHostToHost`): the compiler stores a short
  hashed form and prints the full name;
- errors in an `#include` file show the file name and its line.

Simulator:
- a float that was never written, or was cleared by `cudaMemset`, reads as 0.0 (it read as the
  last float that the stack word had held);
- messages on a stream are delivered in the order sent, even before the reader's first
  receive; no false deadlock when every processor is in use; string literals no longer
  halt multicomputer programs with a remote-reference error;
- calls return the stack size correctly (deep recursion and nested calls);
- `(bool)` casts no longer fall into the next instruction (an MPI program halted);
- `VARIATION ON`: the random number seed takes effect in the run that asks for it (the speeds
  were drawn before the seed was read, so it took effect one `RUN` late);
- the run report lists messages left unread in streams;
- output lines may be any length; file paths up to 260 characters;
- `MPI_Recv` with a too-small buffer says which message did not fit;
- `MPI_Cart_create` may use fewer processes than exist (the others get `MPI_COMM_NULL`);
- `rand()` gives the same numbers on every system, and `RAND_MAX` matches its range;
- headers are found without copying them next to the program;
- memory errors in the simulator fixed (checked with AddressSanitizer and valgrind);
- simulated memory doubled (8M words) for GPU-sized arrays;
- CUDA kernels on a simulated Tesla T4 (new; Dan's experimental `cuda_runtime.h`, which
  emulated `cudaMalloc`/`cudaMemcpy` with `malloc`/`memcpy`, now just includes `cuda.h`).

The bug numbers of Dan's GitHub issues fixed here: 21, 30, 31/42, 32, 33, 37, 38, 40, 41, 49.

From Dan's releases 2.3 and 2.25 (December 2026), also here:
- `#include "file"` reads C* source, such as a library of functions written earlier
  (`#include <file>` already did); `memcpy`; `#define` before `ARCHITECTURE`;
- the nested-call fix of 2.25 (Dan's tests `tx*.c` pass: `tests/regress/dan_tx*.c`);
- Dan's CUDA programs (`labs/cuda/ch13-evans` of the C* package) with the differences above.
