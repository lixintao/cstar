#!/usr/bin/env python3
"""Run C* test programs on a cstar executable and check their expected output.

Usage:
    python run_tests.py [--exe PATH] [--include DIR] [--out DIR] [--compare DIR]
                        [--update] [--no-baseline] [--jobs N] [paths ...]

paths are .c files or directories (searched recursively); the default is every
test folder next to this script.  Each program is run in a fresh scratch folder that
holds copies of the C* header files (stdlib.h, math.h, mpi.h, ...).

Directives in the first comment lines of a test program:
    /* CSTAR: MPI ON */                     simulator commands before RUN
    /* CSTAR-SWEEP: DELAY 10 | DELAY 50 */  run once per |-separated command group
    /* CSTAR-ARCH: HYPERCUBE(2) | LINE(4) */ run once per ARCHITECTURE
    EXPECT: text                            the output must contain text
    EXPECT-COMPILE-ERROR                    compilation must fail
    EXPECT-HALT  / EXPECT-DEADLOCK          a run-time halt / deadlock is expected
A file name.in next to name.c is typed as keyboard input after RUN; the .inc files of a
test's folder are copied next to it (C* source it includes with #include "name.inc").

A test fails when an EXPECT line is missing from the output, or when the program
does not compile, halts, deadlocks, crashes or times out without being told to.

Regression baseline: the folder baseline holds the whole output of every test, simulated times
included. Every run is compared with it, and a program whose output changed is reported
("CHANGED", with the first lines that differ); the exit status is then 1. This finds changes
that no EXPECT line mentions. When a change is intended, look at the differences, then run
    python run_tests.py --update
which rewrites the files of the tests that pass; commit them together with the source.

--compare DIR compares with the outputs in DIR instead; --no-baseline does not compare.
--out DIR saves every program's output (one .txt file per program) in DIR.
"""
import argparse
import concurrent.futures as cf
import difflib
import os
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile
import time

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent
BASELINE = HERE / "baseline"
TIMEOUT = 600


def default_exe():
    for c in [ROOT / "build" / "cstar.exe", ROOT / "build" / "cstar"]:
        if c.exists():
            return c
    return ROOT / "build" / "cstar.exe"


def make_env(exe, include):
    env = pathlib.Path(tempfile.mkdtemp(prefix="cstar_test_"))
    shutil.copy(exe, env / exe.name)
    for dll in exe.parent.glob("*.dll"):      # e.g. the AddressSanitizer runtime
        shutil.copy(dll, env / dll.name)
    for h in include.glob("*.h"):
        shutil.copy(h, env / h.name)
    (env / "work").mkdir()
    return env


def run_exe(argv, stdin, cwd):
    """subprocess.run, retried when Linux reports "Text file busy" (errno 26): with --jobs,
    another thread may fork while this thread's copy of the executable is still open for
    writing, and the exec then fails for a moment. It is a race in the runner, not in C*."""
    for attempt in range(20):
        try:
            return subprocess.run(argv, input=stdin, cwd=cwd, capture_output=True, text=True,
                                  timeout=TIMEOUT, encoding="utf-8", errors="replace")
        except OSError as e:
            if e.errno != 26 or attempt == 19:
                raise
            time.sleep(0.05 * (attempt + 1))


