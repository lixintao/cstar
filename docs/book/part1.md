---
title: "The C\\* Compiler and Simulator"
subtitle: "Design, implementation and reference"
---

# 1. About this book

C\* is a small C-like language for parallel programs, and a system that compiles such a program
and runs it on a *simulated* parallel computer with up to 1024 processors. The whole system is
about 20,000 lines of C++, small enough to read, yet it contains every part of a real language
implementation: a scanner, a parser, symbol tables, a type checker, a code generator, an
abstract machine, a run-time system with processes, messages and locks, a debugger, a GPU model
and a graphical interface.

This book explains how it works, down to the individual functions, and how to change it.

## 1.1 Who should read what

| If you are | Read | You will learn |
|---|---|---|
| in a **compiler course** | Sections 2–10, then 15–17 and the exercises | a complete one-pass compiler for a C subset, with real tables and real generated code |
| in a **parallel computing course** (such as CS610) | Sections 2 and 11–14, then 16 | what `forall`, `fork`, streams, locks and CUDA launches turn into, and how speedup is computed |
| **fixing or extending** C\* | Sections 15–17 and the reference (A–I) | where everything is, how to add a function, statement or instruction, and how to find a bug |
| **teaching** with C\* | Section 18 | a plan of projects, from an hour to a term |

You need to know C and basic data structures. No knowledge of compilers is assumed. The C\*
language itself is described in the textbook, Bruce P. Lester, *The Art of Parallel Programming*, 2nd edition.

**The listings are real.** Every code listing and every table of the reference part is produced
by the compiler, or read from its source, when this book is built
(`docs/build_compiler_book.py`). The example programs are in `docs/examples/`. Compile them
yourself as you read:

```
cstar -i docs/examples/e01_expr.c      open the program in the simulator shell
*CODE                                  list the generated code, line by line
*RUN
```

## 1.2 Where C\* comes from

* **Pascal-S** (Niklaus Wirth, 1970s) is the ancestor of the design: a one-pass compiler for a
  Pascal subset that produces code for a stack machine, and an interpreter of that machine in
  the same program. The names `INSYMBOL`, `TAB`, `BTAB`, `ATAB`, `DISPLAY`, `TEST` and `SKIP`,
  the capital letters and the 14-character names are that heritage.
* **Bruce P. Lester** created C\* and its simulator, written in Pascal, for the textbook. Lester
  added the parallel language (`forall`, `fork`, streams, spinlocks, architectures), the
  processes, the network and the simulated time.
* **Dan Evans**, a colleague of Lixin Tao in the Computer Science Department of Pace
  University, translated the Pascal system into C++ and made it portable to Windows, macOS and Linux. Dan's version, <https://github.com/dde/cstar>, is under the MIT licence, and has continued to
  grow; Vibhav Misra contributed fixes to it. It is the direct base of this one.
* **Lixin Tao** (Pace University) obtained the original system from Bruce Lester for free use in
  teaching, and directed this edition for the course CS610.
* **This edition** (2026) was developed by Lixin Tao with Anthropic's AI assistant Claude: bug
  fixes, the division into modules, the CUDA language and GPU timing model, the browser
  workbench, the tests, and the documentation.

Knowing the history helps when reading the code: a strange-looking construct is often a Pascal
idiom translated word by word (sets as bit sets, arrays that start at 1).

**Using this system.** You may read, build and run it for your own study. Before adopting it in a
course or a project, or redistributing it, obtain the approval of Prof. Lixin Tao, and
acknowledge the history above. See the files `LICENSE` and `CREDITS.md`. The textbook is not
part of the distribution.

## 1.3 Building it

| System | Command | Result |
|---|---|---|
| Windows, Visual Studio with C++ | `build.bat` | `build\cstar.exe` |
| macOS or Linux | `sh build.sh` | `build/cstar` |
| any, with CMake | `cmake -S . -B build && cmake --build build` | `build/cstar` |
| all tests | `python tests/run_tests.py` | the number passed |

# 2. The whole system on one page

