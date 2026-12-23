"""Builds the book "The C* Compiler and Simulator" from docs/book/part1.md ... part4.md.

    python docs/build_compiler_book.py            docs/cstar-compiler-book.md, .docx and .pdf
    python docs/build_compiler_book.py --md       only the Markdown file

The parts contain markers that are replaced by the real output of the compiler, or by tables
read from its source, so the book cannot disagree with the program:

    @@src NAME             the program docs/examples/NAME.c
    @@code NAME            its generated code, each source line followed by its instructions
    @@tables NAME          its symbol, array and block tables (without the predefined names)
    @@run NAME grouping    its times for several values of "grouping"
    @@table KIND           a table of the reference part (see TABLES)

Needs a built simulator (build.bat or build.sh).  The .docx needs pandoc and python-docx, the
.pdf also Microsoft Word; without them only the Markdown file is written.
"""
import os
import pathlib
import re
import subprocess
import sys
import tempfile

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent
SRC = ROOT / "src"
NAME = "cstar-compiler-book"
sys.path.insert(0, str(ROOT / "tools"))
import opcodes  # noqa: E402  (tools/opcodes.py)


def read(path):
    return (ROOT / path).read_text(encoding="utf-8")


def simulator():
    for p in ("build/cstar.exe", "build/cstar"):
        if (ROOT / p).exists():
            return str(ROOT / p)
    sys.exit("build the simulator first (build.bat or build.sh)")


def cstar(args=(), commands="", text=None):
    """Run the simulator in a temporary folder on the program TEXT; return what it prints."""
    with tempfile.TemporaryDirectory() as tmp:
        (pathlib.Path(tmp) / "p.c").write_text(text or "", encoding="utf-8")
        r = subprocess.run([simulator(), *args], input=commands, cwd=tmp, text=True,
                           capture_output=True, timeout=120)
    return r.stdout


def example(name):
    return read(f"docs/examples/{name}.c").rstrip()


def fence(text):
    return "```\n" + text.rstrip() + "\n```"


# ---- examples ----------------------------------------------------------------------------

def do_src(name):
    return fence(example(name))


def do_code(name):
    source = example(name).split("\n")
    out = cstar(commands="OPEN p.c\nCODE\nEXIT\n", text=example(name))
    rows, line = {}, 0
    for row in out[out.index("LINE NUMBER"):].split("\n")[1:]:
        m = re.match(r"^ *(\d+)? +(\d+) +(\d+)  (\S+) +(-?\d+) +(-?\d+)\s*$", row)
        only_line = re.match(r"^ *(\d+)\s*$", row)
        if only_line:
            line = int(only_line[1])
        elif m:
            line = int(m[1]) if m[1] else line
            rows.setdefault(line, []).append(
                f"        {m[2]:>4}  {m[3]:>3}  {m[4]:<16}{m[5]:>4} {m[6]:>5}")
    if not rows:
        sys.exit(f"no code listing for {name}")
    text = ["        addr   op  name               X     Y"]
    for n, s in enumerate(source, 1):
        if s.strip() or n in rows:
            text.append(f"{n:>3}  {s}".rstrip())
        text += rows.get(n, [])
    return fence("\n".join(text))


def do_tables(name):
    out = cstar(["-Xsab", "p.c"], text=example(name))
    out = out[out.index("Block Table"):out.index("To View a Complete")]
    keep, symbols = [], False
    for row in out.split("\n"):
        if row.startswith("Symbol Table"):
            symbols = True
        elif row.startswith("Array Table"):
            symbols = False
        m = re.match(r"^ *(\d+) ", row)
        if symbols and m and int(m[1]) < 25:
            continue                          # the predefined names
        keep.append(row.rstrip())
    text = "\n".join(keep)
    return fence(re.sub(r"block \d+ declares.*?(?=Symbol Table)", "", text, flags=re.S))


def do_run(name, word):
    source, rows = example(name), []
    for g in (1, 2, 4, 8, 12):
        text, n = re.subn(word + r" \w+", f"{word} {g}", source)
        if n != 1:
            sys.exit(f"{name}: '{word}' found {n} times")
        out = cstar(["p.c"], text=text)
        get = lambda label: re.search(label + r":? +([\d.]+)", out)[1]
        rows.append([g, get("PROCESSES CREATED"), get("SEQUENTIAL EXECUTION TIME"),
                     get("PARALLEL EXECUTION TIME"), get("SPEEDUP")])
    return table([word, "processes", "sequential time", "parallel time", "speedup"], rows)


# ---- reference tables --------------------------------------------------------------------