def run_cfg(env, exe_name, src, text, extra):
    pre = []
    m = re.search(r"/\*\s*CSTAR:\s*(.*?)\*/", text)
    if m:
        pre = [c.strip() for c in m.group(1).split(";") if c.strip()]
    (env / "work" / src.name).write_text(text, encoding="utf-8")
    for lib in src.parent.glob("*.inc"):      # C* source a test includes with #include "x.inc"
        shutil.copy(lib, env / "work" / lib.name)
    script = pre + [f"OPEN work/{src.name}"] + extra + ["RUN"]
    inp = src.with_suffix(".in")
    if inp.exists():
        script += inp.read_text().splitlines()
    script += ["EXIT", "EXIT"]
    try:
        p = run_exe([str(env / exe_name)], "\n".join(script) + "\n", env)
        out, code = p.stdout, p.returncode
        if "Sanitizer" in (p.stderr or ""):
            err = p.stderr
            i = err.find("ERROR: AddressSanitizer")
            out += "\n*** SANITIZER " + err[max(i, 0):max(i, 0) + 3000] + "\n"
    except subprocess.TimeoutExpired as e:
        out = (e.stdout or b"").decode("utf-8", "replace") if isinstance(e.stdout, bytes) else (e.stdout or "")
        return out + "\n*** TEST TIMEOUT\n"
    k = out.find("Successfully Compiled")
    if k < 0:
        k = out.find("COMPILATION ERRORS")
        start = max(k - 600, 0)
        k = max(out.rfind("\n", 0, start), 0) if start > 0 else 0
    out = out[k:].replace("\r", "")
    if code != 0:
        out += f"\n*** EXIT CODE {code}\n"
    return out


def run_sweep(env, exe_name, src, text):
    m = re.search(r"/\*\s*CSTAR-SWEEP:\s*(.*?)\*/", text)
    if not m:
        return run_cfg(env, exe_name, src, text, [])
    outs = []
    for group in m.group(1).split("|"):
        cmds = [c.strip() for c in group.split(";") if c.strip()]
        outs.append(f"=== {' '.join(cmds)} ===\n" + run_cfg(env, exe_name, src, text, cmds))
    return "\n".join(outs)


def run_one(exe, include, src):
    env = make_env(exe, include)
    try:
        text = src.read_text(encoding="utf-8")
        a = re.search(r"/\*\s*CSTAR-ARCH:\s*(.*?)\*/", text)
        if not a:
            return run_sweep(env, exe.name, src, text)
        outs = []
        for arch in [x.strip() for x in a.group(1).split("|") if x.strip()]:
            t = re.sub(r"ARCHITECTURE\s+[^;]*;", "ARCHITECTURE " + arch + ";", text, count=1)
            outs.append(f"##### {arch} #####\n" + run_sweep(env, exe.name, src, t))
        return "\n".join(outs)
    finally:
        shutil.rmtree(env, ignore_errors=True)


def check(src, out):
    """Return a list of problems (empty when the test passes)."""
    text = src.read_text(encoding="utf-8")
    head = text[:3000]
    problems = []
    want_cerr = "EXPECT-COMPILE-ERROR" in head
    runs = out.count("Successfully Compiled") + out.count("COMPILATION ERRORS")
    if want_cerr:
        if "COMPILATION ERRORS" not in out:
            problems.append("expected a compilation error")
    else:
        if "COMPILATION ERRORS" in out:
            problems.append("compilation errors")
        if "HALT" in out and "EXPECT-HALT" not in head:
            m = re.search(r"\*\*\* HALT[^\n]*", out)
            problems.append(m.group(0) if m else "halt")
        if "DEADLOCK" in out and "EXPECT-DEADLOCK" not in head:
            problems.append("deadlock")
        if "TERMINATE C* SYSTEM" not in out and "TEST TIMEOUT" not in out:
            problems.append("no normal termination (crash?)")
    if "TEST TIMEOUT" in out:
        problems.append("timeout")
    if "*** SANITIZER" in out:
        problems.append("sanitizer: " + out[out.find("*** SANITIZER"):].split("\n")[0][14:120])
    if "*** EXIT CODE" in out:
        problems.append(re.search(r"\*\*\* EXIT CODE[^\n]*", out).group(0))
    flat = " ".join(out.split())          # compare with runs of spaces collapsed
    for m in re.finditer(r"EXPECT:\s*(.*)", head):
        want = " ".join(m.group(1).strip().rstrip("*/").split())
        if want and want not in flat:
            problems.append(f"missing '{want}'")
    if runs == 0 and not problems:
        problems.append("no output")
    return problems