```
 prog.c
   |  characters
   v
 scanner      INSYMBOL                 -> symbols: SY, ID, INUM, RNUM
   |
   v
 parser       BLOCK, STATEMENT,        -> looks names up and enters them   TAB BTAB ATAB CTAB
   |          EXPRESSION ...              checks types                     (symbol tables)
   |  EMIT
   v
 CODE[]       instructions of a stack machine: {opcode F, operands X, Y}
   |
   v
 interpreter  EXECUTE                  -> simulated memory S[], RS[]
   |            fetch, execute, count time
   |          SLICE (the scheduler)    -> processes, processors, network
   v
 output, sequential time, parallel time, speedup
```

Compiler and interpreter are one program. `CODE` and the tables stay in memory between them, so
there is no object file, and the debugger can use the symbol tables while the program runs.

| Folder | Contents |
|---|---|
| `src/common` | limits, the tables shared by both halves, error messages |
| `src/compiler` | scanner, parser, code generation |
| `src/interpreter` | instruction set, scheduler, network, MPI, CUDA, debugger, graphical interface |
| `include` | the header files that C\* programs include |

## 2.1 A first program, all the way through

@@src e01_expr

@@code e01_expr

Read the listing by source line. `CODE[2]`, `jmp 33`, is executed first: it skips the bodies of
the functions, because main is started by the last three instructions, 33–35 (Section 10.3).

Line 7, `c = a + b * 4`, shows the principle of a **stack machine**. Operands are pushed; an
operation pops its operands and pushes its result. `T` is the top of the stack:

| Addr | Instruction | Stack afterwards (top at the right) |
|---:|---|---|
| 11 | `pushstkloc 1,10` | &c |
| 12 | `pushstkloc 1,8` | &c, &a |
| 13 | `pushind` | &c, 2 |
| 14–15 | `pushstkloc 1,9`; `pushind` | &c, 2, 3 |
| 16 | `pushimm 4` | &c, 2, 3, 4 |
| 17 | `times` | &c, 2, 12 |
| 18 | `add` | &c, 14 |
| 19 | `stindstk` | 14 (and c = 14 in memory) |
| 20 | `pop` | empty |

Two facts to keep in mind for the rest of the book:

* **A variable is an address first.** `pushstkloc 1,8` pushes the address of the variable at
  offset 8 of the frame of level 1 (the global `a`). `pushind` replaces the address by the
  value. The left side of `=` simply omits the `pushind`.
* **An assignment is an expression.** It leaves its value on the stack, so `a = b = 0` works; a
  statement ends with `pop` to discard the value.

Notice that the compiler needs neither registers nor a register allocator. This is the main
reason why stack code is so popular in teaching compilers, and also in real systems: the Java
virtual machine, .NET's IL, CPython's bytecode and WebAssembly are all stack machines.

### Exercises

1. Predict the code of `a = b = c + 1;`, then check it with `CODE`.
2. Line 8 uses `stint2real` (91) instead of `stindstk` (38). Why must the *store* convert, and
   not the load of `a`?

# 3. The scanner

*Source: `scanner.cpp`; tables in `cs_compile.h` and `INITCOMPILER` (`program.cpp`).*

The scanner turns characters into **symbols** (tokens). The parser calls `INSYMBOL()` whenever
it has used the current symbol. The result is in global variables:

| Variable | Contents |
|---|---|
| `SY` | the kind of symbol, for example `IDENT`, `INTCON`, `PLUS`, `WHILESY` |
| `ID` | a name, upper case, padded with blanks to 14 characters |
| `INUM`, `RNUM` | the value of an integer, character or float constant |
| `SLENG`, `STAB` | the length of a string literal and the table with its characters |

For line 7 the parser sees: `IDENT(C)  BECOMES  IDENT(A)  PLUS  IDENT(B)  TIMES  INTCON(4)
SEMICOLON`.

## 3.1 One character of lookahead

`CH` always holds the next unused character. That one character is enough to recognise every
symbol:

* a letter, `_` or `#` starts a word. The word is looked up in `KEY` by binary search. If found,
  `SY = KSY[k]`; otherwise it is an `IDENT`. The table is sorted, which matters when you add a
  keyword (Section 16.2);