def table(head, rows):
    def cell(x):
        return str(x).replace("|", "\\|").replace("*", "\\*").replace("<", "\\<")
    def line(cells):
        return "| " + " | ".join(cells) + " |"
    # Pandoc takes the column widths from the lengths of the dashes.
    longest = [max(len(str(r[i])) for r in [head, *rows]) for i in range(len(head))]
    word = [max(len(w) for r in [head, *rows] for w in str(r[i]).split() or [""])
            for i in range(len(head))]
    width = [max(8, w + 8 if n < 30 else min(n, 60)) for n, w in zip(longest, word)]
    return "\n".join([line(head), line(["-" * w for w in width])]
                     + [line([c if str(c).startswith("`") else cell(c) for c in map(str, r)])
                        for r in rows])


def columns(items, n):
    """A borderless list in N columns, read row by row."""
    width = max(len(i) for i in items) + 2
    return fence("\n".join("".join(i.ljust(width) for i in items[k:k + n]).rstrip()
                           for k in range(0, len(items), n)))


def sources():
    return sorted(p for p in SRC.rglob("*.cpp"))


def t_keywords():
    text = read("src/compiler/cs_compile.h")
    text = text[text.index("char KEY[]"):]
    words = re.findall(r'"([^"]*)"', text[:text.index("};")])
    return columns([w.strip().lower() for w in words if w.strip()], 5)


def t_limits():
    rows, group = [], ""
    for line in read("src/common/cs_defines.h").split("\n"):
        g = re.match(r"^// ---- (.*?) ----", line)
        m = re.match(r"^#define (\w+) +(\S+)(?: +// (.*))?$", line)
        if g:
            group = g[1]
        elif m and not m[1].startswith("CSTAR") and not m[1].startswith("MPI"):
            note = m[3] or {"RTAG": "tag of a float word in S", "SHLEV":
                            "level of __shared__ variables"}[m[1]]
            rows.append([f"`{m[1]}`", m[2], note, "yes" if "may be changed" in group else "no"])
    return table(["Name", "Value", "Limit of", "Change freely"], rows)


def t_symbols():
    text = read("src/compiler/cs_compile.h")
    text = text[text.index("enum SYMBOL"):]
    text = re.sub(r"//.*", "", text[text.index("{") + 1:text.index("}")])
    names = [n.strip() for n in text.split(",") if n.strip()]
    return columns([f"{i} {n}" for i, n in enumerate(names)], 5)


def t_opcodes():
    emitted = opcodes.emitted_by()
    return table(["Op", "Name", "Meaning", "Executed in", "Emitted by"],
                 [[n, f"`{name}`", text, g if g == "cuda" else f"op_{g}",
                   ", ".join(sorted(emitted.get(n, [])))]
                  for n, (name, g, text) in sorted(opcodes.OPS.items())])


def prototypes():
    found = {}
    for p in sorted((ROOT / "include").glob("*.h")):
        text = re.sub(r"/\*.*?\*/", "", p.read_text(encoding="utf-8"), flags=re.S)
        for m in re.finditer(r"^\s*([\w ]+[ *]+)(\w+)\s*\(([^)]*)\)\s*;", text, flags=re.M):
            found.setdefault(m[2].upper(), (p.name, " ".join(m[0].split()).rstrip(";")))
    return found


def t_library():
    proto, rows = prototypes(), []
    for name, num in re.findall(r'LIBFINIT\(\d+, "([^"]+)", (\d+)\)',
                                read("src/compiler/program.cpp")):
        header, text = proto.get(name.strip(), ("", name.strip().lower()))
        rows.append([int(num), f"`{text}`", header])
    rows.sort(key=lambda r: r[0])
    return table(["No.", "Function", "Header"], rows)


def t_errors():
    text = read("src/common/errors.cpp")
    text = text[text.index("std::string MSG[]"):]
    messages = re.findall(r'"((?:\\.|[^"])*)"', text[:text.index("};")])
    where = {}
    for p in sources():
        for m in re.finditer(r"\b(?:ERROR|SKIP|TEST)\(([^;]*)\);", p.read_text(encoding="utf-8")):
            n = re.search(r"(?:^|[,?:] *)(\d+)$", m[1].strip())
            if n:
                where.setdefault(int(n[1]), set()).add(p.name)
    return table(["No.", "Message", "Reported in"],
                 [[n, m.strip().replace('\\"', '"'), ", ".join(sorted(where.get(n, [])))]
                  for n, m in enumerate(messages) if n in where])


