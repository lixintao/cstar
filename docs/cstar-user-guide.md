---
title: 'Using C\* 2027: A Step-by-Step Guide'
subtitle: 'CS610 Parallel Computing, Pace University: installing C\*, the graphical workbench, debugging, performance tools and online help'
lang: en
---

# About this guide

C\* is the parallel programming language of our textbook, Bruce P. Lester's *The Art of
Parallel Programming* (2nd ed.). The C\* *simulator* runs your C\* programs on a simulated
parallel computer and tells you how fast they would run on it. You will use it for every
project in CS610.

This guide shows you, step by step, how to:

1. install C\* on Windows, macOS or Linux and check that it works (section 1);
2. run a program from the terminal (section 2);
3. use the new **graphical workbench**: edit, compile and run in your web browser (section 3);
4. **debug** a parallel program: breakpoints, stepping, watching variables, deadlocks (section 4);
5. **measure performance**: speedup, efficiency, Amdahl's law, utilization charts (section 5);
6. find answers in the **online help** (section 6).

Section 7 lists the accessibility features, section 8 answers common problems, and
section 9 is a one-page quick reference.

**How to read it.** Do sections 1 to 3 in your first week. Read sections 4 and 5 before
Project 2, which asks you to use the debugging and performance tools.

**Accessibility of this guide.** The guide comes as a web page (HTML), a PDF and a Word file
with the same content. Every figure has a text description, and everything the figures show
is also explained in the text, so you never need to see a figure to follow a step. Every mouse
action has a keyboard alternative, given next to it in the form *(key: F5)*.

**Credits.** The installation checks and the first-run walkthrough of sections 1 and 2 are
adapted from Dan Evans' *Installing and Running C\* Quickstart* (2021–2025). Dan Evans also
translated the original simulator into C++, the basis of C\* 2027. The sample programs in
`examples/first-programs` come from that distribution.

# 1. Install C\*

## 1.1 What you need

- A computer with Windows 10 or 11, macOS 11 (Big Sur) or later on an Apple-silicon (M1–M4)
  or Intel Mac, or 64-bit Linux.
- A web browser (Chrome, Edge, Firefox or Safari) for the graphical workbench.
- A plain-text editor if you do not use the workbench's editor (Notepad, TextEdit in plain-text
  mode, VS Code). Do not use a word processor such as Word: it adds formatting that the
  compiler cannot read.

## 1.2 Unzip the package

1. Download `cstar.zip` from the Week 1 section of the course site.
2. Unzip it into a folder whose path is short and has no special characters, for example
   `C:\cstar` on Windows or `~/cstar` (your home folder) on a Mac.
3. Open a terminal **in that folder**:
   - **Windows:** open the folder in File Explorer, click the address bar, type `powershell`
     and press Enter.
   - **macOS:** in Finder, right-click (Control-click) the `cstar` folder and choose
     **Services > New Terminal at Folder**. (If you do not see it, open Terminal and type
     `cd ` followed by a space, drag the folder onto the Terminal window, and press Enter.)
   - **Linux:** right-click in the folder and choose **Open in Terminal**.
4. List the folder to check the installation: type `dir` (Windows) or `ls -l` (macOS, Linux)
   and press Enter.

You should see these files and folders:

| Name | What it is |
|---|---|
| `cstar.exe` | the simulator for Windows |
| `cstar-mac` | the simulator for macOS (one program for Apple-silicon and Intel Macs) |
| `cstar-linux` | the simulator for 64-bit Linux |
| `stdlib.h`, `math.h`, `string.h`, `ctype.h`, `mpi.h`, `cuda.h`, `cuda_runtime.h` | C\* header files: keep them next to the simulator |
| `README.txt` | a short version of this guide |
| `MAC-START-HERE.txt` | Mac only: how to allow C\* to run |
| `Using-Cstar-2027.pdf`, `.html`, `.docx` | this guide |
| `GUI_first_steps.mp4` | a 4-minute video tour of the workbench |
| `examples/` | textbook programs (rank sort, Jacobi, N-body, ...) and `first-programs/` |
| `cuda-labs/`, `ml-labs/` | the GPU module's labs (used in weeks 12–13) |