def collect(paths):
    files = []
    for p in paths:
        p = pathlib.Path(p)
        if p.is_dir():
            files += sorted(x for x in p.rglob("*.c") if "out" not in x.parts)
        elif p.suffix == ".c":
            files.append(p)
    return files


def changed_lines(old, new, limit=6):
    """The first lines that differ, for the report."""
    d = [x for x in difflib.unified_diff(old.splitlines(), new.splitlines(), n=0, lineterm="")
         if x[:1] in "+-" and x[:3] not in ("+++", "---")]
    more = [f"        ... {len(d) - limit} more"] if len(d) > limit else []
    return "\n".join(["        " + x for x in d[:limit]] + more)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--exe", default=str(default_exe()))
    ap.add_argument("--include", default=str(ROOT / "include"))
    ap.add_argument("--out", help="save each program's output here")
    ap.add_argument("--compare", default=str(BASELINE), help="compare outputs with those saved in this folder")
    ap.add_argument("--no-baseline", action="store_true", help="do not compare outputs")
    ap.add_argument("--update", action="store_true", help="save the outputs of passing tests as the baseline")
    ap.add_argument("--jobs", type=int, default=os.cpu_count() or 4)
    ap.add_argument("--quiet", action="store_true", help="list only failures")
    ap.add_argument("paths", nargs="*")
    a = ap.parse_args()
    exe = pathlib.Path(a.exe).resolve()
    include = pathlib.Path(a.include).resolve()
    paths = a.paths or [d for d in sorted(HERE.iterdir()) if d.is_dir() and d.name not in ("out", "baseline", "__pycache__")]
    files = collect(paths)
    if not files:
        sys.exit("no test programs found")
    out_dir = pathlib.Path(a.out) if a.out else None
    results = {}
    with cf.ThreadPoolExecutor(a.jobs) as pool:
        futs = {pool.submit(run_one, exe, include, f): f for f in files}
        for fu in cf.as_completed(futs):
            f = futs[fu]
            try:
                out = fu.result()
            except Exception as e:  # noqa: BLE001
                out = f"*** RUNNER EXCEPTION {e}\n"
            results[f] = out
    nfail = 0
    ndiff = 0
    files = [f.resolve() for f in files]
    results = {f.resolve(): out for f, out in results.items()}
    # names relative to the tests folder; for programs elsewhere, to their common folder
    base = HERE
    if not all(HERE in f.parents for f in files):
        base = pathlib.Path(os.path.commonpath([str(f.parent) for f in files]))
    compare = None if a.no_baseline or a.update else pathlib.Path(a.compare)
    for f in files:
        out = results[f]
        rel = f.relative_to(base)
        problems = check(f, out)
        if out_dir:
            dst = out_dir / rel.with_suffix(".txt")
            dst.parent.mkdir(parents=True, exist_ok=True)
            dst.write_text(out, encoding="utf-8")
        if a.update and not problems:
            dst = BASELINE / rel.with_suffix(".txt")
            dst.parent.mkdir(parents=True, exist_ok=True)
            dst.write_text(out, encoding="utf-8", newline="\n")
        diff = ""
        if compare:
            old = compare / rel.with_suffix(".txt")
            if not old.exists():
                diff = "  (no baseline)"
            elif old.read_text(encoding="utf-8") != out:
                diff = "  CHANGED\n" + changed_lines(old.read_text(encoding="utf-8"), out)
                ndiff += 1
        if problems:
            nfail += 1
            print(f"FAIL {rel}: " + "; ".join(problems) + diff)
        elif not a.quiet or diff:
            print(f"pass {rel}{diff}")
    print(f"\n{len(files) - nfail} of {len(files)} passed" + (f", {ndiff} outputs changed" if compare else ""))
    if a.update:
        print(f"baseline saved in {BASELINE}")
    sys.exit(1 if nfail or ndiff else 0)


if __name__ == "__main__":
    main()
