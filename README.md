# C\*: a parallel language, its compiler and a parallel computer simulator

C\* is the small C-like parallel language of Bruce P. Lester's textbook *The Art of Parallel
Programming* (2nd ed.). This repository contains the complete system in readable C++: a
one-pass **compiler**, and a **simulator** that runs the compiled program on a simulated
parallel computer and reports the sequential time, the parallel time and the speedup.

You can use it to

- **learn parallel programming** without a parallel computer: up to 1024 processors, as a
  shared-memory multiprocessor or as a multicomputer (line, ring, mesh, torus, hypercube, full
  network), with `forall`, `fork`, streams, spinlocks and MPI;
- **learn GPU programming**: CUDA kernels run on a model of an NVIDIA Tesla T4;
- **study a real compiler**: scanner, parser, symbol tables, type checking, code generation and
  a stack machine, small enough to read in a course and explained in a book of its own;
- **do projects**: add a statement, an instruction, a network topology or a scheduling policy.

```c
int i, a[41];
main() {
  forall i = 1 to 40 grouping 5 do      /* 8 processes, 5 indices each */
    a[i] = i * i;
  cout << a[40] << endl;
}
```

## Quick start

| System | Build | Program |
|---|---|---|
| Windows (Visual Studio with "Desktop development with C++") | `build.bat` | `build\cstar.exe` |
| macOS (`xcode-select --install`) or Linux (g++) | `sh build.sh` | `build/cstar` |
| any, with CMake | `cmake -S . -B build && cmake --build build` | `build/cstar` |

    build/cstar prog.c          compile and run prog.c
    build/cstar --gui prog.c    open it in the workbench, in your web browser
    build/cstar -i prog.c       open it in the simulator shell (type HELP for the commands)

The **workbench** (`--gui`) has an editor with breakpoints, a console, a debugger for parallel
programs, profile charts and online help. It is served by the simulator itself on 127.0.0.1:
nothing is installed, and nothing leaves your computer.

Programs to try are in `docs/examples` and `tests` (for example `tests/regress/Pipeline.c` and
`tests/cuda`).

## Documentation

| Document | For |
|---|---|
| [The C\* Compiler and Simulator](docs/cstar-compiler-book.md) ([PDF](docs/cstar-compiler-book.pdf), [Word](docs/cstar-compiler-book.docx)) | **how it works and how to change it**: every phase of the compiler, code generation for the parallel constructs, the scheduler, MPI, the GPU model; exercises, worked extensions, and a full reference (grammar, instructions, errors, source map) |
| [User guide](docs/cstar-user-guide.md) | using the shell and the workbench, debugging, measuring performance |
| [Instruction set](docs/opcodes.md) | every instruction of the stack machine |
| [Changes](CHANGES.md) | differences from Dan Evans' version |
| [Credits](CREDITS.md) | who made C\* |

## The source

    C* source --> compiler --> CODE (stack-machine instructions) + symbol tables
                                  |
                  simulator shell --> EXECUTE: scheduler + instruction set
                                         |
                       simulated memory, processors, processes, streams, network, GPU

| Folder | Contents |
|---|---|
| `src/common` | size limits, data shared by compiler and interpreter, error messages |
| `src/compiler` | `scanner`, `block`, `declarations`, `statements`, `expressions`, `stdprocs`, `symbols`, `types`, `syntax` (error recovery), `codegen`, `program`, `main` |
| `src/interpreter` | `execute` (fetch-execute loop), `op_*` (the instructions by kind), `scheduler` (processes, time, network), `memory`, `runtime`, `library`, `mpi`, `cuda` (GPU model), `commands`, `variables`, `displays` (shell and debugger), `gui_*` (workbench) |
| `include` | the header files that C\* programs include |
| `tests` | test programs, `run_tests.py`, and the saved outputs (`baseline`) that every run is compared with |
| `jupyter` | C\* in Jupyter notebooks: the `%%cstar` cell command and a demo |
| `docs` | the documentation, `examples` for the book, and `extensions`: worked changes as patches |
| `tools` | `opcodes.py` (the instruction table), `embed_page.py` (puts the workbench page into the program) |

Every file begins with its purpose, and every function has a comment. The parsing functions
state the grammar rule they implement and the code they generate.

## Tests

    python tests/run_tests.py                       all programs
    python tests/run_tests.py tests/bugs            one folder
    python tests/run_tests.py --update              accept changed outputs as the new baseline

The programs of the textbook, which are further tests, are not in the public repository.
`build.bat asan` and `sh build.sh asan`
build a version that stops at the first memory error in the simulator itself.

## Terms of use: ask before adopting

You are welcome to read this repository, and to build and run C\* for your own study.

**Before adopting it, please obtain the approval of Prof. Lixin Tao, Pace University**, and
**acknowledge the history of the project.** Adopting means using it in a course or a research
project, redistributing it, or basing other work on it. To ask, write to
Prof. Tao at <ltao@pace.edu>.
An acknowledgement can read:

> C\* was created by Bruce P. Lester for *The Art of Parallel Programming*. The C++ version is by
> Dan Evans (<https://github.com/dde/cstar>). This edition is by Lixin Tao, Pace University.

The exact terms are in [LICENSE](LICENSE). Dan Evans' version, on which this one is based, is under
the MIT license ([LICENSE-Dan-Evans.txt](LICENSE-Dan-Evans.txt)), which continues to apply to that
work. The textbook is not part of this repository. See [CREDITS](CREDITS.md) for the full history.

## Contributing

Corrections and proposals are welcome as GitHub issues and pull requests. Start with Section 16 of
the book. Run the tests before and after a change, and add a test program for it. The book is
rebuilt with `python docs/build_compiler_book.py`.