## 1.3 macOS only: allow the simulator to run

macOS blocks programs downloaded from the internet that are not signed by a registered Apple
developer. C\* is free courseware and is not signed, so you allow it yourself, **once**. The same steps
are in `MAC-START-HERE.txt`.

1. In the Terminal window of section 1.2, step 3, type these two lines, and press Enter after each:

        chmod +x cstar-mac
        xattr -c cstar-mac

   The first line makes the file a program that can run. The second removes the block, for this one
   file only. Both print nothing when they work.
2. Start C\*:

        ./cstar-mac examples/RankSort.c

   You should see `RankSort.c Successfully Compiled` and, at the end, `SPEEDUP:   97.10`.

If something else happens:

| What you see | What to do |
|---|---|
| a window: "cstar-mac" Not Opened, or Apple could not verify it, or its developer cannot be verified | click **Done** or **Cancel**, *not* **Move to Trash**; then do step 1 |
| `No such file or directory` | Terminal is in another folder: repeat section 1.2, step 3 |
| `permission denied` | type the `chmod` line again |
| `killed` | type the `xattr` line again; if it stays, unzip a fresh copy and repeat step 1 |
| Terminal asks for access to your Desktop, Documents or Downloads folder | click **Allow** |
| `cstar-mac` has disappeared | it was moved to the Trash: unzip the package again and do step 1 |

If the block remains, try to start C\* once more, then open **System Settings > Privacy & Security**, scroll
down to the message about `cstar-mac`, and click **Open Anyway**. A Mac managed by an employer
or school may not allow this; use another computer, or ask its IT department.

Start C\* from Terminal, not by double-clicking it. After a newer version of the package, do step 1 again.
Use these commands only for programs whose source you trust, such as this package from the course site.

You do **not** need Rosetta: `cstar-mac` runs natively on both Apple-silicon and Intel Macs.

**Linux only:** type `chmod +x cstar-linux` once.

## 1.4 Check that it works

Type the line for your system and press Enter:

| System | Command |
|---|---|
| Windows | `.\cstar.exe examples\first-programs\SumFloatRandom.c` |
| macOS | `./cstar-mac examples/first-programs/SumFloatRandom.c` |
| Linux | `./cstar-linux examples/first-programs/SumFloatRandom.c` |

The program adds ten random numbers. You should see:

```
SumFloatRandom.c Successfully Compiled

To View a Complete Program Listing, See File LISTFILE.TXT
values[   1] =  0.4100
values[   2] =   4.670
   ... (eight more values)
values[  10] =   4.640
sum =   44.97

SEQUENTIAL EXECUTION TIME: 631
PARALLEL EXECUTION TIME: 631
SPEEDUP:    1.00
NUMBER OF PROCESSORS USED: 1
NUMBER OF PROCESSES CREATED: 1
TERMINATE C* SYSTEM
```

The numbers are the same on every computer: C\* 2027's random-number generator gives the
same sequence on Windows, macOS and Linux. The last five lines are the **performance
report** that ends every run. This program has no parallel part, so the speedup is 1.00.

In the rest of this guide, `cstar` stands for `.\cstar.exe` (Windows), `./cstar-mac` (macOS)
or `./cstar-linux` (Linux). Paths are written with `/`; on Windows type `\` instead.

# 2. Run C\* from the terminal

The terminal interface is the simulator of Appendix C of the textbook. It works with screen
readers and over remote connections, and every command in it also works in the workbench's
console.

## 2.1 Three ways to start

| Command | What it does |
|---|---|
| `cstar prog.c` | compile and run `prog.c`, print the report, and exit |
| `cstar` | start the interactive simulator (the `*` prompt) |
| `cstar -i prog.c` | compile `prog.c`, then give you the `*` prompt to run and debug it |
| `cstar --gui prog.c` | open `prog.c` in the graphical workbench (section 3) |
| `cstar -h` | list all the options |

Other options: `-m` turns on MPI mode, `-l` prints the program listing on the screen.

## 2.2 An interactive session

Start `cstar` with no file. It prints a banner and the prompt `*`:

```
                          C* COMPILER AND
                 PARALLEL COMPUTER SIMULATION SYSTEM
                  C* 2027 (VER. 2.3c++, CS610 edition)

  Basic Commands:
    *OPEN filename - Open and Compile your program source file
    *RUN - Initialize and run your program from the beginning
    *CLOSE - Close your program source file to allow editing
    *EXIT - Terminate this C* System
    *HELP - Show a complete list of commands