* a digit starts a number. `0x` means hexadecimal, a leading `0` octal; a point or exponent makes
  it a float (`FRACTION`);
* for `<`, `>`, `+`, `=` ... the scanner takes the **longest** operator that matches. `<<<` is
  the start of a CUDA launch, `<<` the output operator, `<` less-than;
* every other character is looked up in the table `SPS`.

Theory calls this a deterministic finite automaton. A tool such as *lex* would generate a
transition table; here the states are positions in the code of `INSYMBOL`. Hand-written scanners
are common in production compilers too (GCC and Clang have one), because they are fast and easy
to extend.

## 3.2 Names

A name is stored in 14 characters (`ALNG`), a limit from the time when all strings in Pascal had
a fixed length. Two long names that differ late, such as `cudaMemcpyHostToDevice` and
`cudaMemcpyHostToHost`, would become equal. `LONGNAME` therefore keeps the first 9 characters of
a longer name and adds `~` and four characters of a **hash** of the whole name. The full spelling
is kept in `SOURCENAMES` for messages. All names are converted to upper case, so `Sum` and `sum`
are the same variable.

## 3.3 Lines, listing and includes

`NEXTCH` delivers the characters. At the end of a line it calls `MAINNEXTCH`, which reads the
next one, writes it to the listing file, and does one more important thing:

```
LOCATION[LNUM] = LC        the code of source line LNUM starts at address LC
```

This one table connects run time with the source. Breakpoints, `STEP`, the line in "HALT AT 7" and
the listings in this book all use it. If a line produced no code, a `noop` is emitted so that a
breakpoint on it has an address.

`#include` pushes the current position on a stack (`iStack`, 10 levels) and reads characters from
the other file (`ALTNEXTCH`), so the parser does not notice any difference. `#define` is **not** a
preprocessor here: it is parsed like a declaration and enters a named constant in the symbol
table. That is simpler and gives good error messages, but there are no macros with arguments.

### Exercises

3. In which order must `INSYMBOL` test `<<<`, `<<=`, `<<`, `<=` and `<` if C\* had all of them?
4. The scanner reports `a & b` as error 156 but accepts `f(&b)`. Find the rule it uses, and an
   expression for which it is wrong.

# 4. The parser

*Source: `block.cpp`, `declarations.cpp`, `statements.cpp`, `expressions.cpp`, `stdprocs.cpp`.*

## 4.1 Recursive descent

The parser is a set of functions, **one for each rule of the grammar** (Reference A). The body
of a function follows its rule from left to right: where the rule has a symbol, the function
checks `SY` and calls `INSYMBOL`; where it has another rule, it calls that function. For

```
while-statement = "while" "(" expression ")" statement
```

the function is, without the error handling and the bookkeeping for `break`:

```
void WHILESTATEMENT(BlockLocal *bl)
{
    INSYMBOL();                             // skip "while"
    if (SY == LPARENT) INSYMBOL(); else ERROR(9);
    LC1 = LC;                               // the test starts here
    EXPRESSION(bl, su, X);                  // emits the code of the test
    if (X.TYP is not BOOLS or INTS) ERROR(17);
    LC2 = LC;
    EMIT(11);                               // popjmpfalse, target not yet known
    if (SY == RPARENT) INSYMBOL(); else ERROR(4);
    STATEMENT(bl, bl->FSYS);                // emits the code of the body
    EMIT1(10, LC1);                         // jmp back to the test
    CODE[LC2].Y = LC;                       // now the target is known
}
```

Parsing, type checking and code generation happen together. That is what **one-pass** means:
when the function returns, the statement is completely translated, and its source text is never
looked at again.

Three conventions make the functions fit together:

1. on entry, `SY` is the first symbol of the construct; on exit, the first symbol after it;
2. the code of an **expression** leaves exactly one word on the stack; the code of a
   **statement** leaves the stack as it found it;
3. the parameter `FSYS` is the set of symbols that may follow the construct (Section 7).

## 4.2 Why this grammar can be parsed this way

