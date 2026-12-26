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

```
/* Expressions: loads, stores, precedence, conversion. */
int a, b, c;
float x;
main() {
  a = 2;
  b = 3;
  c = a + b * 4;
  x = a;
  cout << c << endl;
}
```

```
        addr   op  name               X     Y
  1  /* Expressions: loads, stores, precedence, conversion. */
  2  int a, b, c;
           0    6  noop               0     0
  3  float x;
           1    6  noop               0     0
  4  main() {
           2   10  jmp                0    33
  5    a = 2;
           3    0  pushstkloc         1     8
           4   24  pushimm            0     2
           5   38  stindstk           0     0
           6  111  pop                0     0
  6    b = 3;
           7    0  pushstkloc         1     9
           8   24  pushimm            0     3
           9   38  stindstk           0     0
          10  111  pop                0     0
  7    c = a + b * 4;
          11    0  pushstkloc         1    10
          12    0  pushstkloc         1     8
          13   34  pushind            0     0
          14    0  pushstkloc         1     9
          15   34  pushind            0     0
          16   24  pushimm            0     4
          17   57  times              0     0
          18   52  add                0     0
          19   38  stindstk           0     0
          20  111  pop                0     0
  8    x = a;
          21    0  pushstkloc         1    11
          22    0  pushstkloc         1     8
          23   34  pushind            0     0
          24   91  stint2real         0     0
          25  111  pop                0     0
  9    cout << c << endl;
          26   89  noswitchon         0     0
          27    0  pushstkloc         1    10
          28   34  pushind            0     0
          29   29  outint             0     2
          30   63  outendl            0     0
          31   90  noswitchoff        0     0
 10  }
          32   33  returnv            0     0
          33   18  getstkfrm          0    30
          34   19  callblk            0     7
          35   31  end                0     0
```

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

```
/* Arrays, structs and pointers: address arithmetic. */
struct point { int px; float py; };
int m[4][5];
struct point p, *q;
main() {
  m[2][3] = 7;
  p.py = 1.5;
  q = &p;
  q->px = m[2][3];
  cout << p.px << endl;
}
```

`cstar -Xsab e03_array.c` prints the tables that the compiler built:

```
Block Table
  Display
  D1 2
  D2 3
Index  LAST LASTPAR PSIZE VSIZE PARCNT
    0     0       0     0     0      0
    1    25       1     0     0      0
    2    32      25     8    31      0
    3     0      32     8     8      0
Symbol Table
Indx Name           Link     Object  Type Ref Nm Lev   Addr   Size Fref FLev PP
  25                  24  PROZEDURE NOTYP   2  1   0     43      0    0    0  0
  26 %POINT            0   STRUCTAG  RECS  28  0   1      2      0    0    0  0
  27 PX                0  COMPONENT  INTS   0  1   1      0      1    0    0  0
  28 PY               27  COMPONENT REALS   0  1   1      1      1    0    0  0
  29 M                26   VARIABLE ARRAY   1  1   1      8     20    0    0  0
  30 P                29   VARIABLE  RECS  28  1   1     28      2    0    0  0
  31 Q                30   VARIABLE  PNTS   1  1   1     30      1    0    0  0
  32 MAIN             31   FUNKTION  INTS   3  1   1      4      1    0    0  0
Array Table
Indx IxTyp ElTyp ERef Low High ElSz Siz
   0 NOTYP NOTYP    0   0    0    0   0
   1  INTS ARRAY    2   0    3    5  20
   2  INTS  INTS    0   0    4    1   5
```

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

```
        addr   op  name               X     Y
  1  /* Arrays, structs and pointers: address arithmetic. */
  2  struct point { int px; float py; };
           0    6  noop               0     0
  3  int m[4][5];
           1    6  noop               0     0
  4  struct point p, *q;
           2    6  noop               0     0
  5  main() {
           3   10  jmp                0    43
  6    m[2][3] = 7;
           4    0  pushstkloc         1     8
           5   24  pushimm            0     2
           6   21  pushaelstkloc      0     1
           7   24  pushimm            0     3
           8   21  pushaelstkloc      0     2
           9   24  pushimm            0     7
          10   38  stindstk           0     0
          11  111  pop                0     0
  7    p.py = 1.5;
          12    0  pushstkloc         1    28
          13   24  pushimm            0     1
          14   15  addint             0     0
          15   87  pushrconst         0     1
          16   38  stindstk           0     0
          17  111  pop                0     0
  8    q = &p;
          18    0  pushstkloc         1    30
          19    0  pushstkloc         1    28
          20   38  stindstk           0     0
          21  111  pop                0     0
  9    q->px = m[2][3];
          22    0  pushstkloc         1    30
          23   34  pushind            0     0
          24   24  pushimm            0     0
          25   15  addint             0     0
          26    0  pushstkloc         1     8
          27   24  pushimm            0     2
          28   21  pushaelstkloc      0     1
          29   24  pushimm            0     3
          30   21  pushaelstkloc      0     2
          31   34  pushind            0     0
          32   38  stindstk           0     0
          33  111  pop                0     0
 10    cout << p.px << endl;
          34   89  noswitchon         0     0
          35    0  pushstkloc         1    28
          36   24  pushimm            0     0
          37   15  addint             0     0
          38   34  pushind            0     0
          39   29  outint             0     2
          40   63  outendl            0     0
          41   90  noswitchoff        0     0
 11  }
          42   33  returnv            0     0
          43   18  getstkfrm          0    32
          44   19  callblk            0     7
          45   31  end                0     0
```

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

```
        addr   op  name               X     Y
  1  /* Control flow: if/else, while, for, break, short-circuit &&. */
  2  int i, n;
           0    6  noop               0     0
  3  main() {
           1   10  jmp                0    74
  4    n = 0;
           2    0  pushstkloc         1     9
           3   24  pushimm            0     0
           4   38  stindstk           0     0
           5  111  pop                0     0
  5    if (n == 0 && i < 5)
           6    0  pushstkloc         1     9
           7   34  pushind            0     0
           8   24  pushimm            0     0
           9   45  cmpeq              0     0
          10  116  andjump            0    15
          11    0  pushstkloc         1     8
          12   34  pushind            0     0
          13   24  pushimm            0     5
          14   47  cmplt              0     0
          15   11  popjmpfalse        0    21
  6      n = 1;
          16    0  pushstkloc         1     9
          17   24  pushimm            0     1
          18   38  stindstk           0     0
          19  111  pop                0     0
          20   10  jmp                0    26
  7    else
          21    6  noop               0     0
  8      n = 2;
          22    0  pushstkloc         1     9
          23   24  pushimm            0     2
          24   38  stindstk           0     0
          25  111  pop                0     0
  9    while (n < 10)
          26    0  pushstkloc         1     9
          27   34  pushind            0     0
          28   24  pushimm            0    10
          29   47  cmplt              0     0
          30   11  popjmpfalse        0    39
 10      n = n * 2;
          31    0  pushstkloc         1     9
          32    0  pushstkloc         1     9
          33   34  pushind            0     0
          34   24  pushimm            0     2
          35   57  times              0     0
          36   38  stindstk           0     0
          37  111  pop                0     0
          38   10  jmp                0    26
 11    for (i = 1; i <= 3; i++) {
          39    0  pushstkloc         1     8
          40   24  pushimm            0     1
          41   38  stindstk           0     0
          42  111  pop                0     0
          43    0  pushstkloc         1     8
          44   34  pushind            0     0
          45   24  pushimm            0     3
          46   48  cmple              0     0
          47   11  popjmpfalse        0    67
          48   10  jmp                0    53
          49    0  pushstkloc         1     8
          50  108  incr               1     1
          51  111  pop                0     0
          52   10  jmp                0    43
 12      if (i == 2) break;
          53    0  pushstkloc         1     8
          54   34  pushind            0     0
          55   24  pushimm            0     2
          56   45  cmpeq              0     0
          57   11  popjmpfalse        0    59
          58   10  jmp                0    67
 13      n += i;
          59    0  pushstkloc         1     9
          60   14  pushfm[T]          0     0
          61    0  pushstkloc         1     8
          62   34  pushind            0     0
          63   52  add                0     0
          64   38  stindstk           0     0
          65  111  pop                0     0
 14    }
          66   10  jmp                0    49
 15    cout << n << endl;
          67   89  noswitchon         0     0
          68    0  pushstkloc         1     9
          69   34  pushind            0     0
          70   29  outint             0     2
          71   63  outendl            0     0
          72   90  noswitchoff        0     0
 16  }
          73   33  returnv            0     0
          74   18  getstkfrm          0    28
          75   19  callblk            0     7
          76   31  end                0     0
```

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

```
        addr   op  name               X     Y
  1  /* switch: the case table. */
  2  int k, r;
           0    6  noop               0     0
  3  main() {
           1   10  jmp                0    38
  4    k = 2;
           2    0  pushstkloc         1     8
           3   24  pushimm            0     2
           4   38  stindstk           0     0
           5  111  pop                0     0
  5    switch (k) {
           6    0  pushstkloc         1     8
           7   34  pushind            0     0
           8   12  switch             0    24
  6      case 1: r = 10; break;
           9    0  pushstkloc         1     9
          10   24  pushimm            0    10
          11   38  stindstk           0     0
          12  111  pop                0     0
          13   10  jmp                0    31
  7      case 2: r = 20; break;
          14    0  pushstkloc         1     9
          15   24  pushimm            0    20
          16   38  stindstk           0     0
          17  111  pop                0     0
          18   10  jmp                0    31
  8      default: r = 0;
          19    0  pushstkloc         1     9
          20   24  pushimm            0     0
          21   38  stindstk           0     0
          22  111  pop                0     0
          23   10  jmp                0    31
          24   13  str2stk            0     1
          25   13  str2stk            0     9
          26   13  str2stk            0     2
          27   13  str2stk            0    14
          28   13  str2stk           -1     0
          29   13  str2stk            0    19
          30   10  jmp                0     0
  9    }
 10    cout << r << endl;
          31   89  noswitchon         0     0
          32    0  pushstkloc         1     9
          33   34  pushind            0     0
          34   29  outint             0     2
          35   63  outendl            0     0
          36   90  noswitchoff        0     0
 11  }
          37   33  returnv            0     0
          38   18  getstkfrm          0    28
          39   19  callblk            0     7
          40   31  end                0     0
```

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

```
        addr   op  name               X     Y
  1  /* A recursive function: frames, arguments, results. */
  2  int fact(int n) {
           0   10  jmp                0    20
  3    if (n <= 1)
           1    0  pushstkloc         2     8
           2   34  pushind            0     0
           3   24  pushimm            0     1
           4   48  cmple              0     0
           5   11  popjmpfalse        0     8
  4      return 1;
           6   24  pushimm            0     1
           7   33  returnv            0     0
  5    return n * fact(n - 1);
           8    0  pushstkloc         2     8
           9   34  pushind            0     0
          10   18  getstkfrm          0    26
          11    0  pushstkloc         2     8
          12   34  pushind            0     0
          13   24  pushimm            0     1
          14   53  sub                0     0
          15   19  callblk           26     8
          16    3  movdspbas          1     2
          17   57  times              0     0
          18   33  returnv            0     0
  6  }
          19   33  returnv            0     0
  7  main() {
          20   10  jmp                0    30
  8    cout << fact(5) << endl;
          21   89  noswitchon         0     0
          22   18  getstkfrm          0    26
          23   24  pushimm            0     5
          24   19  callblk           26     8
          25    3  movdspbas          1     2
          26   29  outint             0     2
          27   63  outendl            0     0
          28   90  noswitchoff        0     0
  9  }
          29   33  returnv            0     0
          30   18  getstkfrm          0    28
          31   19  callblk            0     7
          32   31  end                0     0
```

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

```
/* forall with grouping: process creation. */
int i;
int a[13];
main() {
  forall i = 1 to 12 grouping 4 do
    a[i] = i * i;
  cout << a[12] << endl;
}
```