*
```

Now type these commands, pressing Enter after each one. Commands can be shortened to their
first letter, as shown in brackets.

1. `OPEN examples/first-programs/SumFloatRandom.c` (`o`): compiles the program. The answer is
   `Successfully Compiled`, or a list of errors (section 4.1).
2. `RUN` (`r`): runs it from the beginning. Output from `cout` appears on the screen, and
   `cin` reads what you type.
3. `RUN` again runs it again from the start.
4. `EXIT` (`e`): leaves the simulator. If you do not see the `*` prompt after a run, press
   Enter once.

## 2.3 The edit–compile–run cycle

1. Write or change your program in a text editor and save it.
2. In the simulator, `OPEN` it. If there are errors, fix them in the editor, save, and `OPEN`
   it again.
3. `RUN` it.
4. To change it again: `CLOSE` it, edit and save, then `OPEN` it again.

After every successful compilation, the file `LISTFILE.TXT` in the current folder holds a
listing of the program with line numbers. `HELP` lists all the commands, and `SHORTCUTS`
lists their one-letter forms. Section 9 summarises them.

# 3. The graphical workbench

The workbench is new in C\* 2027. It puts an editor, the console, a debugger, performance
charts and the help in one window of your web browser. It runs entirely on your computer:
the simulator itself serves the page, only to your own computer, and nothing is sent over the
internet.

## 3.1 Start it

In the terminal, in the `cstar` folder, type:

    cstar --gui examples/RankSort.c

Your web browser opens the workbench with the program loaded. The terminal shows the address
of the page, for example `http://127.0.0.1:8610/?t=5c1e...`. If the browser does not open
by itself, copy that whole address into the browser. **Keep the terminal window open** while
you work. To end, press **Quit** in the page, or Ctrl+C in the terminal.

`cstar --gui` without a file opens an example; open your own with **Open** *(key: Ctrl+O)*.

## 3.2 A tour of the window

![Figure 1. The workbench after running RankSort.c.](user-guide-images/02-console.png){alt="The C* workbench after running RankSort. The toolbar is at the top. The left half is the editor, showing the C* program with line numbers. The right half shows the Console tab with the program's output and the performance report: sequential time 362,745, parallel time 12,524, speedup 28.96, 101 processors used."}

The window has three parts:

- **The toolbar** (top), from left to right: the file name; **Open**, **New** and **Save**;
  **Compile**, **Run**, **Continue**, **Step** and **Stop**; the **Profile** switch with its
  interval; the **MPI** switch; the **status** (for example *compiled*, *running*, *stopped at
  line 20*, *finished*); **AA** (text size); **Help**; **Quit**.
- **The editor** (left): your program with line numbers. Click a line number to set a
  breakpoint (section 4).
- **The side panel** (right) with four tabs: **Console** (output, input and commands),
  **Debug** (processes and variables), **Profile** (performance) and **Help**. Switch tabs with
  *Alt+1* to *Alt+4* (on a Mac, *Option+1* to *Option+4*). Drag the bar between the editor and
  the panel to change their widths.

| Button | Key | What it does |
|---|---|---|
| Open | Ctrl+O | open a `.c` file from any folder |
| Save | Ctrl+S | save the file |
| Compile | Ctrl+B | save and compile; errors are marked in the editor |
| Run | F5 | save, compile if the file changed, and run from the start |
| Continue | F8 | continue after a breakpoint |
| Step | F10 | run the stopped process to its next line |
| Stop | Shift+F5 | stop the program where it is (also ends an endless loop) |
| (breakpoint) | F9 | set or clear a breakpoint on the line of the cursor |
| Help | F1 | open the Help tab |

On a Mac, use the Cmd key instead of Ctrl. Some Mac keyboards need the *fn* key for F1–F10.

## 3.3 Run a program and give it input