Before it calls a function, the parser must know which alternative of a rule applies, by looking
at one symbol. A grammar with this property is called **LL(1)**. In C\* a statement is chosen by
its first symbol (`STATEMENT`). In two places one symbol is not enough:

* **Declaration or statement?** Both can start with a name: `point p;` and `p = 3;`. The parser
  looks the name up. If it is a type, a declaration follows. This is the famous *typedef
  problem* of C: the parser needs the symbol table.
* **Cast or parenthesis?** After `(`, a type name means a cast. The same method decides.

A rule such as `sum = sum "+" term` would make the function call itself forever (left recursion).
The rule is therefore written with a repetition, `sum = term { "+" term }`, and the function has
a loop.

## 4.3 The state of the parser: BlockLocal and BasicLocal

In Pascal, functions can be nested and use the variables of the enclosing function. The C++
translation passes these variables explicitly, as a pointer to a structure. This explains the first
parameter of nearly every function:

* `BlockLocal *bl` is the function being compiled: its nesting level `LEVEL`, the offset of the
  next variable `DX`, its block table entry `PRB`, and the number of enclosing `forall`s `FLEVEL`;
* `BasicLocal *bx` is the expression being compiled: the right operand `Y` and the operator `OP`.

The comments in `cs_block.h` and `cs_basic.h` describe every field.

### Exercises

5. Draw the tree of function calls for `while (i < n) i++;`.
6. Which function would you change to make the parentheses of `while` optional, and why would
   the grammar become ambiguous without another keyword?

# 5. The symbol tables

*Source: `symbols.cpp`; records in `cs_compile.h` and `cs_global.h`.*

@@src e03_array

`cstar -Xsab e03_array.c` prints the tables that the compiler built:

@@tables e03_array

(The first 25 rows, the predefined names such as `INT` and `SEND`, are omitted.)

**TAB**, one row per name:

| Column | Meaning |
|---|---|
| Link | the previous name of the same block (0 ends the chain) |
| Object | what it is: KONSTANT, VARIABLE, TYPE1 (a type name), PROZEDURE (a void function), FUNKTION, COMPONENT (a field), STRUCTAG |
| Type, Ref | the type, and for a structured type the row that describes it: ATAB for an array, BTAB for a function, CTAB for a pointer or stream, TAB (the last field) for a struct |
| Nm | "normal": 1 if the variable's word holds the value, 0 if it holds the address (a reference parameter) |
| Lev, Addr | the nesting level and the offset in the frame; together the address `(level, offset)` that the code uses. For a function, Addr is the code address |
| Size | the size in words |
| FLev | is it a `forall` index? (Section 11) |

Follow the example: `M` (row 29) is an ARRAY with Ref 1. ATAB row 1 has indices 0..3, and its
elements are again ARRAYs, described by row 2: indices 0..4 of INTS. An element of `M` has 5
words, all of `M` 20. The variable `P` follows at address 8 + 20 = 28. The struct's fields are
the chain 28 → 27, with offsets 0 and 1 in the struct. The first free address is 8, because each
frame starts with 8 words of bookkeeping (`BASESIZE`, Section 10).

Every type has size 1. A word of the simulated machine holds an `int`, a `char`, a `float` or an
address; there are no bytes. This makes pointer arithmetic and `sizeof` simple.

## 5.1 Scopes

**BTAB** has one row per block; `LAST` is the newest name of the block. **DISPLAY** is the stack of
blocks that are open now: `DISPLAY[1]` the globals, `DISPLAY[2]` the current function, and so on.

`LOC(name)` searches the chain of the innermost block, then the next outer one, until it finds the
name. This implements **static scoping**: an inner declaration hides an outer one. At the end of a
block, `LEVEL` goes down, and its names are no longer found, although their rows remain (the
debugger needs them).

A neat detail is the **sentinel**: before the search, `LOC` stores the name in row 0, where each
chain ends. The loop then needs no test for the end of the chain.

`ENTER` adds a name. It first searches the innermost block only, and reports error 1, "Multiple
Definitions", if the name is already there.

## 5.2 Recursive structs

