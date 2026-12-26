"""Builds the student guide "Using C* 2027" from cstar-user-guide.md:

    python docs/build_user_guide.py

  dist/Using-Cstar-2027.html   one self-contained, accessible web page (images embedded)
  dist/Using-Cstar-2027.docx   Word (headings, alt text on every figure, header rows on tables)
  dist/Using-Cstar-2027.pdf    tagged PDF with bookmarks (LibreOffice, or Microsoft Word)

Needs pandoc and python-docx; the PDF needs LibreOffice (soffice) on the PATH, or Word.
The screenshots in user-guide-images/ were made with headless Chrome from `cstar --gui`.
"""
import os
import shutil
import subprocess

import docx
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Pt, RGBColor, Inches

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "cstar-user-guide.md")
DIST = os.path.join(HERE, "dist")
NAME = "Using-Cstar-2027"
BLUE = RGBColor(0x1A, 0x5F, 0xB4)   # 6.4:1 on white

CSS = """
:root { color-scheme: light dark; }
body { font: 1.05rem/1.6 system-ui, -apple-system, "Segoe UI", Roboto, sans-serif; max-width: 52rem;
       margin: 0 auto; padding: 1rem 1.25rem 4rem; color: #1d2330; background: #fff; }
h1, h2, h3 { color: #154f96; line-height: 1.25; } h1.title { font-size: 2rem; }
p.subtitle { color: #4a5260; font-size: 1.1rem; }
a { color: #1757ac; } a:focus-visible { outline: 3px solid #1757ac; outline-offset: 2px; }
code, pre { font-family: Consolas, Menlo, "DejaVu Sans Mono", monospace; font-size: .92em; }
pre { background: #f2f4f7; border: 1px solid #d5d9e0; border-radius: 6px; padding: .75rem; overflow-x: auto; }
table { border-collapse: collapse; margin: 1rem 0; display: block; overflow-x: auto; }
th, td { border: 1px solid #b9c0cb; padding: .35rem .6rem; text-align: left; vertical-align: top; }
th { background: #dbe8f9; }
figure { margin: 1.5rem 0; } img { max-width: 100%; height: auto; border: 1px solid #b9c0cb; }
figcaption { font-weight: 600; color: #333a46; margin-top: .4rem; }
nav#TOC { background: #f5f7fa; border: 1px solid #d5d9e0; border-radius: 6px; padding: .5rem 1rem; }
@media (prefers-color-scheme: dark) {
  body { background: #121417; color: #e4e7ec; } h1, h2, h3 { color: #8fbaf3; } p.subtitle, figcaption { color: #c3cad5; }
  a { color: #8fbaf3; } pre { background: #1d2026; border-color: #363b44; } th { background: #1f3450; }
  th, td { border-color: #4a515c; } nav#TOC { background: #1b1e23; border-color: #363b44; }
}
"""


def run(cmd, **kw):
    print(">", " ".join(cmd))
    subprocess.run(cmd, check=True, **kw)


def make_reference_doc(path):
    with open(path, "wb") as f:
        subprocess.run(["pandoc", "--print-default-data-file", "reference.docx"], check=True, stdout=f)
    d = docx.Document(path)
    st = d.styles
    names = [s.name for s in st]
    for name in ["Normal", "Body Text", "First Paragraph", "Compact"]:
        if name in names:
            st[name].font.name = "Calibri"
            st[name].font.size = Pt(11)
    by_lower = {s.name.lower(): s for s in st}
    for name, size in {"Title": 24, "Subtitle": 13, "Heading 1": 18, "Heading 2": 14, "Heading 3": 12}.items():
        s = by_lower.get(name.lower())
        if s is None:
            continue
        s.font.name = "Calibri"
        s.font.size = Pt(size)
        s.font.color.rgb = BLUE
        s.font.bold = name != "Subtitle"
    for name in ["Source Code", "Verbatim Char"]:
        if name in names:
            st[name].font.name = "Consolas"
            st[name].font.size = Pt(9)
    if "Image Caption" in names:
        st["Image Caption"].font.italic = False
        st["Image Caption"].font.bold = True
        st["Image Caption"].font.color.rgb = RGBColor(0x33, 0x3A, 0x46)
    d.save(path)