1. Open the program and press **Run** *(F5)*. The status shows *compiling…*, then
   *running…*, then *finished*.
2. The output appears in the **Console** tab, followed by the performance report.
3. If the program reads input with `cin`, the line at the bottom of the console changes from
   `command *` to `input →`. Type the input there and press Enter. You may type several
   values on one line, separated by spaces.

![Figure 2. Typing input for a running program.](user-guide-images/09-input.png){alt="The console while SumFloatInput.c runs. The status says running, the line at the bottom of the console is labelled &quot;input →&quot;, and the first five numbers have been typed into it."}

Try it with `examples/first-programs/SumFloatInput.c`, which reads ten numbers and prints
their sum.

When no program is running, the same line takes **simulator commands**: any command of
section 2 or 9, such as `WRITE 0 sum`, `UTILIZATION 0:7` or `TIME`. Press the Up and Down
arrows to recall earlier commands. **Clear** empties the console.

## 3.4 Larger text, dark mode

- Press **AA** *(Ctrl+Alt+=)* to make all text larger, in three steps (normal, large, larger).
  The browser's zoom (*Ctrl +*, on a Mac *Cmd +*) also works.
- The workbench follows your computer's light or dark appearance setting.

# 4. Debug a parallel program

A parallel program can fail in ways a sequential one cannot: processes that wait for each
other forever (*deadlock*), or that read a shared variable before another process has written
it. The workbench lets you stop the whole simulated computer and look at every process.

## 4.1 Compilation errors

When you press **Compile** or **Run**, errors are marked in red: the line number turns red,
the line is shaded, and the status shows *1 compile error*. Point at the red line number to
read what the error means, or click the blue **line n: error c** link at the bottom of the
console to open its entry in the Help tab.

![Figure 3. A compilation error and its explanation.](user-guide-images/06-compile-error.png){alt="A compilation error. The semicolon at the end of line 13 was deleted. Line 14 is marked in red, and a box explains error 14: &quot;A ; is missing. The ^ usually points at the start of the next statement, so look at the end of the line above.&quot; The console shows the same error with a link to its help."}

The compiler often reports a missing symbol at the start of the **next** statement, as here:
the `;` is missing at the end of line 13, but line 14 is marked. Fix the first error first,
then compile again: one mistake can cause several messages.

Two C\* rules that surprise C programmers:

- Comments are `/* ... */` only; `//` comments are not allowed.
- Declare variables at the top of a function (or globally), not inside the `{ }` block of a
  loop or `if`. Such programs crashed older simulators on macOS.
- Identifiers are not case sensitive: `k` and `K` are the same variable.
- Integer constants must fit in 16 bits (up to 32767); compute larger values at run time.

## 4.2 Breakpoints, Continue, Step and Stop

1. **Set a breakpoint.** Click the number of the line where the program should stop, or put
   the cursor on the line and press *F9*. A red dot appears. After compiling, the lines that
   can stop the program have a small grey dot; a breakpoint on another line moves to the next
   one that can.
2. **Run** *(F5)*. As soon as *any* process reaches a breakpoint, the whole simulated
   computer stops. The line is highlighted in yellow, and the status says, for example,
   *stopped at line 20 (process 4)*.
3. **Continue** *(F8)* runs until the next breakpoint. **Step** *(F10)* runs the stopped
   process to its next line. To step a different process, type `STEP PROCESS n` in the
   console.
4. **Stop** *(Shift+F5)* stops a running program as if at a breakpoint; use it for a program
   that never ends.
5. To remove a breakpoint, click its dot (or press *F9* on the line again).

## 4.3 The Debug tab: processes and variables

Press *Alt+2* or click **Debug** when the program is stopped.

![Figure 4. The Debug tab at a breakpoint.](user-guide-images/04-debug.png){alt="The Debug tab at a breakpoint on line 20 of RankSort. A table lists the processes: number, function (PUTINPLACE), current line, state (RUNNING), processor and simulated time. The line numbers are links. Below are the Watch box and a note that Step follows process 4."}

- **Processes** lists every live process: its number, the function it runs, the line it is at,
  its state (RUNNING, BLOCKED, ...), its processor and its simulated time. Click a line number
  (or press Tab to reach it and Enter) to show that line in the editor.
