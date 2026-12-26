"""Run C* programs in Jupyter notebook cells.

    %load_ext cstar_magic          once, in the first cell

    %%cstar [options]              compile and run the C* program in this cell
      --name NAME                  keep the result in the Python variable NAME (default: cstar_result)
      --commands "MPI ON; DELAY 5" simulator commands to give before RUN
      --input "3 4"                keyboard input for the program (cin)
      --timeout SECONDS            stop the program after this time (default 60)
      --raw                        show everything the simulator prints

    run(source, commands="", input="", timeout=60)   the same from Python; returns a Result

A Result has: ok, output (what the program printed), error, seq_time, par_time, speedup,
processors, raw.  Notebooks use these to compare runs and to draw charts.

The simulator is the environment variable CSTAR_EXE if it is set, else the program built in
../build, else "cstar" on the PATH.  Each run uses its own temporary folder, with copies of the
C* header files and of the files that the program includes with #include "file".
"""
import argparse
import os
import pathlib
import re
import shlex
import shutil
import subprocess
import tempfile
from dataclasses import dataclass

HERE = pathlib.Path(__file__).resolve().parent


@dataclass
class Result:
    ok: bool = False
    output: str = ""
    error: str = ""
    seq_time: int | None = None
    par_time: int | None = None
    speedup: float | None = None
    processors: int | None = None
    raw: str = ""

    def __repr__(self):
        if not self.ok:
            why = "compilation errors" if "COMPILATION ERRORS" in self.error else self.error.split("\n")[0]
            return f"<C* run failed: {why}>"
        return f"<C* run: seq_time={self.seq_time} par_time={self.par_time} speedup={self.speedup}>"


def find_simulator():
    """Return (executable, folder with the C* header files)."""
    names = [os.environ.get("CSTAR_EXE"), HERE.parent / "build" / "cstar.exe",
             HERE.parent / "build" / "cstar", shutil.which("cstar")]
    exe = next((pathlib.Path(n).resolve() for n in names if n and pathlib.Path(n).is_file()), None)
    if exe is None:
        raise FileNotFoundError("C* simulator not found: build it, or set CSTAR_EXE to its full path")
    for folder in (exe.parent, HERE.parent / "include"):
        if (folder / "stdlib.h").is_file():
            return exe, folder
    raise FileNotFoundError(f"C* header files (stdlib.h, ...) not found next to {exe}")


def run(source, commands="", input="", timeout=60):
    """Compile and run a C* program; return a Result."""
    exe, headers = find_simulator()
    pre = [c.strip() for c in commands.split(";") if c.strip()]
    lines = pre + ["OPEN cell.c", "RUN"] + input.splitlines() + ["EXIT", "EXIT"]
    with tempfile.TemporaryDirectory(prefix="cstar-") as tmp:
        work = pathlib.Path(tmp)
        for h in headers.glob("*.h"):
            shutil.copy(h, work)
        for name in re.findall(r'#include\s+"([^"]+)"', source):
            if pathlib.Path(name).is_file():
                shutil.copy(name, work / pathlib.Path(name).name)
        (work / "cell.c").write_text(source.rstrip("\n") + "\n", encoding="utf-8")
        try:
            p = subprocess.run([str(exe)], input="\n".join(lines) + "\n", cwd=work, capture_output=True,
                               text=True, encoding="utf-8", errors="replace", timeout=timeout)
        except subprocess.TimeoutExpired:
            return Result(error=f"Stopped: the program ran for more than {timeout} seconds.")
    return parse(p.stdout, p.returncode)


def parse(raw, code=0):
    """Take the simulator's printout apart."""
    raw = raw.replace("\r", "")
    r = Result(raw=raw)
    start = raw.find("Successfully Compiled")
    if start < 0:
        # the marked source lines and the error codes, without the banner and the prompts
        text = raw[raw.find("a complete list of commands") + len("a complete list of commands"):]
        r.error = text.split("PROGRAM SOURCE FILE IS NOW CLOSED")[0].strip("\n*").rstrip() or f"no output (exit code {code})"
        return r
    body = raw[raw.find("\n", start) + 1:]
    body = re.sub(r"\A\s*To View a Complete Program Listing[^\n]*\n", "", body)
    body = re.sub(r"\A\*", "", body)
    end = re.search(r"^\s*SEQUENTIAL EXECUTION TIME", body, re.M)
    halt = re.search(r"^.*(\*\*\* HALT|DEADLOCK).*$", body, re.M)
    cut = min([m.start() for m in (end, halt) if m] or [len(body)])
    r.output = body[:cut].rstrip()

    def number(pattern, kind):
        m = re.search(pattern + r":?\s*([\d.]+)", body[cut:])
        return kind(m.group(1)) if m else None
    r.seq_time = number("SEQUENTIAL EXECUTION TIME", int)
    r.par_time = number("PARALLEL EXECUTION TIME", int)
    r.speedup = number("SPEEDUP", float)
    r.processors = number("NUMBER OF PROCESSORS USED", int)
    if halt:
        r.error = re.split(r"SEQUENTIAL EXECUTION TIME|\*TERMINATE", body[halt.start():])[0].strip("\n* ")
    elif code != 0 or not end:
        r.error = f"the simulator stopped unexpectedly (exit code {code})"
    r.ok = not r.error
    return r


def show(r, raw=False):
    """Print a Result under the cell."""
    if raw and r.raw:
        print(r.raw)
        return
    if r.output:
        print(r.output)
    if r.error:
        print(r.error)
    facts = [("sequential time", r.seq_time), ("parallel time", r.par_time),
             ("speedup", r.speedup), ("processors", r.processors)]
    facts = [f"{k} {v}" for k, v in facts if v is not None]
    if facts:
        print("--- " + ", ".join(facts))


def cstar(line, cell):
    """The %%cstar cell command."""
    from IPython import get_ipython
    ap = argparse.ArgumentParser(prog="%%cstar", add_help=False)
    ap.add_argument("--name", default="cstar_result")
    ap.add_argument("--commands", default="")
    ap.add_argument("--input", default="")
    ap.add_argument("--timeout", type=float, default=60)
    ap.add_argument("--raw", action="store_true")
    try:
        a = ap.parse_args(shlex.split(line))
    except SystemExit:
        return          # argparse has printed the reason
    r = run(cell, a.commands, a.input, a.timeout)
    get_ipython().user_ns[a.name] = r
    show(r, a.raw)


def load_ipython_extension(ipython):
    ipython.register_magic_function(cstar, "cell")