```
        addr   op  name               X     Y
  1  /* forall with grouping: process creation. */
  2  int i;
           0    6  noop               0     0
  3  int a[13];
           1    6  noop               0     0
  4  main() {
           2   10  jmp                0    33
  5    forall i = 1 to 12 grouping 4 do
           3    0  pushstkloc         1     8
           4   24  pushimm            0     1
           5   24  pushimm            0    12
           6   24  pushimm            0     4
           7    4  clrchnoseq         0     0
           8   75  forgrp-test        0    23
           9   79  findprctb          0     0
  6      a[i] = i * i;
          10   74  forall             0     0
          11   10  jmp                0    22
          12    0  pushstkloc         1     9
          13   73  pushclsr           1     8
          14   21  pushaelstkloc      0     1
          15   73  pushclsr           1     8
          16   73  pushclsr           1     8
          17   57  times              0     0
          18   38  stindstk           0     0
          19  111  pop                0     0
          20  104  ltincr-jmp        12     0
          21   70  procend-forall     0     0
          22   76  forgrp-incr        0     9
          23    5  waitall            0     0
  7    cout << a[12] << endl;
          24   89  noswitchon         0     0
          25    0  pushstkloc         1     9
          26   24  pushimm            0    12
          27   21  pushaelstkloc      0     1
          28   34  pushind            0     0
          29   29  outint             0     2
          30   63  outendl            0     0
          31   90  noswitchoff        0     0
  8  }
          32   33  returnv            0     0
          33   18  getstkfrm          0    28
          34   19  callblk            0     7
          35   31  end                0     0
```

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

| grouping | processes | sequential time | parallel time | speedup |
| ---------------- | ----------------- | ------------------ | ---------------- | --------------- |
| 1 | 13 | 143 | 144 | 0.99 |
| 2 | 7 | 137 | 100 | 1.37 |
| 4 | 4 | 134 | 90 | 1.49 |
| 8 | 3 | 133 | 110 | 1.21 |
| 12 | 2 | 132 | 144 | 0.92 |

## 11.2 A function call as the body

```
        addr   op  name               X     Y
  1  /* forall of a function call: the child evaluates the arguments on the parent's processor. */
  2  int i;
           0    6  noop               0     0
  3  int a[5];
           1    6  noop               0     0
  4  void work(int k) {
           2   10  jmp                0    11
  5    a[k] = self;
           3    0  pushstkloc         1     9
           4    0  pushstkloc         2     8
           5   34  pushind            0     0
           6   21  pushaelstkloc      0     1
           7    8  pushsys            0    19
           8   38  stindstk           0     0
           9  111  pop                0     0
  6  }
          10   32  return             0     0
  7  main() {
          11   10  jmp                0    39
  8    forall i = 1 to 4 do
          12    0  pushstkloc         1     8
          13   24  pushimm            0     1
          14   24  pushimm            0     4
          15   24  pushimm            0     1
          16    4  clrchnoseq         0     0
          17   75  forgrp-test        0    29
          18   79  findprctb          0     0
  9      work(i);
          19   74  forall             0     1
          20   10  jmp                0    28
          21   18  getstkfrm          0    28
          22   73  pushclsr           1     8
          23   78  wakepar            0     1
          24   19  callblk           28     8
          25    3  movdspbas          1     2
          26  104  ltincr-jmp        21     1
          27   70  procend-forall     0     0
          28   76  forgrp-incr        0    18
          29    5  waitall            0     0
 10    cout << a[4] << endl;
          30   89  noswitchon         0     0
          31    0  pushstkloc         1     9
          32   24  pushimm            0     4
          33   21  pushaelstkloc      0     1
          34   34  pushind            0     0
          35   29  outint             0     2
          36   63  outendl            0     0
          37   90  noswitchoff        0     0
 11  }
          38   33  returnv            0     0
          39   18  getstkfrm          0    30
          40   19  callblk            0     7
          41   31  end                0     0
```

When the body of a `forall` or `fork` is a call, `forall` gets the operand 1. The child then
**starts on the parent's processor**, evaluates the arguments there, and moves to its own
processor with `wakepar`, immediately before `callblk`. The reason is the multicomputer: the
arguments are in the memory of the parent's processor, and the new processor could not read them.
The delay of the move is computed from the size of the arguments. This is a small **remote procedure
call**: marshalling is done by the child, and the frame is the message.

## 11.3 fork and join

```
        addr   op  name               X     Y
  1  /* fork and join. */
  2  int x, y;
           0    6  noop               0     0
  3  main() {
           1   10  jmp                0    26
  4    fork
           2  106  seqoff             0     0
  5      x = 10;
           3   79  findprctb          0     0
           4   67  fork               0     0
           5    7  jmpseqon           0    11
           6    0  pushstkloc         1     8
           7   24  pushimm            0    10
           8   38  stindstk           0     0
           9  111  pop                0     0
          10   69  procend-fork       0     0
  6    y = 20;
          11    0  pushstkloc         1     9
          12   24  pushimm            0    20
          13   38  stindstk           0     0
          14  111  pop                0     0
  7    join;
          15   85  join               0     0
  8    cout << x + y << endl;
          16   89  noswitchon         0     0
          17    0  pushstkloc         1     8
          18   34  pushind            0     0
          19    0  pushstkloc         1     9
          20   34  pushind            0     0
          21   52  add                0     0
          22   29  outint             0     2
          23   63  outendl            0     0
          24   90  noswitchoff        0     0
  9  }
          25   33  returnv            0     0
          26   18  getstkfrm          0    28
          27   19  callblk            0     7
          28   31  end                0     0
```

`fork` creates one child; the parent continues at once with `jmpseqon`. Between `seqoff` and
`jmpseqon`, instructions are not counted as sequential time, because a sequential program would
not execute them. `join` waits for one child. The clause `fork [i] ...` gives the child a copy of
`i`, with the mechanism of the forall index. Without it, a loop such as `for (i...) fork f(i);`
has a **race**: the parent may change `i` before the child has read it.

## 11.4 Streams

```
        addr   op  name               X     Y
  1  /* A stream between two processes. */
  2  int stream s;
           0    6  noop               0     0
  3  int v;
           1    6  noop               0     0
  4  main() {
           2   10  jmp                0    25
  5    fork
           3  106  seqoff             0     0
  6      send(s, 42);
           4   79  findprctb          0     0
           5   67  fork               0     0
           6    7  jmpseqon           0    11
           7    0  pushstkloc         1     8
           8   24  pushimm            0    42
           9   66  send               0     1
          10   69  procend-fork       0     0
  7    recv(s, v);
          11    0  pushstkloc         1     8
          12   71  recvch[T]          0     0
          13    0  pushstkloc         1     9
          14   20  swap               0     0
          15   38  stindstk           0     0
          16  111  pop                0     0
  8    join;
          17   85  join               0     0
  9    cout << v << endl;
          18   89  noswitchon         0     0
          19    0  pushstkloc         1     9
          20   34  pushind            0     0
          21   29  outint             0     2
          22   63  outendl            0     0
          23   90  noswitchoff        0     0
 10  }
          24   33  returnv            0     0
          25   18  getstkfrm          0    28
          26   19  callblk            0     7
          27   31  end                0     0
```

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

```
/* A CUDA kernel: launch and thread index. */
#include <cuda.h>
__global__ void square(int *v) {
  int i;
  i = blockIdx.x * blockDim.x + threadIdx.x;
  v[i] = i * i;
}
int *d;
int h[64];
main() {
  cudaMalloc(&d, 64 * sizeof(int));
  square<<<2, 32>>>(d);
  cudaMemcpy(h, d, 64 * sizeof(int), cudaMemcpyDeviceToHost);
  cout << h[63] << endl;
}
```

```
        addr   op  name               X     Y
  1  /* A CUDA kernel: launch and thread index. */
  2  #include <cuda.h>
  3  __global__ void square(int *v) {
           0   10  jmp                0    23
  4    int i;
           1    6  noop               0     0
  5    i = blockIdx.x * blockDim.x + threadIdx.x;
           2    0  pushstkloc         2     9
           3  120  cudaidx            0     3
           4  120  cudaidx            0     6
           5   57  times              0     0
           6  120  cudaidx            0     0
           7   52  add                0     0
           8   38  stindstk           0     0
           9  111  pop                0     0
  6    v[i] = i * i;
          10    0  pushstkloc         2     8
          11   34  pushind            0     0
          12    0  pushstkloc         2     9
          13   34  pushind            0     0
          14  110  add3               1     0
          15    0  pushstkloc         2     9
          16   34  pushind            0     0
          17    0  pushstkloc         2     9
          18   34  pushind            0     0
          19   57  times              0     0
          20   38  stindstk           0     0
          21  111  pop                0     0
  7  }
          22   32  return             0     0
  8  int *d;
          23    6  noop               0     0
  9  int h[64];
          24    6  noop               0     0
 10  main() {
          25   10  jmp                0    61
 11    cudaMalloc(&d, 64 * sizeof(int));
          26    0  pushstkloc         1     8
          27   24  pushimm            0    64
          28   24  pushimm            0     1
          29   57  times              0     0
          30   19  callblk           76     9
          31  111  pop                0     0
 12    square<<<2, 32>>>(d);
          32   24  pushimm            0     2
          33   24  pushimm            0     1
          34   24  pushimm            0     1
          35   24  pushimm            0    32
          36   24  pushimm            0     1
          37   24  pushimm            0     1
          38   18  getstkfrm          0   115
          39    0  pushstkloc         1     8
          40   34  pushind            0     0
          41  119  launch           115     8
          42    3  movdspbas          1     2
 13    cudaMemcpy(h, d, 64 * sizeof(int), cudaMemcpyDeviceToHost);
          43    0  pushstkloc         1     9
          44    0  pushstkloc         1     8
          45   34  pushind            0     0
          46   24  pushimm            0    64
          47   24  pushimm            0     1
          48   57  times              0     0
          49   24  pushimm            0     2
          50   19  callblk           79    11
          51  111  pop                0     0
 14    cout << h[63] << endl;
          52   89  noswitchon         0     0
          53    0  pushstkloc         1     9
          54   24  pushimm            0    63
          55   21  pushaelstkloc      0     1
          56   34  pushind            0     0
          57   29  outint             0     2
          58   63  outendl            0     0
          59   90  noswitchoff        0     0
 15  }
          60   33  returnv            0     0
          61   18  getstkfrm          0   120
          62   19  callblk            0     7
          63   31  end                0     0
```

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

# Reference A. The grammar of C\*

`[x]` optional, `{x}` any number, `a | b` choice, `"x"` a symbol. In parentheses: the function.