- **Watch** shows variables each time the program stops. Type a name and press Enter:
  - `rank`: the variable in the stopped process (its local variables, then the globals);
  - `3 rank`: the variable in process 3;
  - `final[1:10]`: elements 1 to 10 of an array.
- **Breakpoints** lists your breakpoints; **clear all** removes them.

The same information is available as console commands: `STATUS 0:20` lists processes 0–20,
`WRITE 3 rank` prints a variable, `TRACE 0 sum` stops whenever `sum` is used, and
`ALARM 5000` stops the run at simulated time 5000.

## 4.4 Deadlock and run-time errors

When every process is waiting for something no other process will ever provide, the run ends
with a **deadlock**. The status turns red, and the Debug tab explains what happened and lists
the blocked processes with their lines, which are also shaded in the editor.

![Figure 5. The Debug tab after a deadlock.](user-guide-images/10-deadlock.png){alt="The Debug tab after a deadlock in Deadlock.c. A red box says: &quot;Deadlock: no process can continue. 3 processes are blocked, each waiting for something that no running process will provide.&quot; The table lists process 0 (MAIN) blocked at line 24, process 1 (PROCA) at line 9 and process 2 (PROCB) at line 16. In the editor, lines 9, 16 and 24 are shaded."}

In this example, `ProcA` waits at line 9 to receive from `ProcB`, while `ProcB` waits at line
16 to receive from `ProcA`; `main` waits at line 24 for both. The fix: in one of the two
processes, `send` before you `recv`. Typical causes of deadlock are a `recv` with no matching
`send`, and processes that wait for each other in a cycle.

Other run-time errors stop the run with a message such as
`*** HALT AT 12 IN PROCESS 3 BECAUSE OF INVALID INDEX`. The line is highlighted,
and the Debug tab links to an explanation of the error.

# 5. Measure performance

Every run ends with the performance report. The **Profile** tab *(Alt+3)* turns it into
numbers and charts that help you explain the speedup you got, as the course asks you to.

## 5.1 The performance tiles and Amdahl's law

- **Parallel time**: the simulated time of the parallel run.
- **Sequential time**: the time the same work would take on one processor.
- **Speedup** = sequential time ÷ parallel time.
- **Processors used**, and **Efficiency** = speedup ÷ processors used.

Under the tiles, the workbench applies **Amdahl's law**. If a fraction *f* of the work is
sequential, the speedup on *p* processors is at most 1 / (*f* + (1 − *f*) / *p*). The
workbench tells you which *f* would explain your measured speedup. Waiting and communication
count as sequential work here, because they keep processors idle.

## 5.2 Profile a run

1. Tick **Profile** in the toolbar and choose an interval, for example 100 time units. A
   smaller interval shows more detail.
2. **Run** the program, then open the **Profile** tab.

![Figure 6. The Profile tab for SquareRootParallel.c.](user-guide-images/11-sqrt-profile.png){alt="The Profile tab for SquareRootParallel.c. Tiles: parallel time 8,281, sequential time 9,187, speedup 1.11, 11 processors used, efficiency 10%. Amdahl's law: about 89.2% of the work is sequential. The heat map has one row per processor (0 to 10): row 0 is dark (busy) all the time, rows 1 to 10 are dark only in one narrow column near time 5,400. The line chart of busy processors stays near 1 except for one spike to 8.6 at the same time."}

The Profile tab shows three charts:

- **Utilization over time** (a heat map): one row per processor, one column per interval.
  Darker means busier; light means idle. A tall dark band is a parallel phase; a time when
  only row 0 is dark is a sequential phase; light rows are processors waiting (for messages,
  or at a barrier or `join`).
- **Busy processors over time**: how many processors were working in each interval.
- **Utilization of each processor since the start**: one bar per processor.

Under each chart, **Show the numbers** opens a table of the values the chart draws. Point at a
chart to read the value under the mouse.