HALTS = {
    "DIVCHK": "`/` or `%` with a zero divisor", "INXCHK": "an array index outside the bounds",
    "STKCHK": "an expression needs more than WORKSIZE words",
    "INTCHK": "an int result beyond NMAX", "LINCHK": "more than LINELIMIT lines of output",
    "LNGCHK": "an output line longer than LINELENG", "REDCHK": "cin reads past the end of the input",
    "DATACHK": "cin finds something that is not a value of the type",
    "CHANCHK": "more than OPCHMAX streams", "BUFCHK": "more than BUFMAX messages",
    "PROCCHK": "more than PIDMAX processes", "CPUCHK": "a processor number outside the architecture",
    "REFCHK": "a pointer that is NULL, was released, or is no address",
    "CASCHK": "no case for the value of a switch", "CHRCHK": "a char outside its range",
    "STORCHK": "no free block of memory is large enough", "GRPCHK": "a grouping below 1",
    "REMCHK": "multicomputer: use of a variable of another processor",
    "LOCKCHK": "lock or unlock on a multicomputer (only shared memory has spinlocks)",
    "MPIINITCHK": "an MPI call before MPI_Init", "MPIFINCHK": "a process ends without MPI_Finalize",
    "MPIPARCHK": "a wrong argument of an MPI function",
    "MPITYPECHK": "the MPI type does not fit the message or the variable",
    "MPICNTCHK": "a message longer than the receive buffer",
    "MPIGRPCHK": "the processes call different collective operations",
    "FUNCCHK": "a function that is declared but not defined",
    "CARTOVR": "too many Cartesian communicators", "STRCHK": "a string without an end",
    "USERSTOP": "a call of abort",
    "OVRCHK": "a float result that is infinite or not a number",
    "CUDACHK": "a wrong launch or CUDA call; the line before says why"}


def t_halts():
    text = read("src/interpreter/runtime.cpp")
    text = text[text.index("void PRINTSTATS"):]
    rows = []
    for m in re.finditer(r'case InterpLocal::PS::(\w+):\s*std::cout << "([^"]*)"', text):
        if m[1] in HALTS:
            files = sorted(p.name for p in sources() if p.name != "runtime.cpp"
                           and re.search(r"PS = (?:Cstar::)?InterpLocal::PS::" + m[1] + r"\b",
                                         p.read_text(encoding="utf-8")))
            rows.append([m[2].strip(), HALTS[m[1]], f"`{m[1]}`", ", ".join(files)])
    return table(["Message", "Usual cause", "`PS`", "Set in"], rows)


def t_commands():
    out = cstar(commands="HELP\nEXIT\n")
    out = out[out.index("following commands"):]
    out = re.sub(r"\n {8,}", " ", out)
    return table(["Command", "Effect"],
                 [[f"`{c.strip()}`", t.strip()] for c, t in
                  re.findall(r"^\*([A-Z][^\n]*?) - ([^\n]+)$", out, flags=re.M)])


def t_functions():
    parts = []
    definition = re.compile(r"^(?:    )?(?!return|else|typedef|using)(?:static |inline |const )*"
                            r"[\w:]+(?:<[^>]*>)?[ *&]+(\w+)\s*\([^;]*$")
    for p in sources():
        lines = p.read_text(encoding="utf-8").split("\n")
        rows = []
        for i, line in enumerate(lines):
            m = definition.match(line)
            if not m or line.rstrip().endswith(";"):
                continue
            j = i
            while j > 0 and re.match(r"^\s*//", lines[j - 1]):
                j -= 1
            words = []
            for c in lines[j:i]:
                c = re.sub(r"^\s*//+ ?", "", c)
                if words and c.startswith("  "):
                    break                     # a grammar rule or a code template
                words.append(c.strip())
            if words:
                first = re.split(r"(?<=\.) +(?=[A-Z<{])", " ".join(words))[0]
                rows.append([f"`{m[1]}`", first.rstrip(":")])
        if rows:
            head = lines[0].split("--", 1)[-1].strip()
            for more in lines[1:]:
                if re.search(r"\.( |$)", head) or not more.startswith("// "):
                    break
                head += " " + more[3:].strip()
            head = re.split(r"(?<=\.) ", head)[0].replace("*", "\\*").replace("<", "\\<")
            parts.append(f"**`{p.relative_to(ROOT).as_posix()}`**: {head}\n\n"
                         + table(["Function", "Purpose"], rows))
    return "\n\n".join(parts)


TABLES = {k[2:]: v for k, v in list(globals().items()) if k.startswith("t_")}


# ---- the document ------------------------------------------------------------------------

def expand(text):
    actions = {"src": do_src, "code": do_code, "tables": do_tables, "run": do_run,
               "table": lambda kind: TABLES[kind]()}

    def one(m):
        kind, *args = m[1].split()
        return actions[kind](*args)
    return re.sub(r"^@@(.+)$", one, text, flags=re.M)