```
program       = { definition } EOF                                        (BLOCK, level 1)
definition    = "#include" ( "<" file ">" | "file" )                      (INCLUDEDIRECTIVE)
              | "#define" name constant [ ";" ]                           (CONSTANTDECLARATION)
              | "typedef" type declarator ";"                             (TYPEDECLARATION)
              | "architecture" topology [ "(" constant ")" ] ";"          (OPTIONS)
              | [ "__global__" ] function
              | declaration
topology      = "shared" | "fullconnect" | "line" | "ring" | "mesh2" | "mesh3"
              | "torus" | "hypercube" | "gpu"

function      = type name "(" [ parameter { "," parameter } ] ")"
                ( ";" | "{" { declaration | statement } "}" )             (FUNCDECLARATION,
                                                                           PROCDECLARATION)
parameter     = [ "value" ] type declarator                               (PARAMETERLIST)
declaration   = [ "__shared__" ] type item { "," item } ";"               (VARIABLEDECLARATION)
item          = declarator [ "=" ( expression | "{" constants "}" | string ) ]
declarator    = { "*" | "stream" } name { "[" [ constant ] "]" }          (C_PNTCHANTYP,
                                                                           C_ARRAYTYP)
type          = [ "const" ] ( "int" | "float" | "double" | "char" | "boolean"
              | "void" | "spinlock" | typename | struct )                 (TYPF)
struct        = "struct" [ tag ] "{" { type declarator ";" } "}"
              | "struct" tag                                              (STRUCTTYP)
constant      = charcon | [ "+" | "-" ] ( number | name )
                [ ( "+" | "-" | "*" ) constant ]                          (CONSTANT)

statement     = "{" { declaration | statement } "}"                       (COMPOUNDSTATEMENT)
              | "if" "(" expression ")" statement [ "else" statement ]    (IFSTATEMENT)
              | "while" "(" expression ")" statement                      (WHILESTATEMENT)
              | "do" statement "while" "(" expression ")" ";"             (DOSTATEMENT)
              | "for" "(" [ list ] ";" [ expression ] ";" [ list ] ")"
                statement                                                 (FORSTATEMENT)
              | "switch" "(" expression ")" "{" { "case" constant ":"
                { statement } | "default" ":" { statement } } "}"         (SWITCHSTATEMENT)
              | "break" ";" | "continue" ";"
              | "return" [ expression ] ";"                               (RETURNSTATEMENT)
              | "forall" name "=" expression "to" expression
                [ "grouping" expression ] [ "@" expression ]
                "do" statement                                            (FORALLSTATEMENT)
              | "fork" [ "[" name { "," name } "]" ]
                [ "(" "@" expression ")" ] statement                      (FORKSTATEMENT)
              | "join" ";"
              | "move" stream [ "to" expression ] ";"                     (MOVESTATEMENT)
              | "cin" { ">>" variable } ";"                               (INPUTSTATEMENT)
              | "cout" { "<<" ( expression | string | "endl" ) } ";"      (OUTPUTSTATEMENT)
              | "cout" "." ( "width" | "precision" ) "(" expression ")" ";"
              | procedure "(" [ list ] ")" ";"                            (CALL, STANDPROC)
              | kernel "<<<" grid "," block ">>>" "(" [ list ] ")" ";"    (CALL)
              | [ expression ] ";"
list          = expression { "," expression }                             (COMMAEXPR)

expression    = or [ ( "=" | "+=" | "-=" | "*=" | "/=" | "%=" ) expression
              | "?" expression ":" expression ]                           (ASSIGNEXPRESSION)
or            = and { "||" and }                                          (OREXPRESSION)
and           = comparison { "&&" comparison }                            (ANDEXPRESSION)
comparison    = sum [ ( "==" | "!=" | "<" | "<=" | ">" | ">=" ) sum ]     (BOOLEXPRESSION)
sum           = term { ( "+" | "-" ) term }                               (SIMPLEEXPRESSION)
term          = factor { ( "*" | "/" | "%" ) factor }                     (TERM)
factor        = number | charcon | string
              | name { selector } [ "??" ] [ "++" | "--" ]
              | function "(" [ list ] ")"
              | "(" expression ")" | "(" type ")" factor
              | ( "!" | "-" | "+" | "*" | "&" | "++" | "--" ) factor
              | "sizeof" "(" type ")" | "new" type
              | "self" | "clock" | "myid" | "seqtime"
              | ( "threadIdx" | "blockIdx" | "blockDim" | "gridDim" )
                "." ( "x" | "y" | "z" )                                   (FACTOR)
selector      = "[" list "]" | "." field | "->" field                     (SELECTOR)
```

This is a readable summary. The parsing functions decide in the details; if this grammar and the code
disagree, that is an exercise.

**Predefined procedures:** `send(s, e)`, `recv(s, v)`, `lock(l)`, `unlock(l)`, `delete p`, `duration(n)`,
`seqon`, `seqoff`.

**Keywords**, in the order of `KEY`:

```
#define         #include        architecture    break           case
cin             const           continue        cout            default
do              else            endl            enum            for
forall          fork            function        grouping        if
join            long            move            new             return
short           stream          struct          switch          then
to              typedef         union           unsigned        value
while           __constant__    __device__      __forceinline_  __global__
__host__        __restrict__    __shared__
```

# Reference B. Limits

From `cs_defines.h`. Change a limit there and rebuild.

| Name | Value | Limit of | Change freely |
| ------------------- | ------------------ | ------------------------------------------------------------ | -------------- |
| `TMAX` | 600 | identifiers (TAB) | yes |
| `AMAX` | 150 | array dimensions (ATAB) | yes |
| `CHMAX` | 150 | pointer and stream types (CTAB) | yes |
| `CSMAX` | 60 | cases of one switch | yes |
| `CMAX` | 6000 | instructions (CODE) | yes |
| `RCMAX` | 200 | float constants (CONTABLE) | yes |
| `SMAX` | 1500 | characters of all string literals (STAB) | yes |
| `INITMAX` | 1024 | array initializer values (INITABLE) | yes |
| `LLNG` | 1024 | characters of a source or command line (LINE, LINE2) | yes |
| `LMAX` | 15 | nesting of blocks (DISPLAY) | yes |
| `LOOPMAX` | 15 | nesting of loops and switches (BREAKLOC) | yes |
| `LINELIMIT` | 30000 | source lines (LOCATION); also the output lines of a run | yes |
| `STMAX` | 8000000 | words of simulated memory | yes |
| `PMAX` | 1024 | processors | yes |
| `OPCHMAX` | 30000 | open streams | yes |
| `BUFMAX` | 1000000 | messages in all streams | yes |
| `PIDMAX` | 1000000 | processes created in one run | yes |
| `WORKSIZE` | 30 | words for expression evaluation above the variables of a frame | yes |
| `LINELENG` | 1000000000 | characters of an output line | yes |
| `FILMAX` | 260 | characters of a file path in a command | yes |
| `ALNG` | 14 | significant characters of an identifier (ALFA) | no |
| `NKW` | 43 | keywords (KEY) | no |
| `SYMBOLCNT` | 101 | scanner symbols (enum SYMBOL) | no |
| `ERMAX` | 159 | compile error codes 0..ERMAX-1 (MSG) | no |
| `LIBMAX` | 90 | library functions (LIBFUNC) | no |
| `KMAX` | 10 | digits of an integer constant | no |
| `LONGNMAX` | 2000000000 | largest number in a simulator command | no |
| `BASESIZE` | 8 | words of the prefix of a frame (allocCallFrame) | no |
| `NMAX` | 2147483645 | largest int of a C\* program | no |
| `RTAG` | 2147483646 | S[a] == RTAG: word a holds a float, whose value is RS[a] | no |
| `SHLEV` | LMAX | level of __shared__ variables | no |

# Reference C. Symbols

The values of `SY` (`enum SYMBOL`, `cs_compile.h`), in order:

```
0 INTCON        1 CHARCON       2 REALCON       3 STRNG         4 CINSY
5 COUTSY        6 UNIONSY       7 DEFINESY      8 NOTSY         9 PLUS
10 MINUS        11 TIMES        12 RDIV         13 IMOD         14 ANDSY
15 ORSY         16 OUTSTR       17 INSTR        18 ENDLSY       19 EQL
20 NEQ          21 GTR          22 GEQ          23 LSS          24 LEQ
25 GRSEMI       26 RARROW       27 ADDRSY       28 INCREMENT    29 DECREMENT
30 LPARENT      31 RPARENT      32 LBRACK       33 RBRACK       34 COMMA
35 SEMICOLON    36 RETURNSY     37 PERIOD       38 ATSY         39 CHANSY
40 QUEST        41 DBLQUEST     42 RSETBRACK    43 LSETBRACK    44 NEWSY
45 COLON        46 BECOMES      47 CONSTSY      48 TYPESY       49 VALUESY
50 FUNCTIONSY   51 IDENT        52 IFSY         53 WHILESY      54 FORSY
55 FORALLSY     56 CASESY       57 SWITCHSY     58 ELSESY       59 DOSY
60 TOSY         61 THENSY       62 CONTSY       63 DEFAULTSY    64 MOVESY
65 GROUPINGSY   66 FORKSY       67 JOINSY       68 STRUCTSY     69 BREAKSY
70 SHAREDSY     71 FULLCONNSY   72 HYPERCUBESY  73 LINESY       74 MESH2SY
75 MESH3SY      76 RINGSY       77 TORUSSY      78 GPUSY        79 ERRSY
80 EOFSY        81 INCLUDESY    82 ENUMSY       83 BITCOMPSY    84 BITANDSY
85 BITXORSY     86 BITINCLSY    87 PLUSEQ       88 MINUSEQ      89 TIMESEQ
90 RDIVEQ       91 IMODEQ       92 SHORTSY      93 LONGSY       94 UNSIGNEDSY
95 CULFTSY      96 CURGTSY      97 CUGLBSY      98 ARCHSY       99 CUSHAREDSY
100 CUSKIPSY
```

# Reference D. The instruction set

`[T]` is the word on top of the stack, `[T-1]` the one below. X and Y are the operands. The last column
says which source file emits the instruction. Numbers that are not listed are free.