**Reading the example.** `SquareRootParallel.c` (Figure 2.1 of the textbook) takes square
roots in parallel with `forall`, but its speedup is only 1.11. The heat map shows why: for
most of the run only processor 0 works, filling the array with random numbers and printing it
(sequential loops). The parallel `forall` is the narrow dark band near time 5,400. The
Amdahl estimate agrees: about 89% of the work is sequential. To speed this program up, you
would have to parallelize the initialisation and the printing, not the square roots.

## 5.3 Experiments to try

1. **Granularity.** In `SquareRootParallel.c`, change `grouping 10` to `grouping 1`, 5 and 50.
   How do the speedup and the number of processors change? (Process creation has a cost: too
   many tiny processes waste it; too few leave processors idle.)
2. **Sequential and parallel versions.** Run `RankSortSequential.c` and `RankSortParallel.c`
   in `examples/first-programs`. Compare their sequential times, and the heat map of the
   parallel one with Figure 2.3 of the textbook.
3. **Communication delay.** For a multicomputer program (with `ARCHITECTURE` `MESH`, `TORUS`,
   `HYPERCUBE`, ...), type `DELAY 50` in the console before Run, then `DELAY 5`. Watch the
   heat map change. `CONGESTION ON` also models busy links, and `VARIATION ON` makes
   processors run at different speeds.

The same measurements are available as console commands: `TIME`, `UTILIZATION 0:15`, and
`PROFILE 0:15 100` (the Profile switch).

# 6. Online help

The **Help** tab *(F1 or Alt+4)* answers most questions without leaving the workbench.

![Figure 7. The Help tab.](user-guide-images/05b-help-access.png){alt="The Help tab, Accessibility topic. A list of topics is on the left: Getting started, Debugging, Profile and performance, Commands, C* language, Compile errors, Run-time errors, Keyboard and Accessibility, with a search box above them. The right side shows the selected topic."}

- **Topics** (left): Getting started; Debugging; Profile and performance; Commands; C\*
  language (forall, fork and join, streams, spinlocks, ARCHITECTURE, MPI, CUDA); Compile
  errors (every error code with an explanation); Run-time errors; Keyboard; Accessibility.
- **Search**: type a word (for example *deadlock* or *grouping*) in the box above the topics.
- **Links from errors**: the links in the console and the error boxes in the editor open the
  explanation of that error.
- **Textbook pages**: most topics end with the section and PDF page of the textbook (v4 PDF)
  that covers them, for example *Appendix C.4 Overview of commands, PDF p. 517*.

In the terminal interface, `HELP` lists the commands, `SHORTCUTS` their short forms, and
`VERSION` what C\* supports.

The textbook's Appendix B describes the C\* language, Appendix C the simulator and its
performance tools, and Appendix D the error codes.

# 7. Accessibility features

C\* 2027's workbench was checked against the Web Content Accessibility Guidelines (WCAG 2.1,
level AA) with the axe-core checker, in light and dark modes.

- **Keyboard.** Everything works without a mouse. *Tab* and *Shift+Tab* move between
  controls; *Alt+1* to *Alt+4* select the tabs, and the arrow keys move between tabs when one
  has the focus. In the editor, *Tab* indents: press *Esc*, then *Tab*, to leave the editor.
  Set breakpoints with *F9* instead of clicking line numbers. In the Open dialog, use the
  arrow keys and Enter to choose a file.
- **Screen readers.** Buttons, fields and tabs have names. The status (compiling, running,
  stopped at line *n*, finished, deadlock) is announced when it changes, and new console
  output is read out. Each chart has a text description, and **Show the numbers** gives its
  values as a table.
- **Seeing.** Text and controls meet the AA contrast ratios. **AA** enlarges all text in three
  steps; browser zoom works too. Light and dark modes follow your system. In the heat map,
  busier is darker, so it can be read without colour vision.
- **Terminal alternative.** The terminal interface (section 2) gives the same information as
  plain text, which works well with screen readers and braille displays.
- **This guide** is available as HTML, PDF and Word, with text descriptions of every figure.

If something in C\* is hard for you to use, please tell your instructor.

# 8. Troubleshooting