In `struct node { int v; struct node *next; };` the type `node` is used before it is complete. While
the fields are being compiled, the tag's `REF` is a *negative* number that identifies it. Pointers to
the struct copy this number into CTAB. After the closing brace the compiler replaces every such
entry by the final `REF`. This is a second kind of backpatching: in the tables instead of the code.

### Exercises

7. Why must the names of a block be linked in a chain at all? Could `LOC` search TAB from the last
   row down to 0? (Think of the names of finished functions.)
8. Replace the linear search in `LOC` by a hash table. What must happen at the end of a block?
   Measure the compile time of a program with 500 names before and after.

# 6. Types

*Source: `types.cpp`; the type enum is `TYPES` in `cs_global.h`.*

A type is a pair `(TYP, REF)`. The parsing functions return it for each expression in an `ITEM`:

```
struct ITEM { TYPES TYP; INDEX REF; long SIZE; bool ISADDR; };
```

`ISADDR` tells whether the word on the stack is the *address* of the value or the value itself.
C calls these *lvalue* and *rvalue*. `FACTOR` cannot know which one its caller needs. For a
variable it pushes the address and returns `ISADDR = true`. A caller that needs the value calls
`LOADVAL`, which emits `pushind`. An assignment keeps the address, and `&x` is the address
without any further code.

Three functions answer all questions about types:

| Function | Question | Rule |
|---|---|---|
| `RESULTTYPE(a, b)` | what is the type of `a + b`? | float if one of them is float, else int; int with char gives char (see exercise 10); two chars are an error |
| `COMPATIBLE(x, y)` | are these the same type? | structurally: arrays with the same bounds and compatible elements, pointers to compatible types; structs only if they are the same declaration |
| `TYPE_COMPATIBLE(x, y)` | may y be assigned to x? | equal types; also int to float, float to int (truncated), and int and char both ways |

**Conversions.** An `int` operand of a float operation is not converted by the compiler: a word
knows at run time whether it is a float (`S[a] == RTAG`, Section 12.1), and the arithmetic
instructions convert when needed (`ISREAL`). Only *stores* convert, because a variable must keep
its declared type: `stint2real` for float = int, and `pushsys 10` for int = float. The machine is
thus dynamically typed inside, while the language is statically typed. Real machines have
different instructions for ints and floats, and a real compiler would emit the conversion.

### Exercises

9. Find the code for `x = 1; i = x + 1.5;` with int `i` and float `x`, and explain each conversion.
10. `RESULTTYPE` has a defect that affects `int * char`. Read Section 15, item 1, and correct it.

# 7. Syntax errors and recovery

*Source: `syntax.cpp`, `errors.cpp`.*

A compiler that stops at the first error is annoying, and one that continues blindly reports
nonsense. C\* uses the method of Wirth's compilers, **panic mode with follow sets**:

```
TEST(S1, S2, n)      if SY is not in S1: report error n,
                     then skip symbols until one is in S1 or S2
```

Each parsing function receives in `FSYS` the symbols that can follow its construct *in the
present context*. It adds the symbols that follow each of its own parts before it calls the
function for this part. In `WHILESTATEMENT`, `EXPRESSION` is called with `FSYS + { ")" }`. If the
expression contains garbage, the parser skips to the `)` and goes on as if nothing had happened.
But if the `)` is missing too, it stops at a symbol that some outer construct is waiting for, for
example `;` or `}`, and does not run away to the end of the file.

The sets are C++ `bitset`s (`SYMSET`), so union and test are cheap. `INITCOMPILER` fills the
constant ones: `STATBEGSYS` is the set of symbols that can start a statement, `DECLBEGSYS` a
declaration, `FACBEGSYS` a factor.

Three rules keep the messages useful: only the first error of a line is shown; after 10 errors the
compiler gives up; and an expression with an error gets the type `NOTYP`, for which no further
message is produced. When a table is full, `FATAL` ends the compilation at once.

### Exercises

11. Compile a program with `if (a > ) b = 1;`. Which symbols are skipped? Change the `FSYS` passed
    to `EXPRESSION` and see how the messages become worse.
12. Error 14 for a missing `;` points to the *next* symbol, often on the next line. Change the
    compiler so that it points to the end of the previous symbol.