| Op | Name | Meaning | Executed in | Emitted by |
| ----------- | ------------------------- | ------------------------------------------------------------ | ------------------ | ------------------------------------------------------------ |
| 0 | `pushstkloc` | Push the address DISPLAY[X]+Y of a variable (for assignment or &x). | op_data | declarations.cpp, expressions.cpp, statements.cpp |
| 1 | `pushvar` | Push the word S[DISPLAY[X]+Y]: the value of a simple variable, or the address held by a reference parameter. | op_data | expressions.cpp |
| 3 | `movdspbas` | Rebuild DISPLAY[X+1..Y] from the static links of the current frame (after a call returns into a nested block). | op_data | expressions.cpp |
| 4 | `clrchnoseq` | Start of a forall: no children yet (NUMCHILDREN = 0); the parent leaves sequential mode (SEQON = false). | op_process | statements.cpp |
| 5 | `waitall` | End of a forall: block the parent until all its children have ended (opcode 70 wakes it); back to sequential mode. | op_process | statements.cpp |
| 6 | `noop` | Do nothing. Marks the start of a source line that would otherwise share its code address with the previous line, so breakpoints and profiles can tell them apart. | op_control | expressions.cpp, scanner.cpp |
| 7 | `jmpseqon` | Jump to Y and switch the process back to sequential time accounting. | op_control | statements.cpp |
| 8 | `pushsys` | Built-in value or conversion selected by Y: 5 (char) cast, 10 (int) cast of [T] (truncates toward zero), 19 self (processor number), 20 clock (process time), 21 seqtime, 22 myid (process id), 23 constant 10. | op_data | declarations.cpp, expressions.cpp, statements.cpp, types.cpp |
| 9 | `mpiinit` | Create one process per processor for an MPI program. Emitted by the OPEN command (commands.cpp) in front of the call of main. | op_process | commands.cpp |
| 10 | `jmp` | Jump to Y. | op_control | declarations.cpp, expressions.cpp, statements.cpp |
| 11 | `popjmpfalse` | Pop [T]; jump to Y if it is 0 (false). | op_control | expressions.cpp, statements.cpp |
| 12 | `switch` | Pop the switch value and search the case table at Y (pairs of opcode 13 entries: value, then target); jump to the matching case or the default (X = -1); halt with "case check" if none. | op_control | statements.cpp |
| 13 | `str2stk` | Copy the string literal STAB[X..X+Y-1] into a new memory block, end it with 0, and push its address. (Also used as the entry format of a switch case table, read by opcode 12.) | op_data | expressions.cpp, statements.cpp |
| 14 | `pushfm[T]` | Push S[[T]]: the word at the address on top of the stack. | op_data | expressions.cpp |
| 15 | `addint` | Integer add: [T-1] = [T-1] + [T], pop. | op_arith | expressions.cpp |
| 18 | `getstkfrm` | Allocate a call frame for function TAB[Y] and push its 8-word prefix (allocCallFrame); the arguments are then pushed into it. | op_control | commands.cpp, expressions.cpp, statements.cpp |
| 19 | `callblk` | Call function TAB[X] whose frame (made by 18) starts at T-Y: save the return address, display entry and old frame base, jump to the code. A library function (ADR \< 0) runs EXECLIB instead. | op_control | commands.cpp, expressions.cpp, statements.cpp |
| 20 | `swap` | Exchange [T] and [T-1]. | op_data | stdprocs.cpp |
| 21 | `pushaelstkloc` | Array element address: [T-1] = [T-1] + ([T] - LOW) \* ELSIZE for array ATAB[Y], with a bounds check; pop. | op_data | expressions.cpp |
| 22 | `pushvalue` | Replace the address [T] by the Y words stored there (a struct or array value). | op_data | expressions.cpp |
| 23 | `cpystk[T]>[T-1]` | Copy X words from address [T] to address [T-1] (struct/array assignment); Y = 1 means the destination may be remote (adds communication delay). | op_data | expressions.cpp, stdprocs.cpp |
| 24 | `pushimm` | Push the integer constant Y. | op_data | expressions.cpp, statements.cpp |
| 26 | `cnvi2r` | Convert the integer [T] to float. | op_data | expressions.cpp, statements.cpp |
| 27 | `cin` | cin >> x: read a value of type Y into the variable at address [T]; pop. | op_io | statements.cpp |
| 28 | `outstr` | cout \<\< string: write the 0-terminated string at address [T] (X = 1) or the literal STAB[[T]..] ; pop. | op_io | statements.cpp |
| 29 | `outint` | cout \<\< value of type Y (int, bool, char) using the current width; pop. | op_io | statements.cpp |
| 30 | `setwidth/prec` | Pop [T] into the output width (Y = 1) or precision (setw, setprecision). | op_io | statements.cpp |
| 31 | `end` | End of main: wait for forked children, then finish the run. | op_process | commands.cpp |
| 32 | `return` | Return from a void function (returnFromCall). | op_control | declarations.cpp, statements.cpp |
| 33 | `returnv` | Return from a function; its value [T] goes to the caller. | op_control | statements.cpp |
| 34 | `pushind` | Replace the address [T] by the value stored there. | op_data | expressions.cpp |
| 35 | `not` | Logical not of [T]. | op_arith | expressions.cpp |
| 36 | `negate` | Negate [T] (int or float). | op_arith | expressions.cpp |
| 37 | `outreal` | cout \<\< float [T] with the current width and precision; pop. | op_io | statements.cpp |
| 38 | `stindstk` | Store: S[[T-1]] = [T]; leave the value as the result of the assignment. Y = 1: the destination may be remote (communication delay). | op_data | declarations.cpp, expressions.cpp, stdprocs.cpp |
| 45 | `cmpeq` | [T-1] = ([T-1] == [T]), pop. Compares floats if either is a float. | op_arith | expressions.cpp |
| 46 | `cmpne` | [T-1] = ([T-1] != [T]), pop. | op_arith | expressions.cpp |
| 47 | `cmplt` | [T-1] = ([T-1] \< [T]), pop. | op_arith | expressions.cpp |
| 48 | `cmple` | [T-1] = ([T-1] \<= [T]), pop. | op_arith | expressions.cpp |
| 49 | `cmpgt` | [T-1] = ([T-1] > [T]), pop. | op_arith | expressions.cpp |
| 50 | `cmpge` | [T-1] = ([T-1] >= [T]), pop. | op_arith | expressions.cpp |
| 52 | `add` | [T-1] = [T-1] + [T], pop; checks integer and float overflow. | op_arith | expressions.cpp |
| 53 | `sub` | [T-1] = [T-1] - [T], pop. | op_arith | expressions.cpp |
| 57 | `times` | [T-1] = [T-1] \* [T], pop. | op_arith | expressions.cpp |
| 58 | `intdiv` | Integer division [T-1] / [T], pop; halts on division by zero. | op_arith | expressions.cpp |
| 59 | `intmod` | Integer remainder [T-1] % [T], pop. | op_arith | expressions.cpp |
| 63 | `outendl` | cout \<\< endl. | op_io | statements.cpp |
| 66 | `send` | Send [T] into the stream whose address is [T-1] (stream = value). The message arrives after the communication delay from the sender to the stream's reader (COMMDELAY); pop both. | op_channel | stdprocs.cpp |
| 67 | `fork` | fork (p) statement: create a child process on processor [T] that starts at the next instruction; Y = 1 runs it at once on the parent's processor (the parent waits). X = number of closure parameters. | op_process | statements.cpp |
| 69 | `procend-fork` | End of a forked process: release its frames, report its time to the parent (wakes a parent waiting in join) and terminate. | op_process | commands.cpp, statements.cpp |
| 70 | `procend-forall` | End of a forall child: as 69, and wake the parent (opcode 5) when it is the last child. | op_process | statements.cpp |
| 71 | `recvch[T]` | Receive from the stream whose address is [T]; block (or wait for the message to arrive) if the stream is empty; the message replaces [T]. | op_channel | stdprocs.cpp |
| 73 | `pushclsr` | Push the value of a forall index or fork closure variable (address DISPLAY[X]+Y) copied into the process's own frame prefix. | op_data | expressions.cpp |
| 74 | `forall` | Create the child process for the next group of forall indices on processor [T] (from 79); under it are the address of the index variable, the first index of the group, the last index and the group size. The child gets its own copy of the index range. | op_process | statements.cpp |
| 75 | `forgrp-test` | forall loop test: if index [T-2] > limit [T-1], pop the loop values and jump to Y; checks that the group size [T] > 0. | op_process | statements.cpp |
| 76 | `forgrp-incr` | forall loop step: index [T-2] += group size [T]; jump back to Y while index \<= limit. | op_process | statements.cpp |
| 78 | `wakepar` | A forall child created to run on its parent's processor first (Y = number of parameter words) moves to its own processor and lets the parent continue creating children. | op_process | expressions.cpp |
| 79 | `findprctb` | Push the processor for the next child process (findProcessor: the least loaded processor) for forall/fork without an "@" processor. | op_process | statements.cpp |
| 81 | `pushforindex` | Push the forall index of this process (S[FORINDEX]). | op_data | expressions.cpp |
| 82 | `initarr` | Initialize memory from address [T] with the constants INITABLE[X..Y-1] (an array initializer). | op_data | declarations.cpp |
| 83 | `zeroarr` | Clear X words from address [T] (Y = 2: as floats); pop. | op_data | declarations.cpp |
| 85 | `join` | join statement: wait for one forked child to end (JOINSEM). | op_process | statements.cpp |
| 86 | `testvar` | On a multicomputer, check that the variable at address [T] is local (TESTVAR halts on a remote reference). | op_data | expressions.cpp |
| 87 | `pushrconst` | Push the float constant CONTABLE[Y]. | op_data | expressions.cpp |
| 88 | `realdiv` | Float division [T-1] / [T] (converts ints), pop. | op_arith | expressions.cpp |
| 89 | `noswitchon` | Do not switch processes until 90 (makes a short sequence atomic). | op_control | statements.cpp |
| 90 | `noswitchoff` | Allow process switching again. | op_control | statements.cpp |
| 91 | `stint2real` | Store the int [T] as a float at address [T-1]; result stays on the stack. | op_data | declarations.cpp, expressions.cpp, stdprocs.cpp |
| 92 | `sendri` | As 66, sending the int [T] into a float stream (converted). | op_channel | stdprocs.cpp |
| 93 | `duration` | duration(n): advance the process clock by [T] time units (the process sleeps until then); pop. | op_control | stdprocs.cpp |
| 94 | `tststrm` | Push 1 if the stream at address [T] has a message that has arrived, else 0 (the stream test of an if/while). | op_channel | expressions.cpp |
| 95 | `tststrmind` | As 94 for the stream variable at DISPLAY[X]+Y. | op_channel | expressions.cpp |
| 96 | `tststrmstkind` | As 94 for a stream reached through a reference parameter. | op_channel | expressions.cpp |
| 98 | `copymsg` | Copy the Y-word value at address [T] into a new message block and replace [T] by its address (sending a struct/array on a stream); release the source if it was itself a message block. | op_data | stdprocs.cpp |
| 99 | `new` | new T: allocate Y words (X = 1: a float) and push their address. | op_data | expressions.cpp |
| 100 | `delete` | delete p: release the block that the pointer at address [T] points to and set the pointer to NULL; pop. | op_data | stdprocs.cpp |
| 101 | `lock[T]` | Spinlock acquire on the lock at address [T] (shared memory only): if free, take it and pop; else spin (retry this instruction). | op_process | stdprocs.cpp |
| 102 | `unlock[T]` | Spinlock release of the lock at address [T]; pop. | op_process | stdprocs.cpp |
| 104 | `ltincr-jmp` | Sequential loop inside a forall group: if [T-1] \< [T], increment [T-1] and jump to X. Y = 1: the process is a group representative (runs its first iteration on the parent processor). | op_process | statements.cpp |
| 105 | `blockexit` | Leave a nested block { ... }: release its frame when no child process still uses it, and restore T, B and the display. | op_control | statements.cpp |
| 106 | `seqoff` | Stop counting this process's time as sequential time. | op_control | statements.cpp, stdprocs.cpp |
| 107 | `seqon` | Count this process's time as sequential time again. | op_control | stdprocs.cpp |
| 108 | `incr` | ++/+= X on the variable at address [T]; Y = 0: prefix (result is the new value), Y = 1: postfix (result is the old value). | op_data | expressions.cpp |
| 109 | `decr` | --/-= X on the variable at address [T]; Y as for 108. | op_data | expressions.cpp |
| 110 | `add3` | Pointer arithmetic: [T-1] = base + X \* index (Y says which of [T-1], [T] is the base); pop. | op_data | expressions.cpp |
| 111 | `pop` | Discard [T]. | op_data | declarations.cpp, expressions.cpp, statements.cpp, stdprocs.cpp |
| 112 | `condrel` | Release the Y-word block at address [T] if it is a message block (SLOCATION = -1): a received struct/array that was copied out. | op_data | statements.cpp, stdprocs.cpp |
| 113 | `cpymsg` | As 98 without releasing the source. | op_data | statements.cpp |
| 114 | `boolcast` | (bool) cast: any nonzero [T] becomes 1. | op_arith | expressions.cpp |
| 115 | `move` | move statement: the stream at address [T-1] is read on processor [T] (its messages are delivered there); pop both. | op_channel | statements.cpp |
| 116 | `andjump` | Short-circuit &&: if [T] is false, leave 0 and jump to Y (skip the right operand); else pop and evaluate the right operand. | op_arith | expressions.cpp |
| 117 | `orjump` | Short-circuit \|\|: if [T] is true, leave 1 and jump to Y; else pop. | op_arith | expressions.cpp |
| 119 | `launch` | kernel\<\<\<grid, block>>>(...): run kernel TAB[X] on the simulated GPU. Its frame (made by 18) starts at T-Y; the six launch sizes (grid x, y, z, block x, y, z) lie just below it. Pops the frame and the sizes when the kernel has run. | cuda | expressions.cpp |
| 120 | `cudaidx` | Push threadIdx (Y = 0, 1, 2 for .x .y .z), blockIdx (3-5), blockDim (6-8) or gridDim (9-11) of the GPU thread that executes it. | cuda | expressions.cpp |

# Reference E. Library functions

The number is −ADR of the function in TAB, and its `case` in `EXECLIB` (`library.cpp`, 1–46),
`EXECMPI` (`mpi.cpp`, 50–71) or `EXECCUDA` (`cuda.cpp`, 80–101). Free: 47–49, 72–79, 102 and up.

