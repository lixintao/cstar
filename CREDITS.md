# Credits

**Bruce P. Lester** designed the C\* language and wrote the original compiler and simulator, in
Pascal, for the textbook *The Art of Parallel Programming*. The language, the design of the
simulator and the programs of the textbook are Lester's work. The textbook itself is not
distributed with this project.
Lixin Tao obtained the Pascal version and the textbook from Bruce Lester for free use.
The original system carries the notice "(C) Copyright 2007 by Bruce P. Lester", which the
program still displays.

**Dan Evans**, a colleague of Lixin Tao in the Computer Science Department of Pace University,
translated the Pascal system into C++, made it portable to Windows, macOS and Linux, and continues to develop
it at <https://github.com/dde/cstar> (MIT licence). This repository is based on Dan's
version. Dan's test programs are in `tests/regress`. Dan also wrote a textbook chapter on GPU
programming with C\*, whose programs run here too.

**Vibhav Misra** contributed corrections to Dan Evans' version.

**Lixin Tao**, Seidenberg School of Computer Science and Information Systems, Pace University,
teaches parallel computing with C\* and directed this edition: its features, its tests and its
documentation.

**Claude**, the AI assistant of Anthropic, worked with Lixin Tao on this edition: finding and
correcting bugs, reorganising and commenting the source, the CUDA language and the GPU timing
model, the browser workbench, the test runner and the documentation.

The compiler follows the design of **Niklaus Wirth's** Pascal-S.