| Problem | What to do |
|---|---|
| macOS: "cstar-mac cannot be opened" or "is damaged" | Do section 1.3 (`chmod`, `xattr`), or **System Settings > Privacy & Security > Open Anyway**. |
| macOS/Linux: "Permission denied" | `chmod +x cstar-mac` (or `cstar-linux`). |
| "command not found" / "not recognized" | Type `./` before the name on macOS and Linux (`./cstar-mac`), `.\` on Windows; check that the terminal is in the `cstar` folder (`dir` or `ls`). |
| Errors about `stdlib.h` or another header | Keep the `.h` files in the same folder as the simulator, or next to your program. |
| The browser does not open with `--gui` | Copy the address printed in the terminal into the browser. |
| The page says *GUI server not running* | The terminal window was closed. Start `cstar --gui` again. |
| A program never ends | Press **Stop** *(Shift+F5)*, then look at the Debug tab to see where each process is. |
| "DEADLOCK: All Processes are Blocked" | See section 4.4. Also leave one processor of the ARCHITECTURE unused if every processor runs a process. |
| `//` comment gives error 14 or 6 | Use `/* ... */` comments. |
| A program works on Windows but not on a Mac | Move declarations out of nested `{ }` blocks to the top of the function. |
| Different speedup from a classmate | Check the ARCHITECTURE line, `grouping`, and the `DELAY`, `CONGESTION` and `VARIATION` settings. |

# 9. Quick reference

**Workbench keys** (Mac: Cmd for Ctrl, Option for Alt)

| Key | Action | Key | Action |
|---|---|---|---|
| F5 | Run (Continue when stopped) | Ctrl+S | Save |
| F8 | Continue | Ctrl+B | Compile |
| F10 | Step | Ctrl+O | Open |
| Shift+F5 | Stop | F1 | Help |
| F9 | breakpoint on the cursor's line | Alt+1…4 | Console, Debug, Profile, Help |
| Esc, Tab | leave the editor | Ctrl+Alt+= | text size |

**Simulator commands** (terminal, or the workbench console). Short forms in brackets.

| Command | What it does |
|---|---|
| `OPEN file` (O), `CLOSE` | compile a program; close it to edit it |
| `RUN` (R), `CONTINUE` (C) | run from the start; continue after a breakpoint |
| `STEP n` (S), `STEP PROCESS p` | run the stopped process *n* lines; choose the process to step |
| `BREAK n` (B), `CLEAR BREAK n` | set / remove a breakpoint at line *n* |
| `WRITE p var` (W) | print variable *var* of process *p* (0 is `main`) |
| `TRACE p var` (T), `CLEAR TRACE m` | stop whenever the variable is used |
| `STATUS a:b` | list processes *a* to *b* |
| `TIME`, `UTILIZATION a:b` (U) | times and speedup; utilization of processors *a* to *b* |
| `PROFILE a:b t` (P), `PROFILE OFF` | utilization profile every *t* time units |
| `ALARM t` (A), `ALARM OFF` | stop the run at simulated time *t* |
| `DELAY d`, `CONGESTION ON/OFF`, `VARIATION ON/OFF` | communication delay, busy links, processor speeds |
| `INPUT = file`, `OUTPUT = file` | read `cin` from a file; write `cout` to a file |
| `VIEW a:b` (V), `DISPLAY` (D) | show source lines; show breakpoints and settings |
| `MPI ON/OFF` | MPI mode |
| `HELP` (H), `SHORTCUTS`, `VERSION`, `EXIT` (E) | help; short forms; version; leave |

**Sample programs** in `examples/first-programs` (from Dan Evans' distribution)

| Program | Shows |
|---|---|
| `SumFloatRandom.c`, `SumFloatInput.c` | a first program; reading input with `cin` |
| `SquareRootSequential.c`, `SquareRootParallel.c` | `forall` with `grouping` (Figure 2.1) |
| `RankSortSequential.c`, `RankSortParallel.c` | rank sort (Figure 2.3) |
| `MatrixMultiplySequential.c`, `MatrixMultiplyParallel.c` | matrix multiplication with `forall` (section 2.5) |
| `MPI-Hello.c` | MPI on a hypercube of 1024 processors |
| `RandomFloats.c`, `RandomIntegers.c` (with `.txt` outputs) | generating test data; use with `INPUT = file` |