| No. | Function | Header |
| ----------- | ------------------------------------------------------------ | ---------------- |
| 1 | `int abs(int j)` | math.h |
| 2 | `float fabs(float x)` | math.h |
| 2 | `float fabsf(float x)` | cuda.h |
| 9 | `float ceil(float x)` | math.h |
| 10 | `float floor(float x)` | math.h |
| 11 | `float sin(float x)` | math.h |
| 11 | `float sinf(float x)` | cuda.h |
| 12 | `float cos(float x)` | math.h |
| 12 | `float cosf(float x)` | cuda.h |
| 13 | `float exp(float x)` | math.h |
| 13 | `float expf(float x)` | cuda.h |
| 14 | `float log(float x)` | math.h |
| 14 | `float logf(float x)` | cuda.h |
| 15 | `float sqrt(float x)` | math.h |
| 15 | `float sqrtf(float x)` | cuda.h |
| 16 | `float atan(float x)` | math.h |
| 17 | `void * malloc(int size)` | stdlib.h |
| 18 | `void * calloc(int nmemb, int size)` | stdlib.h |
| 19 | `void * realloc(void * ptr, int size)` | stdlib.h |
| 20 | `void free(void * ptr)` | stdlib.h |
| 21 | `char * strcat(char *str1, char *str2)` | string.h |
| 22 | `char * strchr(char *str1, char c)` | string.h |
| 23 | `int strcmp(char *str1, char *str2)` | string.h |
| 24 | `char * strcpy(char *str1, char *str2)` | string.h |
| 25 | `int strlen(char *str)` | string.h |
| 26 | `char * strstr(char *str1, char *str2)` | string.h |
| 27 | `int isalnum(int c)` | ctype.h |
| 28 | `int isalpha(int c)` | ctype.h |
| 29 | `int iscntrl(int c)` | ctype.h |
| 30 | `int isdigit(int c)` | ctype.h |
| 31 | `int isgraph(int c)` | ctype.h |
| 32 | `int islower(int c)` | ctype.h |
| 33 | `int isprint(int c)` | ctype.h |
| 34 | `int ispunct(int c)` | ctype.h |
| 35 | `int isspace(int c)` | ctype.h |
| 36 | `int isupper(int c)` | ctype.h |
| 37 | `int isxdigit(int c)` | ctype.h |
| 38 | `int tolower(int c)` | ctype.h |
| 39 | `int toupper(int c)` | ctype.h |
| 40 | `void abort(void)` | stdlib.h |
| 41 | `void exit(int status)` | stdlib.h |
| 42 | `div_t div(int n, int denom)` | stdlib.h |
| 43 | `int rand(void)` | stdlib.h |
| 44 | `void *memcpy(void *dst, void *src, int len)` | stdlib.h |
| 45 | `float *fmalloc(int size)` | stdlib.h |
| 46 | `float *fcalloc(int size)` | stdlib.h |
| 50 | `int MPI_Init()` | mpi.h |
| 51 | `int MPI_Finalize()` | mpi.h |
| 52 | `int MPI_Comm_rank(int comm, int * rank)` | mpi.h |
| 53 | `int MPI_Comm_size(int comm, int * size)` | mpi.h |
| 54 | `int MPI_Send(void * buf, int count, MPI_Datatype datatype, int dest, int tag, MPI_Comm comm)` | mpi.h |
| 55 | `int MPI_Recv(void * buf, int count, MPI_Datatype datatype, int source, int tag, MPI_Comm comm, MPI_Status * status)` | mpi.h |
| 56 | `int MPI_Get_count(MPI_Status * status, MPI_Datatype datatype, int * count)` | mpi.h |
| 57 | `int MPI_Barrier(MPI_Comm comm )` | mpi.h |
| 58 | `int MPI_Bcast(void* buffer, int count, MPI_Datatype datatype, int root, MPI_Comm comm )` | mpi.h |
| 59 | `int MPI_Gather(void* sendbuf, int sendcount, MPI_Datatype sendtype, void* recvbuf, int recvcount, MPI_Datatype recvtype, int root, MPI_Comm comm)` | mpi.h |
| 60 | `int MPI_Scatter(void* sendbuf, int sendcount, MPI_Datatype sendtype, void* recvbuf, int recvcount, MPI_Datatype recvtype, int root, MPI_Comm comm)` | mpi.h |
| 61 | `int MPI_Reduce(void* sendbuf, void* recvbuf, int count, MPI_Datatype datatype, MPI_Op op, int root, MPI_Comm comm)` | mpi.h |
| 62 | `int MPI_Allreduce(void* sendbuf, void* recvbuf, int count, MPI_Datatype datatype, MPI_Op op, MPI_Comm comm)` | mpi.h |
| 63 | `int MPI_Iprobe(int source, int tag, MPI_Comm comm, int *flag, MPI_Status *status)` | mpi.h |
| 64 | `int MPI_Cart_create(MPI_Comm comm_old, int ndims, int *dims, int *periods, int reorder, MPI_Comm *comm_cart)` | mpi.h |
| 65 | `int MPI_Cartdim_get(MPI_Comm comm, int *ndims)` | mpi.h |
| 66 | `int MPI_Cart_get(MPI_Comm comm, int maxdims, int *dims, int *periods, int *coords)` | mpi.h |
| 67 | `int MPI_Cart_rank(MPI_Comm comm, int *coords, int *rank)` | mpi.h |
| 68 | `int MPI_Cart_coords(MPI_Comm comm, int rank, int maxdims, int *coords)` | mpi.h |
| 69 | `int MPI_Cart_shift(MPI_Comm comm, int direction, int disp, int *rank_source, int *rank_dest)` | mpi.h |
| 70 | `int MPI_Comm_free(MPI_Comm *comm)` | mpi.h |
| 71 | `float MPI_Wtime()` | mpi.h |
| 80 | `float atomicAdd(void *address, float val)` | cuda.h |
| 81 | `float atomicSub(void *address, float val)` | cuda.h |
| 82 | `float atomicMax(void *address, float val)` | cuda.h |
| 83 | `float atomicMin(void *address, float val)` | cuda.h |
| 84 | `float atomicExch(void *address, float val)` | cuda.h |
| 85 | `float atomicCAS(void *address, float compare, float val)` | cuda.h |
| 86 | `void __syncthreads(void)` | cuda.h |
| 87 | `float __shfl_down_sync(int mask, float var, int delta)` | cuda.h |
| 88 | `float __shfl_up_sync(int mask, float var, int delta)` | cuda.h |
| 89 | `float __shfl_xor_sync(int mask, float var, int laneMask)` | cuda.h |
| 90 | `float __shfl_sync(int mask, float var, int srcLane)` | cuda.h |
| 91 | `int cudaMalloc(void *devPtrAddress, int words)` | cuda.h |
| 92 | `int cudaMemcpy(void *dst, void *src, int words, int kind)` | cuda.h |
| 93 | `int cudaMemset(void *devPtr, int byteValue, int words)` | cuda.h |
| 94 | `int cudaFree(void *devPtr)` | cuda.h |
| 95 | `int cudaDeviceSynchronize(void)` | cuda.h |
| 96 | `float gpu_clock(void)` | cuda.h |
| 97 | `int gpu_sm_count(void)` | cuda.h |
| 98 | `void gpu_trace(int on)` | cuda.h |
| 99 | `void gpu_sample(int blocks)` | cuda.h |
| 100 | `float fmaxf(float a, float b)` | cuda.h |
| 101 | `float fminf(float a, float b)` | cuda.h |

# Reference F. Compile errors

`ERROR(n)`; the last column shows the source files that report it. A message that is only a symbol means that
this symbol was expected.

