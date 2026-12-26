# C\* in Jupyter notebooks

`cstar_magic.py` adds a cell command, `%%cstar`, that compiles and runs the C\* program in a
notebook cell and shows its output, the simulated times and the speedup.

1. Build the simulator (see the main README), or set the environment variable `CSTAR_EXE` to
   the full path of `cstar`. The C\* header files must be next to it or in `../include`.
2. Open `cstar_demo.ipynb` in JupyterLab, Jupyter Notebook, or VS Code with its Jupyter extension.
   For your own notebooks, copy `cstar_magic.py` next to them and set `CSTAR_EXE`.
3. Run the first cell, `%load_ext cstar_magic`, and then the others.

It needs Python 3.10 or later and `ipykernel`; the demo needs no other packages.
The options, and the function `run` for calling the simulator from Python, are described at the
top of `cstar_magic.py`. To check an installation: `python test_cstar_magic.py`.

**Safety.** A C\* program runs on the simulated computer, under your own account, with a time limit
(60 seconds unless you give `--timeout`). A server shared by many students also needs the usual
separation between users, for example JupyterHub.

**Limits.** Each cell is a complete program; nothing is kept from one cell to the next. The
breakpoint debugger is not available in a notebook: use `cstar --gui`.

The idea of using C\* in notebooks for lectures and assignments is Dan Evans'.