def shade(paragraph, fill):
    ppr = paragraph._p.get_or_add_pPr()
    shd = OxmlElement("w:shd")
    shd.set(qn("w:val"), "clear")
    shd.set(qn("w:color"), "auto")
    shd.set(qn("w:fill"), fill)
    ppr.append(shd)


def postprocess(path):
    """Table borders, a shaded header row that repeats on each page and is marked as a header
    for screen readers, shaded code blocks, and the document title/language for accessibility."""
    d = docx.Document(path)
    d.core_properties.title = "Using C* 2027: A Step-by-Step Guide"
    d.core_properties.subject = "CS610 Parallel Computing, Pace University"
    d.core_properties.language = "en-US"
    for table in d.tables:
        borders = OxmlElement("w:tblBorders")
        for edge in ["top", "left", "bottom", "right", "insideH", "insideV"]:
            e = OxmlElement(f"w:{edge}")
            e.set(qn("w:val"), "single")
            e.set(qn("w:sz"), "4")
            e.set(qn("w:space"), "0")
            e.set(qn("w:color"), "8A93A0")
            borders.append(e)
        table._tbl.tblPr.append(borders)
        if table.style is not None and table.style.name == "FigureTable":
            continue
        trpr = table.rows[0]._tr.get_or_add_trPr()
        hdr = OxmlElement("w:tblHeader")
        hdr.set(qn("w:val"), "true")
        trpr.append(hdr)
        for cell in table.rows[0].cells:
            for p in cell.paragraphs:
                shade(p, "DBE8F9")
                for r in p.runs:
                    r.font.bold = True
    for p in d.paragraphs:
        if p.style.name == "Source Code":
            shade(p, "F2F4F7")
    for shape in d.inline_shapes:          # all screenshots 6.5 inches wide
        ratio = shape.height / shape.width
        shape.width = Inches(6.5)
        shape.height = int(Inches(6.5) * ratio)
    d.save(path)


def word_pdf(docx_path, pdf_path):
    """Export a tagged PDF with a bookmark for every heading, using Microsoft Word."""
    ps = ("$w = New-Object -ComObject Word.Application; $w.Visible = $false; $w.DisplayAlerts = 0; try { "
          f"$d = $w.Documents.Open('{docx_path}', $false, $true); "
          f"$d.ExportAsFixedFormat('{pdf_path}', 17, $false, 0, 0, 1, 1, 0, $true, $true, 1, $true); "
          "$d.Close(0) } finally { $w.Quit() }")
    try:
        subprocess.run(["powershell", "-NoProfile", "-Command", ps], check=True)
    except (OSError, subprocess.CalledProcessError) as e:
        print("PDF skipped (needs LibreOffice or Microsoft Word):", e)


def main():
    os.makedirs(DIST, exist_ok=True)
    css = os.path.join(DIST, "_guide.css")
    with open(css, "w", encoding="utf-8") as f:
        f.write(CSS)
    html = os.path.join(DIST, NAME + ".html")
    run(["pandoc", SRC, "-s", "--toc", "--toc-depth=2", "--embed-resources", "--css", css,
         "--metadata", "pagetitle=Using C* 2027", "-o", html], cwd=HERE)
    os.remove(css)
    ref = os.path.join(DIST, "_reference.docx")
    make_reference_doc(ref)
    out = os.path.join(DIST, NAME + ".docx")
    run(["pandoc", SRC, "--reference-doc", ref, "-o", out], cwd=HERE)
    os.remove(ref)
    postprocess(out)
    soffice = shutil.which("soffice") or shutil.which("libreoffice")
    if soffice:
        run([soffice, "--headless", "--convert-to",
             'pdf:writer_pdf_Export:{"UseTaggedPDF":{"type":"boolean","value":"true"},'
             '"ExportBookmarks":{"type":"boolean","value":"true"},'
             '"PDFUACompliance":{"type":"boolean","value":"true"}}',
             "--outdir", DIST, out])
    else:
        word_pdf(out, os.path.join(DIST, NAME + ".pdf"))


if __name__ == "__main__":
    main()