| No. | Message | Reported in |
| ----------- | -------------------- | ------------------------------------------------------------ |
| 0 | Undefined Identifier | declarations.cpp, expressions.cpp, statements.cpp, symbols.cpp |
| 1 | Multiple Definitions | declarations.cpp, statements.cpp, symbols.cpp |
| 2 | Identifier Expected | declarations.cpp, expressions.cpp, statements.cpp, symbols.cpp |
| 3 | { | statements.cpp |
| 4 | ) | block.cpp, declarations.cpp, expressions.cpp, statements.cpp, stdprocs.cpp |
| 5 | : | expressions.cpp, statements.cpp |
| 6 | Syntax Error | block.cpp, declarations.cpp, expressions.cpp, scanner.cpp, statements.cpp, syntax.cpp |
| 7 | } | statements.cpp |
| 8 | Expression Error | expressions.cpp |
| 9 | ( | block.cpp, expressions.cpp, statements.cpp, stdprocs.cpp |
| 10 | Identifier or Struct | declarations.cpp |
| 11 | Stream Error | declarations.cpp, expressions.cpp |
| 12 | ] | declarations.cpp, expressions.cpp, statements.cpp |
| 13 | Pointer Expected | expressions.cpp |
| 14 | ; | declarations.cpp, statements.cpp, syntax.cpp |
| 15 | Lock Variable required | stdprocs.cpp |
| 16 | Pointer Required | stdprocs.cpp |
| 17 | Boolean Required | expressions.cpp, statements.cpp |
| 18 | Forall Index Type | statements.cpp |
| 19 | Wrong Type | statements.cpp |
| 21 | Number too big | scanner.cpp |
| 22 | Improper Termination | commands.cpp |
| 23 | Type error after Switch | statements.cpp |
| 24 | Illegal character | scanner.cpp |
| 25 | Invalid constant defn | syntax.cpp |
| 26 | Index Type Mismatch | expressions.cpp, statements.cpp |
| 27 | Illegal Index Bound | declarations.cpp |
| 28 | Not an Array | expressions.cpp |
| 29 | Type Identifier Expected | declarations.cpp |
| 30 | Undefined Type Identifier | declarations.cpp |
| 31 | Not a Structure | expressions.cpp |
| 32 | Boolean Type Required | expressions.cpp |
| 33 | Expression Type | expressions.cpp, types.cpp |
| 34 | Integer Type Required | expressions.cpp, stdprocs.cpp |
| 35 | Types | expressions.cpp |
| 36 | Parameter Type | expressions.cpp |
| 37 | Variable Identifier | statements.cpp |
| 38 | String Empty | scanner.cpp |
| 39 | Number of Parameters | expressions.cpp |
| 40 | Type Error | statements.cpp |
| 41 | Architecture Invalid Here | block.cpp |
| 42 | Topology Not Found | block.cpp |
| 43 | Type Error | block.cpp |
| 44 | Variable or Constant | expressions.cpp |
| 45 | Integer Required | statements.cpp |
| 46 | Types Incompatible (=) | declarations.cpp, expressions.cpp |
| 47 | Struct Type Error | statements.cpp |
| 49 | Storage Overflow | commands.cpp |
| 50 | Constant Expected | syntax.cpp |
| 51 | = | statements.cpp |
| 53 | While Expected | statements.cpp |
| 54 | Do Expected | statements.cpp |
| 55 | To Expected | statements.cpp |
| 99 | No Main Parameters Needed | declarations.cpp |
| 100 | No Main Function | commands.cpp |
| 101 | Function Body | block.cpp, statements.cpp |
| 102 | Program Start Error | block.cpp |
| 103 | Stream | expressions.cpp, statements.cpp |
| 104 | } | declarations.cpp, statements.cpp |
| 105 | Parameter Type Error | declarations.cpp |
| 106 | { | declarations.cpp, statements.cpp |
| 108 | Struct Type Expected | declarations.cpp, expressions.cpp |
| 109 | Component Declaration | declarations.cpp |
| 110 | Increment Error | expressions.cpp |
| 111 | Decrement Error | expressions.cpp |
| 113 | Pointer Arithmetic | expressions.cpp |
| 114 | Assignment Error | expressions.cpp |
| 115 | Improper Type | expressions.cpp |
| 116 | Parameter Error | expressions.cpp |
| 117 | Array Parameter | declarations.cpp |
| 118 | Return Type | statements.cpp |
| 119 | Function Return Type | declarations.cpp |
| 120 | Pointer Required | stdprocs.cpp |
| 121 | Type Cast | expressions.cpp |
| 122 | Function within Function | block.cpp |
| 123 | Statement Start | statements.cpp |
| 124 | Case Expected | statements.cpp |
| 125 | Case End | statements.cpp |
| 126 | Integer Required | statements.cpp |
| 127 | @ | statements.cpp |
| 128 | \<\< | statements.cpp |
| 129 | >> | statements.cpp |
| 130 | ' | scanner.cpp |
| 131 | Input Expression Invalid | statements.cpp |
| 132 | \\ | scanner.cpp |
| 133 | Invalid Cout Method | statements.cpp |
| 134 | Integer Required | statements.cpp |
| 135 | , | declarations.cpp, stdprocs.cpp |
| 136 | Initializer Not Allowed | declarations.cpp |
| 137 | Array Type | declarations.cpp |
| 138 | Initializer Type | declarations.cpp |
| 139 | Too Many Values | declarations.cpp |
| 140 | Stream Type Expected | stdprocs.cpp |
| 141 | Types Incompatible | stdprocs.cpp |
| 142 | Recv Parameter Invalid | stdprocs.cpp |
| 143 | Stream Error | expressions.cpp |
| 144 | Shared Memory Not Allowed | block.cpp |
| 145 | MPI Errror | scanner.cpp |
| 146 | MPI Mode Requried | expressions.cpp |
| 149 | File Error | scanner.cpp |
| 150 | Include File Error | scanner.cpp |
| 151 | Improper Use of Void | declarations.cpp |
| 152 | Funct Prototype Mismatch | declarations.cpp |
| 153 | Prototype Duplication | declarations.cpp |
| 154 | No Union Type Allowed | scanner.cpp |
| 155 | No Enumeration Allowed | scanner.cpp |
| 156 | No Bitwise Ops Allowed | scanner.cpp |
| 157 | CUDA Kernel Launch | expressions.cpp |
| 158 | CUDA Built-in Variable | declarations.cpp, expressions.cpp |

# Reference G. Run-time halts

An instruction stops the program by setting `il->PS`. The program then prints "HALT AT line IN PROCESS p
BECAUSE OF" and the message.

| Message | Usual cause | `PS` | Set in |
| ------------------------------------------- | ------------------------------------------------------------ | -------------------- | ------------------------------------------------------------ |
| DIVISION BY 0 | `/` or `%` with a zero divisor | `DIVCHK` | library.cpp, op_arith.cpp |
| INVALID INDEX | an array index outside the bounds | `INXCHK` | op_data.cpp |
| STACK OVERFLOW DURING EXPRESSION EVALUATION | an expression needs more than WORKSIZE words | `STKCHK` | cuda.cpp, library.cpp, mpi.cpp, op_channel.cpp, op_data.cpp, op_process.cpp |
| INTEGER VALUE TOO LARGE | an int result beyond NMAX | `INTCHK` | op_arith.cpp, op_data.cpp |
| TOO MUCH OUTPUT | more than LINELIMIT lines of output | `LINCHK` | op_io.cpp |
| LINE TOO LONG | an output line longer than LINELENG | `LNGCHK` | op_io.cpp |
| READING PAST END OF FILE | cin reads past the end of the input | `REDCHK` | op_io.cpp |
| IMPROPER DATA DURING READ | cin finds something that is not a value of the type | `DATACHK` | op_io.cpp |
| TOO MANY STREAMS OPEN | more than OPCHMAX streams | `CHANCHK` | memory.cpp |
| STREAM BUFFER OVERFLOW | more than BUFMAX messages | `BUFCHK` | mpi.cpp, op_channel.cpp |
| TOO MANY PROCESSES | more than PIDMAX processes | `PROCCHK` | op_process.cpp |
| INVALID PROCESSOR NUMBER | a processor number outside the architecture | `CPUCHK` | op_process.cpp, scheduler.cpp |
| POINTER ERROR | a pointer that is NULL, was released, or is no address | `REFCHK` | cuda.cpp, library.cpp, mpi.cpp, op_data.cpp |
| UNDEFINED CASE | no case for the value of a switch | `CASCHK` | op_control.cpp |
| INVALID CHARACTER | a char outside its range | `CHRCHK` | library.cpp, op_io.cpp |
| STORAGE OVERFLOW | no free block of memory is large enough | `STORCHK` | cuda.cpp, memory.cpp, op_control.cpp, op_data.cpp |
| ILLEGAL GROUP SIZE | a grouping below 1 | `GRPCHK` | op_process.cpp |
| REFERENCE TO A NONLOCAL VARIABLE | multicomputer: use of a variable of another processor | `REMCHK` | execute.cpp |
| USE OF SPINLOCK IN MULTICOMPUTER | lock or unlock on a multicomputer (only shared memory has spinlocks) | `LOCKCHK` | op_process.cpp |
| FAILURE TO CALL MPI_Init() | an MPI call before MPI_Init | `MPIINITCHK` | mpi.cpp |
| FAILURE TO CALL MPI_Finalize() | a process ends without MPI_Finalize | `MPIFINCHK` | op_process.cpp |
| INVALID VALUE OF MPI FUNCTION PARAMETER | a wrong argument of an MPI function | `MPIPARCHK` | mpi.cpp |
| TYPE MISMATCH IN MPI FUNCTION CALL | the MPI type does not fit the message or the variable | `MPITYPECHK` | mpi.cpp |
| TOO MANY VALUES IN THE MESSAGE | a message longer than the receive buffer | `MPICNTCHK` | mpi.cpp |
| MISMATCH IN MPI GROUP COMMUNICATION CALLS | the processes call different collective operations | `MPIGRPCHK` | mpi.cpp |
| FUNCTION NOT FULLY DEFINED | a function that is declared but not defined | `FUNCCHK` | execute.cpp |
| TOO MANY CARTESIAN TOPOLOGY | too many Cartesian communicators | `CARTOVR` | mpi.cpp |
| INVALID STRING | a string without an end | `STRCHK` | library.cpp |
| PROGRAM REQUESTED ABNORMAL TERMINATION | a call of abort | `USERSTOP` | library.cpp |
| FLOATING POINT OVERFLOW | a float result that is infinite or not a number | `OVRCHK` | op_arith.cpp |
| CUDA ERROR | a wrong launch or CUDA call; the line before says why | `CUDACHK` | cuda.cpp |

# Reference H. Options and commands

```
cstar [options] [prog.c]
  -h            help
  -i            start the shell with prog.c opened
  -l            display the listing on the console
  -m            MPI mode
  -Xs -Xb -Xa   print the symbol, block, array tables after compiling
  -Xr           print the float constants and strings
  -Xc           print the code addresses of the functions
  -Xt           trace the instructions during the run
  --gui [--port n] [--no-browser] [prog.c]     the browser workbench
```

| Command | Effect |
| -------------------- | ------------------------------------------------------------ |
| `OPEN filename` | Open and Compile your program source file |
| `RUN` | Initialize and run the program from the beginning |
| `CLOSE` | Close your program source file to allow editing |
| `EXIT` | Terminate the C\* system |
| `LIST = filename` | Change the source program listing file to "filename" |
| `INPUT = filename` | Use "filename" for source program input |
| `OUTPUT = filename` | Use "filename" for source program output |
| `VIEW n:m` | List program source lines n through m |
| `BREAK n` | Set a breakpoint at program line n |
| `CLEAR BREAK n` | Clear the breakpoint from line n |
| `CONTINUE` | Continue program execution after a breakpoint |
| `STATUS p:q` | Display status of processes p through q |
| `STEP n` | Continue execution for n lines in current STEP process |
| `STEP PROCESS p` | Set current STEP process number to p |
| `WRITE p name` | Write out value of variable "name" in process p |
| `TRACE p name` | Make variable "name" a trace variable |
| `CLEAR TRACE m` | Clear the trace from memory location m |
| `DISPLAY` | Display list of breakpoints, trace variables, and alarm |
| `TIME` | Show elapsed time since start of program and since last break |
| `UTILIZATION p:q` | Give utilization percentage for processors p to q |
| `PROFILE p:q t` | Set utilization profile to be generated for processes p to q every t time units |
| `PROFILE OFF` | Turn off profile |
| `ALARM t` | Set alarm to go off at time t |
| `ALARM OFF` | Disable alarm from going off in future |
| `VARIATION ON (OFF)` | Turn variation option on (off) |
| `CONGESTION ON (OFF)` | Turn congestion option on (off) |
| `DELAY d` | Set the basic communication delay to d time units |
| `RESET` | Reset all debugger settings to original default values |
| `MPI ON (OFF)` | Turn Message-Passing Interface mode on (off) |
| `VERSION` | Display information about this version of C\* |
| `SHORTCUTS` | Show a list of shortcuts for frequently used commands |
| `HELP` | Show a complete list of commands |

# Reference I. Source map

Each file and its functions, with the first sentence of the comment in the source.

**`src/common/errors.cpp`**: Compile-time error reporting: ERROR records an error at the current source position, ERRORMSG lists the errors with their meanings, FATAL stops on a full table.

| Function | Purpose |
| ------------------- | ------------------------------------------------------------ |
| `ERRORMSG` | After a compilation with errors: list the error codes that occurred, with their meanings, on the screen and in the listing file. |
| `ERROREXIT` | End the C\* system after a fatal compilation error. |
| `ERROR` | Record compile error N at the current source position: it is marked under the line in the listing (^N) and listed by ERRORMSG at the end. |
| `FATAL` | A compiler table is full (N says which, e.g. 6 = code): report it and stop compiling. |

**`src/compiler/block.cpp`**: C\* compiler: blocks (the program, a function or a struct body).

| Function | Purpose |
| --------------------------- | ------------------------------------------------------------ |
| `IDENTIFY` | OPTIONS helper: look up the word in ID among the ARCHITECTURE keywords WORD[1..NWORDS] and set ol->MYSY to its symbol (ERRSY if it is not one). |
| `OPTIONS` | Compile the ARCHITECTURE declaration that starts a program, e.g. "ARCHITECTURE MESH2(8);": set TOPOLOGY, TOPDIM and HIGHESTPROCESSOR (the number of processors) that the simulator uses for process placement and message delays. |
| `SHAREDDECLARATION` | CUDA: compile "__shared__ type name, ...;". |
| `BLOCK` | Compile a block: the whole program (LEVEL 1) or a function body. |

**`src/compiler/codegen.cpp`**: C\* compiler: code emission.

| Function | Purpose |
| ---------------- | ------------------------------------------------------------ |
| `EMIT` | Append the instruction FCT 0,0 to CODE at LC and advance LC (FATAL when CODE is full). |
| `EMIT1` | Append the instruction (FCT, 0, lB): one operand, in Y. |
| `EMIT2` | Append the instruction (FCT, lA, lB): operands X = lA and Y = lB. |

**`src/compiler/declarations.cpp`**: C\* compiler: declarations.

| Function | Purpose |
| -------------------------------- | ------------------------------------------------------------ |
| `C_ARRAYTYP` | Compile the dimensions "[n][m]..." of an array declaration (recursively, the first index first) and enter each dimension in the array table ATAB; returns the ATAB index AREF and the total size ARSZ in words. |
| `C_PNTCHANTYP` | Compile the "\*" (pointer) and "stream" parts of a declarator: each makes a CTAB entry whose element type is the type so far, so "int \*p" gives a pointer to int. |
| `C_COMPONENTDECLARATION` | Compile one field declaration of a struct and enter it in the symbol table with its offset in the struct. |
| `STRUCTTYP` | Compile a struct type "struct [tag] { fields }": returns its symbol table reference RREF (the chain of fields) and size RSZ in words. |
| `TYPF` | Compile a type specifier (int, float, char, a typedef name, struct ..., enum ...) and return the type TP, its reference RF (into ATAB, BTAB or CTAB) and size SZ. |
| `PARAMETERLIST` | Compile the parameter list of a function definition or prototype and enter each parameter as a local variable (NORMAL = by value, else by reference/array). |
| `FUNCDECLARATION` | Compile a function definition or prototype whose result type was already read; a later definition completes an earlier prototype. |
| `PROCDECLARATION` | Compile a void function (a procedure) declaration. |
| `CONSTANTDECLARATION` | Compile "#define name constant": enter name as a KONSTANT. |
| `TYPEDECLARATION` | Compile "typedef type name;". |
| `GETLIST` | Read the initializer of an array of simple type TP, "{ c, c, ... }" (braces may be nested for several dimensions) or a string literal, and store the constants in INITABLE. |
| `VARIABLEDECLARATION` | Compile a variable declaration statement (a type and its declarators), allocating each variable in the current frame (DX). |

**`src/compiler/expressions.cpp`**: C\* compiler: expressions and function calls.

| Function | Purpose |
| -------------------------- | ------------------------------------------------------------ |
| `RSELECT` | Compile ".field" after a struct value V: find the field and add its offset to the address on the stack; V becomes the field. |
| `PNTSELECT` | Compile "->field" (or \*p) after a pointer V: load the pointer value, then select. |
| `SELECTOR` | Compile the selectors that follow a variable: [index], .field, ->field; each turns the address on the stack into the address of the part. |
| `CHANELEMENT` | V is a stream: make V describe the type of the values it carries. |
| `FACTOR` | Compile a factor: a constant, variable, function call, (expression), cast, unary operator (-, !, \*, &, ++, --), sizeof, new, or a C\* built-in (self, clock, ...). |
| `EXPRESSION` | Compile a full expression (assignments and the comma operator included) and describe its result in X. |
| `LOADVAL` | If X is an address of a simple value on the stack, emit the load (opcode 34) so the stack holds the value. |
| `BASICEXPRESSION` | Compile an expression without the comma operator. |
| `TERM` | Compile a term: factors joined by \*, / and %. |
| `SIMPLEEXPRESSION` | Compile a simple expression: terms joined by + and - (with pointer arithmetic: p + i moves by whole elements). |
| `BOOLEXPRESSION` | Compile a comparison: simple expressions joined by ==, !=, \<, \<=, >, >=. |
| `ANDEXPRESSION` | Compile "a && b && ...": opcode 116 (andjump) skips the rest once a part is false (C short- circuit evaluation). |
| `OREXPRESSION` | Compile "a \|\| b \|\| ...": opcode 117 (orjump) skips the rest once a part is true. |
| `COMPASSIGNEXP` | Compile a compound assignment "x op= y" (+=, -=, \*=, /=, %=, ...). |
| `CONDEXPRESSION` | Compile the rest of "c ? a : b" ; X describes the condition c, already compiled. |
| `ASSIGNEXPRESSION` | Compile "x = y" (and chains such as a = b = 0); a float assigned to an int is truncated (INT_FROM_REAL). |
| `CUDABUILTIN` | CUDA: which built-in variable NAME is: 0 threadIdx, 1 blockIdx, 2 blockDim, 3 gridDim, or -1 for any other name. |
| `CUDALAUNCHSIZE` | CUDA: compile one size of a kernel launch \<\<\<grid, block>>> and push it as three words x, y, z. |
| `CALL` | Compile a call of function TAB[I]: allocate the frame (opcode 18), push each argument (by value or by reference), then call (opcode 19). |

**`src/compiler/main.cpp`**: the C\* system: command-line options and the main program.

| Function | Purpose |
| ------------------ | ------------------------------------------------------------ |
| `usage` | Print the command-line options and exit. |
| `doOption` | Apply one command-line option (for example -m for MPI mode, -Xc to list the code). |
| `cs_error` | Report an error in the command line or a file name and exit. |

**`src/compiler/program.cpp`**: C\* compiler: the predefined names and the whole program.

| Function | Purpose |
| ---------------------- | ------------------------------------------------------------ |
| `ENTER` | Enter a predefined name: identifier X0 of kind X1, type X2, with value, size or number X3. |
| `LIBFINIT` | Record library function number idnum (its EXECLIB case) under the name it has in the include files; GETFUNCID looks it up when a prototype is compiled. |
| `INITCOMPILER` | Reset the compiler before a program is compiled: empty the tables, enter the predefined names (int, float, stream, self, clock, ...) and the library functions. |
| `PROGRAM` | Compile the program file: the ARCHITECTURE declaration, then the global block; on success hand over to the simulator shell (INTERPRET). |

**`src/compiler/scanner.cpp`**: C\* compiler: the scanner (lexical analysis).

| Function | Purpose |
| -------------------------- | ------------------------------------------------------------ |
| `inCLUDEFLAG` | True while the scanner reads an #include file. |
| `INCLUDEPOSITION` | the include file being read and its current line, so that ERROR can show where in a header the error is. |
| `showConsoleList` | Echo the source lines to the screen while compiling (-l option). |
| `eoln` | True at the end of the command line. |
| `OPENINCLUDE` | Open the file named in an #include. |
| `OPENINCLUDEFILE` | Push FILENAME on the include stack and continue reading from it (both #include forms). |
| `INCLUDEDIRECTIVE` | Handle "#include \<name>" or "#include "name"": open the header (in the program folder or the C\* include folder) and read from it until it ends; include files can be nested. |
| `MAINNEXTCH` | Get the next character CH of the program file into CH, reading and listing a new line when the current one is used up. |
| `ALTNEXTCH` | Get the next character CH from the current #include file; at its end return to the file that included it. |
| `NEXTCH` | Get the next source character into CH, from the include file or the program file. inCLUDEFLAG() says which: ALTNEXTCH reads the include file, MAINNEXTCH the program. |
| `FRACTION` | scan the rest of a floating-point literal and convert it with strtod, so that every digit counts and the integer part may exceed the int range. |
| `isoctal` | True for an octal digit. |
| `ESCAPECHAR` | Read the character after a backslash in a char or string literal (\n, \t, \0, \ooo, ...). |
| `INSYMBOL` | The scanner: read the next symbol of the program into SY (with its value in ID, INUM, RNUM or the string table), skipping blanks, comments and preprocessor lines. |

**`src/compiler/statements.cpp`**: C\* compiler: statements.

| Function | Purpose |
| --------------------------- | ------------------------------------------------------------ |
| `STATEMENT` | Compile one statement: dispatch on its first symbol (if, while, for, forall, fork, switch, return, a block, an expression, ...). |
| `COMPOUNDSTATEMENT` | Compile "{ statements }" without local declarations. |
| `FIXBREAKS` | At the end of a loop or switch: patch every break jump of this level to LC1 (break jumps are chained through their Y operands while the target is unknown). |
| `FIXCONTS` | At the end of a loop: patch every continue jump of this level to LC1. |
| `IFSTATEMENT` | Compile if (e) s [else s]. |
| `DOSTATEMENT` | Compile do s while (e);. |
| `WHILESTATEMENT` | Compile while (e) s. |
| `COMMAEXPR` | Compile a list of expressions separated by commas whose values are discarded (the first and third parts of a for statement). |
| `FORSTATEMENT` | Compile for (init; test; step) s. |
| `BLOCKSTATEMENT` | Compile a block statement { declarations statements }: its variables get a frame of their own (released by opcode 105 at the end), so child processes created inside can keep using them. |
| `FORALLSTATEMENT` | Compile "forall i = a to b [grouping g] [@ p] s": the parent creates one child process per group of g indices (opcodes 4, 79, 74, 75, 76) and waits for all of them (opcode 5); each child runs s for its indices and ends with opcode 70. |
| `FORKSTATEMENT` | Compile "fork": create one child process that runs a statement while the parent goes on. |
| `JOINSTATEMENT` | Compile join: wait for one forked child (opcode 85). |
| `RETURNSTATEMENT` | Compile return [e]; (a float returned from an int function is truncated). |
| `BREAKSTATEMENT` | Compile break: a jump whose target FIXBREAKS fills in. |
| `CONTINUESTATEMENT` | Compile continue: a jump whose target FIXCONTS fills in. |
| `MOVESTATEMENT` | Compile "move s [to p];": processor p (default: this one, self) will read stream s, so its messages are delivered there (opcode 115). |
| `COUTMETHODS` | Compile cout.width(n) and cout.precision(n). |
| `OUTPUTSTATEMENT` | Compile cout \<\< e \<\< ... (with setw, setprecision and endl). |
| `CASELABEL` | Compile one "case constant:" label and record it in the case table. |
| `ONECASE` | Compile the statements of one case of a switch. |
| `SWITCHSTATEMENT` | Compile switch (e) { cases }: the cases are compiled first, then a case table of opcode 13 entries that opcode 12 searches at run time. |

**`src/compiler/stdprocs.cpp`**: C\* compiler: the built-in statements and functions of C\*.

| Function | Purpose |
| ------------------- | ------------------------------------------------------------ |
| `STANDPROC` | Compile a call of the built-in procedure N: send/recv on streams, lock/unlock, delete, duration, seqon/seqoff, ... (each becomes one or a few instructions). |

**`src/compiler/symbols.cpp`**: C\* compiler: the symbol tables.

| Function | Purpose |
| ----------------------- | ------------------------------------------------------------ |
| `ENTERBLOCK` | Start a new entry in the block table BTAB for a function or block being compiled. |
| `ENTER` | Enter identifier ID of kind K in the symbol table TAB, in the current block; reports a duplicate declaration (except that a prototype may be completed by its definition). |
| `LOC` | Find identifier ID: search the blocks from the innermost outwards (DISPLAY of the compiler) and return its TAB index (0 and error 0 if undeclared). |
| `ENTERVARIABLE` | Enter the identifier just read as a variable of KIND. |
| `ENTERARRAY` | Add an array dimension with index type TP and bounds L..H to ATAB. |
| `ENTERCHANNEL` | Add an entry to CTAB, the table of pointer and stream types. |
| `TAGNAME` | struct tags live in their own name space, as in C, so "typedef struct qel {...} qel;" is legal. |
| `IS_TYPE_NAME` | true when ID names a type (typedef), found without emitting code or reporting an undefined identifier, unlike LOC. |
| `GETFUNCID` | The library function number (EXECLIB case) of FUNCNAME, or 0 if it is not a library function. |

**`src/compiler/syntax.cpp`**: C\* compiler: syntax checking helpers and constants.

| Function | Purpose |
| ----------------------- | ------------------------------------------------------------ |
| `SKIP` | Error recovery: report error N, then skip symbols until one in FSYS. |
| `TEST` | Error recovery: if the symbol is not in S1, report error N and skip to S1 or S2 (Wirth's method, so one mistake does not cause a cascade of errors). |
| `TESTSEMICOLON` | Expect a semicolon after a statement or declaration. |
| `CONSTANT` | Compile a constant (a literal, a const name, a negative number) and return its type and value in C. |

**`src/compiler/types.cpp`**: C\* compiler: type compatibility and the types of results.

| Function | Purpose |
| -------------------------- | ------------------------------------------------------------ |
| `COMPATIBLE` | True if a value of item W can be assigned to item V (same type, int to float, compatible arrays or pointers). |
| `ARRAY_COMPATIBLE` | True if arrays V and W have the same element type and size. |
| `PNT_COMPATIBLE` | True if pointers V and W point to compatible types (or one is void\*). |
| `INT_FROM_REAL` | true when a value of type Y stored into a destination of type X must first be truncated from float to int (C converts implicitly on assignment, initialization, argument passing and return). |
| `TYPE_COMPATIBLE` | Can a value of type Y be stored into a destination of type X? The table of simple types (X = Y):  equal types; float = int (opcode 91 converts); int = float (INT_FROM_REAL, opcode 8,10 truncates); int = char and char = int (same word). |
| `RESULTTYPE` | The type of the result of \*, / or % on types A and B (int, or float if either is float). |
| `SUMRESULTTYPE` | The type of the result of + or - on types A and B (also pointer + int). |

**`src/interpreter/commands.cpp`**: the C\* simulator shell: reads and executes the commands typed by the user (OPEN, RUN, CONTINUE, STEP, BREAK, TRACE, WRITE, DISPLAY, PROFILE, ...).

| Function | Purpose |
| ------------------------- | ------------------------------------------------------------ |
| `tempListingPath` | tempListingPath -- when the listing file cannot be written where it was asked for (for example the folder is read-only after unzipping), C\* writes it to the temporary folder instead: TMPDIR, TEMP or TMP, else /tmp. |
| `openListing` | openListing -- opens the listing file for writing; on failure falls back to the temporary folder, tells the user, and records the new name. |
| `showCodeList` | Set by -Xc: list the compiled code after compiling. |
| `showBlockList` | Set by -Xb: list the block table after compiling. |
| `showSymbolList` | Set by -Xs: list the symbol table after compiling. |
| `showArrayList` | Set by -Xa: list the array table after compiling. |
| `showRealList` | Set by -Xr: list the float constant table after compiling. |
| `INITCOMMANDS` | Fill the command table: each command name, its abbreviation and its action. |
| `READLN` | Skip the rest of the input line. |
| `CONVERT` | Make the command character CH upper case. |
| `READLINE` | Read the next command line: from prebuf when commands are queued, else from the terminal or the command file. |
| `FREADLINE` | Read a command line from a file or pipe. |
| `GUIREADLINE` | Read a command line in the graphical interface (cstar --gui-child): first report the state to the GUI server (GUIIDLE), then read the line from the pipe. |
| `Ireadline` | Read a command line from a terminal, with line editing and history (Interactive). |
| `Freadline` | Read a command line from a file or pipe into the line buffer. |
| `NEXTCHAR` | Get the next character of the command line into CH (ENDFLAG at its end). |
| `REMOVEBL` | Skip blanks in the command line. |
| `INWORD` | Read the next word of the command line into ID (upper case); false if there is none. |
| `GETNUM` | Read a number from the command line into INUM; false if there is none. |
| `INFNAME` | Read a file name from the command line into FNAME. |
| `EQINFNAME` | Read "= filename" (as in OUTPUT = results.txt) into FNAME. |
| `GETRANGE` | Read "first[:last]" (a range of processors or lines) from the command line. |
| `TESTEND` | Check that the command line has nothing more; else report INVALID COMMAND. |

**`src/interpreter/cuda.cpp`**: the simulated GPU: CUDA kernels in C\*, run on a model of an NVIDIA Tesla T4.

| Function | Purpose |
| --------------------- | ------------------------------------------------------------ |
| `CUDAERROR` | Halt the program with a CUDA error, saying why. |
| `GPURESET` | Called at the start of every run (runtime.cpp): an idle GPU with its clock at 0. |
| `GPUREPORT` | At the end of a run (runtime.cpp): a summary, if the program used the GPU. |
| `ACCESSES` | The memory words the instruction ir of thread pd reads or writes (before it runs). |
| `TOUCHSHARED` | Note that the kernel uses shared word a: occupancy depends on the shared memory a block needs, and the program's __shared__ variables may belong to several kernels. |
| `RESIDENT` | Blocks resident on one SM at a time: limited by threads, blocks and shared memory per SM. |
| `LINES` | Number of different 128-byte lines (4 sectors) in a sorted list of sectors. |
| `WARPMEMORY` | Account for the memory accesses of one warp instruction (all its active threads): coalescing into sectors, caches, bank conflicts. |
| `L2FETCH` | An L2 miss on sector s: DRAM delivers 64 bytes, s and its neighbour, into L2. |
| `DRAMWRITES` | The DRAM writes at the end of a launch: every written 64-byte chunk; a chunk not fully written and not read before must first be read (read-modify-write). |
| `WARPATOMICS` | Atomic operations of one warp instruction: target addresses of the active threads. |
| `ATOMICOP` | The value of a CUDA atomic operation; used by the threads of a kernel and by the host. |
| `CUDANAME` | ------------------------------------------------------------------------------ Running one warp step and one block. ------------------------------------------------------------------------------ |
| `FLUSHOUT` | Execute one step of warp w: the threads at the smallest PC execute its instruction. |
| `COUTOP` | True for the cout instructions (op_io.cpp), which write into the thread's buffer. |
| `WARPSTEP` | The threads of a warp share one program counter on a real GPU. |
| `RUNBLOCK` | Run one thread block until all its threads have returned. |
| `KERNELTIME` | The modelled time of the kernel from the statistics of the simulated blocks. |
| `CUDALAUNCH` | ------------------------------------------------------------------------------ Opcode 119: launch kernel TAB[X]; its frame (made by opcode 18) starts at T - Y and the six launch sizes (grid x, y, z, block x, y, z) are just below the frame's caller T. ------------------------------------------------------------------------------ Steps of a launch |
| `op_cuda` | Opcodes 119 (kernel launch) and 120 (push threadIdx.x ... gridDim.z: Y = 3 \* which + axis). |
| `EXECCUDA` | The CUDA library functions (cuda.h), called from EXECLIB. |

**`src/interpreter/displays.cpp`**: Listings and debugging displays: the code listing with opcode names, the compiler tables, processes, streams and processors.

| Function | Purpose |
| ---------------------- | ------------------------------------------------------------ |
| `nameState` | The name of a process state (for status displays). |
| `nameRdstatus` | The name of a stream read status. |
| `prcsrStatus` | The name of a processor status. |
| `lookupSymx` | Build the table of function code addresses used to name the function that an instruction belongs to. |
| `symtabSearch` | The name of the variable at frame offset Y and level X in function symtabIndex. |
| `lookupSym` | The name of the variable that the instruction at pc refers to (for code listings). |
| `arrayName` | The name of the array described by ATAB[ref]. |
| `dumpInst` | Print instruction CODE[ix]: address, opcode name, operands and what they refer to. |
| `dumpLInst` | Print instruction ix, preceded by the source line numbers that start there. |
| `dumpCode` | Print the whole compiled program (the CODE command and -c option). |
| `dumpSymbols` | Print the symbol table TAB. |
| `dumpArrays` | Print the array table ATAB. |
| `dumpBlocks` | Print the block table BTAB. |
| `dumpReals` | Print the float constant table. |
| `dumpStrings` | Print the string table. |
| `dumpDeadlock` | After a deadlock: show what each blocked process waits for. |

**`src/interpreter/execute.cpp`**: the C\* instruction interpreter: the fetch-execute loop.

| Function | Purpose |
| ------------------------ | ------------------------------------------------------------ |
| `op_missing` | An opcode that no instruction group implements: the compiler never emits one. |
| `showInstTrace` | Turn the instruction trace (each executed instruction) on or off. |
| `CHKVAR` | TRACE command support: if address STKLOC is a traced variable, print the reference with its line, function and process. |
| `TESTVAR` | On a multicomputer every variable lives on one processor (SLOCATION). |
| `allocCallFrame` | Frame prefix (BASESIZE = 8 words) of a function call, relative to the frame base B |
| `returnFromCall` | Steps of a call, for "y = f(3)" |
| `EXECUTE` | Run the program from the current state until it ends, halts with an error, deadlocks or reaches a breakpoint. |

**`src/interpreter/gui_child.cpp`**: the simulator side of the C\* graphical interface (cstar --gui-child).

| Function | Purpose |
| --------------------- | ------------------------------------------------------------ |
| `stdinFilter` | The thread that filters the standard input: from fd `from` to the pipe `to`. |
| `jstr` | ---- JSON helpers ---- |
| `functionOf` | The function a process is in (as the STATUS command finds it). |

**`src/interpreter/library.cpp`**: C\* interpreter: the standard library functions (math.h, stdlib.h, string.h, ctype.h, the C\* timing functions clock/seqtime/duration, ...).

| Function | Purpose |
| ------------------ | ------------------------------------------------------------ |
| `INITCHAN` | Make stream CHID empty and unused. |
| `CHKLEN` | Like CHKLENx; the string must lie in one memory block. |
| `EXECLIB` | Execute library function lID (the negative address of its prototype): math, string, character, memory (malloc/free) and timing functions. |

**`src/interpreter/memory.cpp`**: C\* interpreter: allocation of simulated memory.

| Function | Purpose |
| ------------------- | ------------------------------------------------------------ |
| `FREEBLOCK` | Release the block of simulated memory that starts at ADDR (from malloc, calloc or new). |
| `FIND` | Allocate a free stream (channel) number. |
| `FINDFRAME` | Allocate LENGTH consecutive words of simulated memory (first fit from the free list STHEAD); marks STARTMEM so the block can be released. |
| `RELEASE` | Return LENGTH words at BASE to the free list, merging neighbouring free blocks. |

**`src/interpreter/mpi.cpp`**: C\* interpreter: the MPI functions (mpi.h) of a multicomputer program.

| Function | Purpose |
| ---------------------- | ------------------------------------------------------------ |
| `HOPS` | The number of network links between processors SOURCE and DEST in the ARCHITECTURE. |
| `GRPDELAY` | The time for a collective operation (broadcast, reduce, ...) between lSRC and DEST: a tree over the topology, so it grows with the number of hops and with the fan-out of the network. |
| `CHKBUF` | Check that an MPI buffer of ILEN words at STRLOC lies in one allocated block. |
| `MPIRECVERROR` | before MPI_Recv halts because a message does not fit, show the message (its source, tag, length and type) and what the receive expected, which is what a student needs to find the mismatched send. |
| `GETRANK` | MPI_Cart_rank: the rank of the process at coordinates COOR in Cartesian communicator IROW (wrapping periodic dimensions). |
| `CHKCOMM` | True if COMMCODE is not a valid communicator (MPI_COMM_WORLD or a Cartesian one). |
| `COMMSIZE` | the number of processes in a communicator. |
| `CHKCOLLCOMM` | Like CHKCOMM (true means an invalid communicator), for the collective operations, which every process of the machine must call: they are not supported on a Cartesian communicator smaller than MPI_COMM_WORLD. |
| `EXECMPI` | Execute MPI library function lID (MPI_Init ... |

**`src/interpreter/op_arith.cpp`**: C\* interpreter: arithmetic, comparison and logical operators.

| Function | Purpose |
| ------------------ | ------------------------------------------------------------ |
| `op_arith` | Execute the instruction el.IR (one of the opcodes above) for process CURPR. |

**`src/interpreter/op_channel.cpp`**: C\* interpreter: streams (channels): send, receive, test and move.

| Function | Purpose |
| -------------------- | ------------------------------------------------------------ |
| `op_channel` | Execute the instruction el.IR (one of the opcodes above) for process CURPR. |

**`src/interpreter/op_control.cpp`**: C\* interpreter: jumps, switch, function calls and returns, timing control.

| Function | Purpose |
| -------------------- | ------------------------------------------------------------ |
| `op_control` | Execute the instruction el.IR (one of the opcodes above) for process CURPR. |

**`src/interpreter/op_data.cpp`**: C\* interpreter: loading, storing and addressing data on the stack.

| Function | Purpose |
| ----------------- | ------------------------------------------------------------ |
| `op_data` | Execute the instruction el.IR (one of the opcodes above) for process CURPR. |

**`src/interpreter/op_io.cpp`**: C\* interpreter: console input and output (cin, cout).

| Function | Purpose |
| ---------------- | ------------------------------------------------------------ |
| `OUTF` | fprintf to f (the screen STDOUT or the output file OUTP), or to the CUDA thread's buffer. |
| `OUTC` | fputc to f, or to the CUDA thread's buffer. |
| `op_io` | Execute the instruction el.IR (one of the opcodes above) for process CURPR. |

**`src/interpreter/op_process.cpp`**: C\* interpreter: processes: fork, forall, join, spinlocks, mpi and cuda start-up, program end.

| Function | Purpose |
| -------------------- | ------------------------------------------------------------ |
| `op_process` | Execute the instruction el.IR (one of the opcodes above) for process CURPR. |

**`src/interpreter/runtime.cpp`**: C\* interpreter: starting and ending a run of the program.

| Function | Purpose |
| ---------------------- | ------------------------------------------------------------ |
| `INITINTERP` | Set the simulator options to their defaults once, when the system starts. |
| `INITPROCTAB` | Create the processor table: one entry per processor of the ARCHITECTURE. |
| `FREEPROCTAB` | Release the processor table and the run-time tables of the previous run. |
| `INITIALIZE` | Prepare a RUN: clear the memory and streams, create the processor table and the main process (and one process per processor in MPI mode), reset the clocks. |
| `PRINTSTATS` | At the end of a run: report how it ended and the sequential time, parallel time, speedup, processors used and processes created. |
| `REPORTUNREAD` | at the end of a run, report every stream (channel) that still holds messages nobody received. |
| `ITOB` | C truth value of an int (nonzero is true). |
| `BTOI` | 1 for true, 0 for false. |
| `NUM` | Read a number for a command, asking again (up to 3 times) when it is missing. |
| `RANDGEN` | Pseudo-random number in [0, 1) for VARIATION (processor speed differences); a fixed sequence, so runs are reproducible. |
| `GETLNUM` | The source line number of the instruction at PC (from LOCATION). |

**`src/interpreter/scheduler.cpp`**: the C\* process scheduler and the simulated clock.

| Function | Purpose |
| ----------------------- | ------------------------------------------------------------ |
| `MOVE` | COMMDELAY helper: append to PATH the processors passed when moving from coordinate lSRC to DES along one dimension of a line or mesh; STEP is the distance between two neighbours in processor numbers (1 along a row, TOPDIM along a column). |
| `RMOVE` | COMMDELAY helper: as MOVE on a ring or torus dimension, going the shorter way round. |
| `SCHEDULE` | Congestion model: send one packet along PATH, reserving one time slot on each link; a busy link delays the packet to its next free slot. |
| `COMMDELAY` | The time for a message of LEN words to travel from processor SOURCE to DEST. |
| `TIMEINC` | Charge UNITS time units to the running process: its clock and its processor's clocks advance by UNITS times the processor speed. |
| `ACTIVECOUNT` | The number of processes in the active list. |
| `SLICE` | The scheduler: walk the circular list of active processes and pick the next one to execute an instruction. |
| `findProcessor` | The processor for a new process: an empty one if possible, else one never used, else the least loaded. |

**`src/interpreter/variables.cpp`**: C\* simulator commands that show program variables.

| Function | Purpose |
| ---------------------- | ------------------------------------------------------------ |
| `QUALIFY` | Read the [index], .field and ->field parts of a variable named in a command. |
| `INCRLINE` | Count an output line of a long display; every 200 lines ask whether to continue. |
| `ARRAYWRITE` | Print the elements of an array variable. |
| `RECORDWRITE` | Print the fields of a struct variable. |
| `CHANNELWRITE` | Print the messages waiting in a stream variable. |
| `SCALARWRITE` | Print a simple value (int, float, char, bool). |
| `PNTWRITE` | Print a pointer value. |
| `PARTWRITE` | Print the value of a variable (or part of one) of any type at address START. |
| `WRMPIBUF` | Print the MPI message buffers of processor PNUM. |
| `GETVAR` | Read a variable reference from the command line (WRITE, TRACE) and find its address and type in the current function or the globals. |
