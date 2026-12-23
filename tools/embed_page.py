"""Embed the GUI page (src/interpreter/gui_page.html) in the program as gui_page.inc.

Run it after every change to gui_page.html:   python tools/embed_page.py

The page becomes an array of raw string literals, PAGE, each under 15000 bytes because
Microsoft C++ limits the length of one string literal; gui_server.cpp joins them.
Non-ASCII characters are written as escapes, so the C++ source is plain ASCII whatever
character set the compiler assumes."""
import pathlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
SRC = ROOT / "src/interpreter/gui_page.html"
OUT = ROOT / "src/interpreter/gui_page.inc"
DELIM = "CSTARPAGE"
BS = chr(92)    # backslash


def ascii_only(s, js):
    """\\uXXXX escapes inside the script, &#x...; character references in the HTML."""
    out = []
    for c in s:
        o = ord(c)
        if o < 128:
            out.append(c)
        elif js:
            if o > 0xFFFF:              # a surrogate pair
                o -= 0x10000
                out.append(BS + "u%04x" % (0xD800 + (o >> 10)) + BS + "u%04x" % (0xDC00 + (o & 0x3FF)))
            else:
                out.append(BS + "u%04x" % o)
        else:
            out.append("&#x%x;" % o)
    return "".join(out)


text = SRC.read_text(encoding="utf-8").replace(chr(13), "")
a, b = text.index("<script>"), text.index("</script>")
text = ascii_only(text[:a], False) + ascii_only(text[a:b], True) + ascii_only(text[b:], False)
assert ")" + DELIM not in text
parts = [text[i:i + 14000] for i in range(0, len(text), 14000)]
lines = ["// gui_page.inc -- generated from gui_page.html by tools/embed_page.py: do not edit.",
         "static const char *const PAGE[] = {"]
for p in parts:
    lines.append('R"' + DELIM + "(" + p + ")" + DELIM + '",')
lines.append("};")
OUT.write_text("\n".join(lines) + "\n", encoding="ascii", newline="\n")
print(f"{OUT.name}: {len(text)} bytes in {len(parts)} parts")