def make_reference_doc(path):
    import docx
    from docx.shared import Pt, RGBColor
    subprocess.run(["pandoc", "-o", path, "--print-default-data-file", "reference.docx"],
                   check=True)
    d = docx.Document(path)
    st = d.styles
    names = [s.name for s in st]
    for name in ("Normal", "Body Text", "First Paragraph", "Compact"):
        if name in names:
            st[name].font.name, st[name].font.size = "Calibri", Pt(11)
    for name, size in {"Title": 24, "Subtitle": 14, "Heading 1": 18, "Heading 2": 14,
                       "Heading 3": 12}.items():
        f = st[name].font
        f.name, f.size, f.color.rgb = "Calibri", Pt(size), RGBColor(0x1A, 0x5F, 0xB4)
        f.bold = name != "Subtitle"
    for name in ("Source Code", "Verbatim Char"):
        if name in names:
            st[name].font.name, st[name].font.size = "Consolas", Pt(8.5)
    d.save(path)


def style(path):
    """Table borders, shaded table heads and code blocks, page numbers."""
    import docx
    from docx.enum.text import WD_ALIGN_PARAGRAPH
    from docx.oxml import OxmlElement
    from docx.oxml.ns import qn
    from docx.shared import Pt

    def element(tag, **attributes):
        e = OxmlElement(tag)
        for k, v in attributes.items():
            e.set(qn("w:" + k), v)
        return e

    def shade(paragraph, fill):
        paragraph._p.get_or_add_pPr().append(element("w:shd", val="clear", color="auto", fill=fill))

    d = docx.Document(path)
    for t in d.tables:
        borders = element("w:tblBorders")
        for edge in ("top", "left", "bottom", "right", "insideH", "insideV"):
            borders.append(element("w:" + edge, val="single", sz="4", space="0", color="A0A0A0"))
        t._tbl.tblPr.append(borders)
        t.rows[0]._tr.get_or_add_trPr().append(element("w:tblHeader"))
        for i, row in enumerate(t.rows):
            row._tr.get_or_add_trPr().append(element("w:cantSplit"))
            for c in row.cells:
                for p in c.paragraphs:
                    if i == 0:
                        shade(p, "DBE8F9")
                        p.paragraph_format.keep_with_next = True
                    for r in p.runs:
                        r.font.size = Pt(9)
                        if i == 0:
                            r.font.bold = True
    for p in d.paragraphs:
        if p.style.name == "Source Code":
            shade(p, "F3F3F3")
            p.paragraph_format.space_before = Pt(6)
        elif p.style.name in ("Title", "Subtitle"):
            p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    footer = d.sections[0].footer.paragraphs[0]
    footer.alignment = WD_ALIGN_PARAGRAPH.CENTER
    run = footer.add_run()
    run._r.append(element("w:fldChar", fldCharType="begin"))
    code = element("w:instrText")
    code.text = "PAGE"
    run._r.append(code)
    run._r.append(element("w:fldChar", fldCharType="end"))
    d.save(path)


def to_pdf(docx_path, pdf_path):
    ps = ("$w = New-Object -ComObject Word.Application; $w.Visible = $false; "
          f"$d = $w.Documents.Open('{docx_path}'); "
          "$d.TablesOfContents | ForEach-Object { $_.Update() }; "
          f"$d.SaveAs([ref] '{pdf_path}', [ref] 17); $d.Close([ref] 0); $w.Quit()")
    try:
        subprocess.run(["powershell", "-NoProfile", "-Command", ps], check=True)
    except (OSError, subprocess.CalledProcessError) as e:
        print("PDF skipped (needs Microsoft Word):", e)


def main():
    text = "\n\n".join(expand(read(f"docs/book/part{i}.md")).strip() for i in range(1, 5)) + "\n"
    md = HERE / (NAME + ".md")
    md.write_text(text, encoding="utf-8", newline="\n")
    print("wrote", md)
    if "--md" in sys.argv:
        return
    try:
        import docx  # noqa: F401
    except ImportError:
        print("python-docx is missing: only the Markdown file was written")
        return
    out = HERE / (NAME + ".docx")
    with tempfile.TemporaryDirectory() as tmp:
        ref = os.path.join(tmp, "reference.docx")
        make_reference_doc(ref)
        subprocess.run(["pandoc", str(md), "-o", str(out), "--reference-doc", ref, "--toc",
                        "--toc-depth=2"], check=True)
    style(out)
    print("wrote", out)
    to_pdf(out, HERE / (NAME + ".pdf"))


if __name__ == "__main__":
    main()
